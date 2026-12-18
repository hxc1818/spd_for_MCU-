/* rp2350 HAL backend - I2S audio output (internal contract).
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * The mixer in pico_audio.cpp produces mono PCM; this sink turns it into the
 * 32-bit stereo slots an I2S DAC (PCM5102A and friends) expects and hands
 * them to a DMA-fed PIO state machine. It is the "audio output" half of the
 * RP2350 audio path:
 *
 *   hal_audio_pump() -> render_chunk() -> i2s_write_mono() -> ring -> DMA -> PIO
 *
 * The board pin map owns the pins. While board_pins.h leaves the I2S
 * pins unassigned, i2s_wired() is false and every entry point is a documented
 * no-op: the mixer still runs, so the pull model keeps working for tests and
 * for a future PWM/DAC path, but nothing is emitted. SPD_BOARD_I2S_WIRED is a
 * preprocessor constant (0 today), so a board without an I2S DAC does not pay
 * for the driver code either.
 *
 * Pin constraint: the PIO side-set pin group is contiguous, so LRCK must be
 * BCLK + 1 (boards/spd_rp2350.h rejects a map that violates this for assigned
 * pins). DATA is independent.
 *
 * Never blocks: the DMA drains at the sample rate and i2s_write_mono() only
 * fills whatever ring space is free. A full ring drops frames (counted by
 * i2s_dropped_frames()) instead of stalling the game loop - hal.h forbids
 * hal_audio_pump() from blocking. The DMA runs forever, so a producer that
 * falls behind lets the consumer replay stale ring contents rather than
 * emitting nothing; the ring is sized for several video frames of slack.
 */
#ifndef SPD_HAL_RP2350_PICO_I2S_H
#define SPD_HAL_RP2350_PICO_I2S_H

#include <cstdint>

#include "hal/hal.h"

namespace spd {
namespace pico {

/* True when the board pin map assigns DATA, BCLK and LRCK. Compile-time
 * constant on the target, always false on a host build (no board overrides). */
bool i2s_wired();

/* One-time setup: PIO program, side-set/out pins, DMA ring in hardware ring
 * mode. Idempotent. Returns HAL_OK, HAL_ERR_UNSUPPORTED (no pico-sdk, no
 * hardware PIO/DMA, or pins unassigned) or another negative HalResult. */
int i2s_init();

/* Stop DMA, disable and unclaim the state machine, release the program. */
void i2s_shutdown();

/* Queue mono frames, duplicated to left and right. Returns the number of
 * frames accepted (0..count); the remainder is dropped and counted. Frames
 * are 16-bit signed at HAL_AUDIO_RATE; each becomes a 32-bit I2S slot with the
 * sample in the MSBs and 16 zero padding bits (standard 16-in-32 I2S). */
int i2s_write_mono(const std::int16_t* frames, int count);

/* Frames dropped because the ring was full since init. */
std::uint32_t i2s_dropped_frames();

}  // namespace pico
}  // namespace spd

#endif /* SPD_HAL_RP2350_PICO_I2S_H */
