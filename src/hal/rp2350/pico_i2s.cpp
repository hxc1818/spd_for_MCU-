/* rp2350 HAL backend - I2S audio output over PIO + DMA.
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * See pico_i2s.h for the contract and pico_audio.cpp for the mixer that feeds
 * it. This TU is the hardware sink:
 *
 *   mono PCM -> 32-bit stereo I2S slots -> ring buffer -> DMA (ring mode) ->
 *   PIO TX FIFO -> BCLK/LRCK/DATA pins
 *
 * The PIO program is described by the step table in i2s_program.h (12
 * instructions): two 32-bit slots per stereo frame, MSB first, 16 payload bits
 * plus 16 zero padding bits. BCLK and LRCK are the two side-set pins
 * (LRCK = BCLK + 1, contiguous because PIO side-set is a pin range); DATA is
 * the single OUT pin. LRCK is toggled during the last bit of the previous
 * slot, which is one bit clock before the next MSB - the I2S (Philips)
 * convention. OSR autopull refills each 32-bit slot, so every bit period is
 * exactly three state-machine cycles and the bit clock is exact.
 *
 * Pico-sdk headers are included only when they exist (__has_include), so this
 * file still compiles on the host as the documented no-op fallback. The PIO
 * instruction words are built with the SDK's pio_encode_* helpers instead of
 * hand-assembled hex, so the pico CI build type-checks every field.
 *
 * No exceptions, no RTTI, no allocation after init.
 */
#include "hal/rp2350/pico_i2s.h"

#include <cstdio>

#include "hal/rp2350/audio_ring.h"
#include "hal/rp2350/i2s_program.h"

#if __has_include("pico/stdlib.h")
#define SPD_PICO_I2S_HAVE_SDK 1
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/pio.h"
#endif

/* Board pin map: only next to the SDK, like the rest of the rp2350 backend. */
#if defined(SPD_PICO_I2S_HAVE_SDK) && __has_include("spd_rp2350.h")
#include "spd_rp2350.h"
#endif
#include "hal/rp2350/board_pins.h"

namespace {

#if defined(SPD_PICO_I2S_HAVE_SDK)

/* ------------------------------------------------------------ constants --- */

/* 32-bit I2S slots: 2 per frame, 2 channels, HAL_AUDIO_RATE frames/s. */
constexpr std::uint32_t kBitClockHz =
    2u * 32u * (std::uint32_t)HAL_AUDIO_RATE;
/* One bit period is three SM cycles: OUT, NOP, JMP (the JMP of the last bit is
 * the SetX of the next channel). Autopull refills the OSR, so there is no
 * PULL instruction to disturb the period. */
constexpr std::uint32_t kStateMachineHz = 3u * kBitClockHz;

/* 1024 words = 512 stereo frames = ~23 ms of slack at 22050 Hz. Power of two
 * because the DMA wraps inside it and AudioRing indexes with a mask; 4 KiB
 * aligned because hardware ring mode requires the ring base to be aligned to
 * its own size. */
constexpr std::uint32_t kRingWords = 1024;

constexpr std::uint32_t ring_size_bits(std::uint32_t words) {
	return words <= 1 ? 0
	                  : 1 + ring_size_bits(words >> 1);
}

alignas(kRingWords * sizeof(std::int32_t)) std::int32_t g_ringStorage[kRingWords];
spd::pico::AudioRing g_ring(g_ringStorage, kRingWords);

PIO g_pio = nullptr;
int g_sm = -1;
uint g_programOffset = 0;
int g_dma = -1;
std::uint32_t g_dmaStart = 0;
bool g_init = false;
std::uint32_t g_dropped = 0;

/* --------------------------------------------------------- PIO program --- */

std::uint16_t g_program[16];
pio_program_t g_programInfo;

/* Side-set field for the two pins: bit0 = BCLK, bit1 = LRCK. */
std::uint16_t side(std::uint16_t instruction, std::uint8_t value) {
	return (std::uint16_t)(
	    instruction | pio_encode_sideset(spd::pico::kI2sSidesetBits, value));
}

/* Encode the step table from i2s_program.h into PIO instructions and return
 * the length. The table is the single source of truth for the program's
 * shape; the host model test executes the same table. */
uint build_program() {
	uint n = 0;
	for (int i = 0; i < spd::pico::kI2sProgramLength; ++i) {
		const spd::pico::I2sStep& step = spd::pico::kI2sProgram[i];
		std::uint16_t instruction = 0;
		switch (step.op) {
		case spd::pico::I2sOp::SetX:
			instruction = (std::uint16_t)pio_encode_set(pio_x, step.arg);
			break;
		case spd::pico::I2sOp::OutBit:
			instruction = (std::uint16_t)pio_encode_out(pio_pins, 1);
			break;
		case spd::pico::I2sOp::Nop:
			instruction = (std::uint16_t)pio_encode_mov(pio_y, pio_y);
			break;
		case spd::pico::I2sOp::JmpXDec:
			instruction =
			    (std::uint16_t)pio_encode_jmp_x_dec(step.arg);
			break;
		}
		g_program[n++] = side(instruction, step.sideset);
	}

	g_programInfo.instructions = g_program;
	g_programInfo.length = (std::uint8_t)n;
	g_programInfo.origin = -1;
	return n;
}

/* ---------------------------------------------------------------- setup --- */

void release_all() {
	if (g_dma >= 0) {
		dma_channel_abort(g_dma);
		dma_channel_unclaim(g_dma);
		g_dma = -1;
	}
	if (g_pio != nullptr && g_sm >= 0) {
		pio_sm_set_enabled(g_pio, g_sm, false);
		pio_sm_unclaim(g_pio, g_sm);
		g_sm = -1;
	}
	g_pio = nullptr;
	g_init = false;
}

int start() {
	if (!spd::pico::i2s_wired()) return HAL_ERR_UNSUPPORTED;

	const uint length = build_program();

	/* Claim a state machine and program space (PIO0 first, then PIO1). */
	g_pio = pio0;
	g_sm = pio_claim_unused_sm(g_pio, false);
	if (g_sm < 0) {
		g_pio = pio1;
		g_sm = pio_claim_unused_sm(g_pio, false);
	}
	if (g_sm < 0) return HAL_ERR_NOSPACE;
	if (!pio_can_add_program(g_pio, &g_programInfo)) {
		release_all();
		return HAL_ERR_NOSPACE;
	}
	g_programOffset = pio_add_program(g_pio, &g_programInfo);

	/* Pins: DATA is the OUT pin, BCLK/LRCK the contiguous side-set pair. */
	pio_gpio_init(g_pio, SPD_BOARD_I2S_DATA);
	pio_gpio_init(g_pio, SPD_BOARD_I2S_BCLK);
	pio_gpio_init(g_pio, SPD_BOARD_I2S_BCLK + 1);

	pio_sm_config c = pio_get_default_sm_config();
	sm_config_set_wrap(&c, g_programOffset, g_programOffset + length - 1);
	sm_config_set_sideset(&c, 2, false, false);
	sm_config_set_sideset_pins(&c, SPD_BOARD_I2S_BCLK);
	sm_config_set_out_pins(&c, SPD_BOARD_I2S_DATA, 1);
	/* MSB first, autopull every 32 bits: one 32-bit slot word per channel
	 * with no extra PULL instruction in the program. */
	sm_config_set_out_shift(&c, false, true, 32);
	sm_config_set_clkdiv(
	    &c, (float)clock_get_hz(clk_sys) / (float)kStateMachineHz);
	pio_sm_init(g_pio, g_sm, g_programOffset, &c);

	/* All three pins are outputs once the state machine exists. */
	pio_sm_set_consecutive_pindirs(g_pio, g_sm, SPD_BOARD_I2S_DATA, 1, true);
	pio_sm_set_consecutive_pindirs(g_pio, g_sm, SPD_BOARD_I2S_BCLK, 2, true);

	/* DMA: endless 32-bit reads from the ring, paced by the PIO TX FIFO. */
	g_dma = dma_claim_unused_channel(false);
	if (g_dma < 0) {
		pio_remove_program(g_pio, &g_programInfo, g_programOffset);
		release_all();
		return HAL_ERR_NOMEM;
	}
	dma_channel_config dc = dma_channel_get_default_config(g_dma);
	channel_config_set_transfer_data_size(&dc, DMA_SIZE_32);
	channel_config_set_read_increment(&dc, true);
	channel_config_set_write_increment(&dc, false);
	/* Ring on the READ address (the source): the DMA wraps inside the
	 * buffer while the PIO FIFO stays the fixed destination. */
	channel_config_set_ring(&dc, false,
	                        (uint8_t)ring_size_bits(kRingWords * 4));
	channel_config_set_dreq(&dc, pio_get_dreq(g_pio, g_sm, true));

	g_dmaStart = 0xFFFFFFFFu;  /* ~27 h of transfers before the counter runs out */
	dma_channel_configure(g_dma, &dc, &g_pio->txf[g_sm], g_ringStorage,
	                      g_dmaStart, false);
	pio_sm_set_enabled(g_pio, g_sm, true);
	dma_channel_start(g_dma);

	g_init = true;
	return HAL_OK;
}

#endif /* SPD_PICO_I2S_HAVE_SDK */

}  /* namespace */

/* ======================================================================
 * Public surface (pico_i2s.h)
 * ====================================================================== */

namespace spd {
namespace pico {

bool i2s_wired() {
#if SPD_BOARD_I2S_WIRED
	return SPD_BOARD_I2S_DATA != SPD_BOARD_PIN_UNASSIGNED &&
	       SPD_BOARD_I2S_BCLK != SPD_BOARD_PIN_UNASSIGNED &&
	       SPD_BOARD_I2S_LRCK != SPD_BOARD_PIN_UNASSIGNED;
#else
	return false;
#endif
}

int i2s_init() {
#if defined(SPD_PICO_I2S_HAVE_SDK)
	if (g_init) return HAL_OK;
	if (!i2s_wired()) {
		/* Loud exactly once: hal_audio_pump() retries this every chunk,
		 * and a silent no-op is what used to hide the missing DAC. */
		static bool warned = false;
		if (!warned) {
			warned = true;
			std::fprintf(stderr,
			             "[rp2350] I2S not initialised: SPD_BOARD_I2S_DATA/"
			             "BCLK/LRCK are unassigned in the board pin map - "
			             "audio is mixer-only. See docs/RP2350.md.\n");
		}
		return HAL_ERR_UNSUPPORTED;
	}
	const int rc = start();
	if (rc != HAL_OK) {
		std::fprintf(stderr,
		             "[rp2350] I2S init failed (%d): PIO state machine, program"
		             " space or DMA channel unavailable\n",
		             rc);
	}
	return rc;
#else
	return HAL_ERR_UNSUPPORTED;
#endif
}

void i2s_shutdown() {
#if defined(SPD_PICO_I2S_HAVE_SDK)
	if (!g_init) return;
	release_all();
	g_dropped = 0;
#else
	/* nothing was ever started */
#endif
}

int i2s_write_mono(const std::int16_t* frames, int count) {
#if defined(SPD_PICO_I2S_HAVE_SDK)
	if (frames == nullptr || count <= 0) return 0;
	if (!g_init) {
		if (i2s_init() != HAL_OK) return 0;
	}

	/* The DMA transfer count only moves forward, so this position is exact
	 * at the moment it is read and stale afterwards - and a stale read
	 * position can only under-report free space (see audio_ring.h). */
	const std::uint32_t readPos = spd::pico::consumed_words(
	    g_dmaStart, dma_channel_hw_addr(g_dma)->transfer_count);

	/* Only whole frames: an odd number of slots would swap L/R. */
	const std::uint32_t room = g_ring.freeWords(readPos) & ~1u;
	int fit = (int)(room / 2u);
	if (fit > count) fit = count;
	if (fit <= 0) {
		g_dropped += (std::uint32_t)count;
		return 0;
	}

	std::int32_t slots[64];  /* 32 frames per batch */
	int written = 0;
	while (written < fit) {
		int framesLeft = fit - written;
		if (framesLeft > 32) framesLeft = 32;
		const int slotCount = framesLeft * 2;
		for (int i = 0; i < framesLeft; ++i) {
			const std::uint32_t slot =
			    ((std::uint32_t)(std::uint16_t)frames[written + i]) << 16;
			slots[i * 2] = (std::int32_t)slot;      /* left */
			slots[i * 2 + 1] = (std::int32_t)slot;  /* right */
		}
		g_ring.write(slots, (std::uint32_t)slotCount, readPos);
		written += framesLeft;
	}
	g_dropped += (std::uint32_t)(count - written);
	return written;
#else
	(void)frames;
	(void)count;
	return 0;
#endif
}

std::uint32_t i2s_dropped_frames() {
#if defined(SPD_PICO_I2S_HAVE_SDK)
	return g_dropped;
#else
	return 0;
#endif
}

}  // namespace pico
}  // namespace spd
