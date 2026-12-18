/* rp2350 HAL backend - the I2S PIO program as a hardware-free model.
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * The program the I2S sink runs is described here as a table of steps, not as
 * raw PIO instruction words: pico_i2s.cpp encodes each step with the SDK's
 * pio_encode_* helpers, and tests/hal/test_pico_i2s_program.cpp executes the
 * same table in a small host model. That keeps one source of truth for the
 * program's shape and lets the host verify the claims a hardware test cannot:
 * 32 bits per channel slot, one BCLK high pulse per bit, LRCK toggling exactly
 * one bit period before the next MSB, and a program that fits PIO's 32 slots.
 *
 * Side-set has two bits: bit 0 drives BCLK, bit 1 drives LRCK (the base pin is
 * BCLK, so LRCK must be BCLK + 1 on the board). OSR autopull is enabled with a
 * threshold of 32, so a channel's 32 OUT steps consume one 32-bit slot word
 * and the refill needs no instruction of its own - every bit period is exactly
 * three SM cycles (OUT, NOP, JMP), which is what makes the bit clock exact.
 *
 * No pico-sdk header is included here: the model compiles on the host.
 */
#ifndef SPD_HAL_RP2350_I2S_PROGRAM_H
#define SPD_HAL_RP2350_I2S_PROGRAM_H

#include <cstdint>

namespace spd {
namespace pico {

/* One side-set field: BCLK and LRCK levels for the instruction's cycle. */
inline constexpr std::uint8_t kI2sSidesetBclk = 0x1;
inline constexpr std::uint8_t kI2sSidesetLrck = 0x2;
inline constexpr int kI2sSidesetBits = 2;

inline constexpr std::uint8_t i2s_sideset(bool bclk, bool lrck) {
	return (std::uint8_t)((bclk ? kI2sSidesetBclk : 0u) |
	                     (lrck ? kI2sSidesetLrck : 0u));
}

/* Steps of the program. `arg` is the value loaded by SetX or the target step
 * index of JmpXDec. */
enum class I2sOp : std::uint8_t {
	SetX,     /* set x, arg                    */
	OutBit,   /* out pins, 1 (one data bit)    */
	Nop,      /* mov y, y (keeps BCLK high)     */
	JmpXDec,  /* jmp x-- arg                   */
};

struct I2sStep {
	I2sOp op;
	std::uint8_t sideset;
	std::uint8_t arg;
};

/* 32-bit slots, two channels, one bit per OUT. The last bit of each channel
 * already carries the next channel's LRCK level (I2S toggles WS one bit before
 * the MSB). The wrapper jumps back to step 0 after the last NOP. */
inline constexpr I2sStep kI2sProgram[] = {
	/* Left slot: LRCK low. */
	{ I2sOp::SetX, i2s_sideset(false, false), 30 },
	{ I2sOp::OutBit, i2s_sideset(false, false), 0 },   /* loop target */
	{ I2sOp::Nop, i2s_sideset(true, false), 0 },
	{ I2sOp::JmpXDec, i2s_sideset(false, false), 1 },
	{ I2sOp::OutBit, i2s_sideset(false, true), 0 },    /* bit 31: LRCK -> 1 */
	{ I2sOp::Nop, i2s_sideset(true, true), 0 },
	/* Right slot: LRCK high. */
	{ I2sOp::SetX, i2s_sideset(false, true), 30 },
	{ I2sOp::OutBit, i2s_sideset(false, true), 0 },    /* loop target */
	{ I2sOp::Nop, i2s_sideset(true, true), 0 },
	{ I2sOp::JmpXDec, i2s_sideset(false, true), 7 },
	{ I2sOp::OutBit, i2s_sideset(false, false), 0 },   /* bit 31: LRCK -> 0 */
	{ I2sOp::Nop, i2s_sideset(true, false), 0 },
};

inline constexpr int kI2sProgramLength =
    (int)(sizeof(kI2sProgram) / sizeof(kI2sProgram[0]));

/* Bits per channel slot and channels per frame. */
inline constexpr int kI2sSlotBits = 32;
inline constexpr int kI2sChannels = 2;

/* SM cycles one bit period takes: OUT, NOP, JMP (the JMP of the last bit is
 * the SetX of the next channel). */
inline constexpr int kI2sCyclesPerBit = 3;

}  // namespace pico
}  // namespace spd

#endif /* SPD_HAL_RP2350_I2S_PROGRAM_H */
