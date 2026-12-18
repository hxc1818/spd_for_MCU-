// Host model test for the RP2350 I2S PIO program (i2s_program.h).
//
// WHAT THIS PINS
//  1. The program fits PIO's 32-instruction memory, every step's side-set fits
//     the two side-set bits, and every JMP X-- target is a valid step.
//  2. Executing the step table (the same table pico_i2s.cpp encodes into real
//     PIO instructions) yields exactly 32 OUT bits per channel slot.
//  3. BCLK: every OUT drives it low and is followed by exactly one high cycle,
//     so each bit period is exactly 3 state-machine cycles - the property the
//     exact bit clock (3 * 2 * 32 * 22050 Hz) depends on.
//  4. LRCK: low for left bits 0..30 and high during left bit 31 (one bit
//     period before the right MSB), mirrored for the right slot - the I2S
//     (Philips) convention.
//
// This verifies the program's shape on the host; the PIO encoding itself is
// compiled by the pico CI build and the electrical behaviour needs hardware.

#include "hal/rp2350/i2s_program.h"

#include <cstdint>
#include <cstdio>
#include <vector>

using namespace spd::pico;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

struct OutEvent {
	int cycle;
	bool bclk;
	bool lrck;
};

struct RunResult {
	std::vector<OutEvent> outs;
	std::vector<std::uint8_t> sidesets;  // per cycle: {BCLK, LRCK}
};

// Execute the step table for `cycles` state-machine cycles.
RunResult run(int cycles) {
	RunResult result;
	std::uint32_t x = 0;
	int pc = 0;
	for (int cycle = 0; cycle < cycles; ++cycle) {
		const I2sStep& step = kI2sProgram[pc];
		const bool bclk = (step.sideset & kI2sSidesetBclk) != 0;
		const bool lrck = (step.sideset & kI2sSidesetLrck) != 0;
		result.sidesets.push_back(step.sideset);
		switch (step.op) {
		case I2sOp::SetX:
			x = step.arg;
			++pc;
			break;
		case I2sOp::OutBit:
			result.outs.push_back({ cycle, bclk, lrck });
			++pc;
			break;
		case I2sOp::Nop:
			++pc;
			break;
		case I2sOp::JmpXDec:
			if (x != 0) {
				x = x - 1;
				pc = step.arg;
			} else {
				x = x - 1;  // wraps; the next SetX reloads it
				++pc;
			}
			break;
		}
		/* The PIO wrap: after the last instruction the PC returns to 0. */
		if (pc >= kI2sProgramLength) pc = 0;
	}
	return result;
}

void test_static_shape() {
	check(kI2sProgramLength <= 32, "the program fits PIO instruction memory");
	check(kI2sProgramLength > 0, "the program is not empty");

	bool sideset_fits = true;
	bool targets_valid = true;
	int outs = 0;
	for (int i = 0; i < kI2sProgramLength; ++i) {
		const I2sStep& step = kI2sProgram[i];
		if ((step.sideset & ~(kI2sSidesetBclk | kI2sSidesetLrck)) != 0) {
			sideset_fits = false;
		}
		if (step.op == I2sOp::JmpXDec &&
		    step.arg >= kI2sProgramLength) {
			targets_valid = false;
		}
		if (step.op == I2sOp::OutBit) ++outs;
	}
	check(sideset_fits, "every side-set value fits two bits");
	check(targets_valid, "every JMP X-- target is a step index");
	check(outs == 4, "four OUT steps: two loop bits + two tail bits");
	check(kI2sSlotBits == 32 && kI2sChannels == 2,
	      "32-bit slots, two channels");
	check(kI2sCyclesPerBit == 3, "three SM cycles per bit");
}

void test_execution() {
	/* Four channels = two full stereo frames. */
	const int wantChannels = 4;
	const int wantOuts = wantChannels * kI2sSlotBits;
	const RunResult result = run(wantOuts * kI2sCyclesPerBit);

	check((int)result.outs.size() >= wantOuts,
	      "the model produced at least two frames of OUT bits");

	bool out_low = true;
	bool lrck_ok = true;
	bool spacing_ok = true;
	bool one_high_between_outs = true;
	int transitions = 0;
	int transition_positions_ok = 0;
	for (int k = 0; k < wantOuts; ++k) {
		const OutEvent& out = result.outs[(std::size_t)k];
		const int channel = k / kI2sSlotBits;
		const int bit = k % kI2sSlotBits;
		/* WS is low for left (even channel), high for right; it toggles
		 * during the last bit of the previous slot. */
		const bool wantLrck =
		    (bit == kI2sSlotBits - 1) ? (channel % 2 == 0) : (channel % 2 == 1);
		if (out.bclk) out_low = false;
		if (out.lrck != wantLrck) lrck_ok = false;

		if (k + 1 < wantOuts) {
			const OutEvent& next = result.outs[(std::size_t)k + 1];
			if (next.cycle - out.cycle != kI2sCyclesPerBit) {
				spacing_ok = false;
			}
			int highs = 0;
			for (int c = out.cycle + 1; c < next.cycle; ++c) {
				if ((result.sidesets[(std::size_t)c] &
				     kI2sSidesetBclk) != 0) {
					++highs;
				}
			}
			if (highs != 1) one_high_between_outs = false;
			if (out.lrck != next.lrck) {
				++transitions;
				if ((k + 1) % kI2sSlotBits == kI2sSlotBits - 1) {
					++transition_positions_ok;
				}
			}
		}
	}
	check(out_low,
	      "BCLK is low at every OUT (data changes on the falling edge)");
	check(lrck_ok, "LRCK is the I2S channel select, toggling on bit 31");
	check(spacing_ok, "consecutive OUT bits are exactly 3 SM cycles apart");
	check(one_high_between_outs,
	      "exactly one BCLK-high cycle between consecutive OUT bits");
	check(transitions == wantChannels,
	      "one LRCK transition per channel");
	check(transition_positions_ok == transitions,
	      "LRCK transitions one bit before the MSB");

	/* One stereo frame takes exactly 2 * 32 * 3 cycles. */
	const int frameCycles = kI2sChannels * kI2sSlotBits * kI2sCyclesPerBit;
	const int frameStart = result.outs[0].cycle;
	const int frameEnd = result.outs[(std::size_t)(2 * kI2sSlotBits)].cycle;
	check(frameEnd - frameStart == frameCycles,
	      "one stereo frame is exactly 192 SM cycles");
}

}  // namespace

int main() {
	test_static_shape();
	test_execution();
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("i2s program model: all %d checks passed\n", g_checks);
	return 0;
}
