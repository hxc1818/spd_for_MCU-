// Host test for the RP2350 Input group of the real backend
// (src/hal/rp2350/pico_hal.cpp).
//
// WHAT THIS PINS
//  1. FIFO press order: hal_input_push_action queues presses in order
//     (duplicates included) and one poll reports at most 8 of them, keeping
//     the rest for the next poll.
//  2. The 32-slot ring: exactly 31 actions fit (the ring keeps one slot free
//     to tell full from empty), the 32nd push is HAL_ERR_NOSPACE, and
//     draining preserves FIFO order across the ring wrap. Invalid actions are
//     HAL_ERR_INVAL and never enter the queue.
//  3. Pointer edges: pressed/released latch once and are cleared by the poll
//     that reports them; down and the coordinates persist between polls.
//  4. Scroll: deltas accumulate until the poll that reports them, then clear.
//  5. hal_action_name: every enum value 1..HAL_ACT_COUNT-1 has a non-null
//     name (and none is "invalid"); out of range is "invalid".
//  6. input_bind_gpio: invalid gpio/action is HAL_ERR_INVAL, rebinding an
//     existing gpio is HAL_OK and reuses its slot, and the 25th distinct
//     binding is HAL_ERR_NOSPACE.
//
// NOT PINNED HERE (hardware-only, documented instead of faked):
//  - held[], one-poll release visibility and the 8-way direction are fed only
//    by poll_bindings() -> press_action()/release_action(), i.e. by a real
//    GPIO reading high/low. On the host fallback gpio_down() is a constant
//    false (no pico-sdk), so no button edge can be produced without hardware.
//  - quit_requested: nothing in this backend assigns g_quit (there is no
//    power-button/window-close input source), so it is always 0 and its
//    one-shot clear cannot be triggered from a test.
//
// The backend globals are process-wide and there is no reset entry point, so
// the cases run as one ordered sequence: queue tests first (they leave the
// queue empty), pointer/scroll next, and the GPIO binding test last because it
// permanently fills the 24-entry binding table.
//
// This test links the REAL backend, not the headless stub: spd_tests.cmake
// routes test_pico_host_* executables to spd_hal_pico_host. Without pico-sdk
// the backend takes its documented no-SDK fallbacks - the same PC-safe path
// pico_hal.h promises, not a substitute for hardware or the pico CI build.

#include "hal/hal.h"
#include "hal/rp2350/pico_hal.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

using spd::pico::input_bind_gpio;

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

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (got == nullptr || std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got %s, want %s)\n", what,
		             got != nullptr ? got : "(null)", want);
		++g_failures;
	}
}

// A repeating 8-action pattern so a FIFO mistake at any ring position shows up
// as a mismatch, not just a count error.
int cycle_action(int index) {
	return HAL_ACT_N + (index % 8);
}

// ---------------------------------------------------------------------------

void test_poll_argument_and_invalid_actions() {
	checkEq(hal_input_poll(nullptr), HAL_ERR_INVAL, "poll(null) => INVAL");
	checkEq(hal_input_push_action(HAL_ACT_NONE), HAL_ERR_INVAL,
	        "action 0 => INVAL");
	checkEq(hal_input_push_action(HAL_ACT_COUNT), HAL_ERR_INVAL,
	        "action COUNT => INVAL");
	checkEq(hal_input_push_action(-5), HAL_ERR_INVAL,
	        "negative action => INVAL");

	HalInputState state{};
	checkEq(hal_input_poll(&state), 0, "invalid actions never entered the queue");
	checkEq(state.pressed_count, 0, "pressed_count is 0");
}

void test_press_fifo_order() {
	// Duplicates are separate presses and keep their order.
	checkEq(hal_input_push_action(HAL_ACT_N), HAL_OK, "push N");
	checkEq(hal_input_push_action(HAL_ACT_N), HAL_OK, "push N again");
	checkEq(hal_input_push_action(HAL_ACT_S), HAL_OK, "push S");

	HalInputState state{};
	checkEq(hal_input_poll(&state), 3, "poll returns 3 presses");
	checkEq(state.pressed_count, 3, "pressed_count matches the return value");
	checkEq(state.pressed[0], HAL_ACT_N, "first press is N");
	checkEq(state.pressed[1], HAL_ACT_N, "the duplicate N is a second press");
	checkEq(state.pressed[2], HAL_ACT_S, "then S");
	checkEq(hal_input_poll(&state), 0, "presses are reported once");

	// More than 8 queued: this poll reports 8, the next keeps the rest.
	const int batch[] = { HAL_ACT_N,  HAL_ACT_S,  HAL_ACT_E,
	                      HAL_ACT_W,  HAL_ACT_NW, HAL_ACT_NE,
	                      HAL_ACT_SW, HAL_ACT_SE, HAL_ACT_WAIT_OR_PICKUP,
	                      HAL_ACT_INVENTORY };
	const int batch_count = (int)(sizeof(batch) / sizeof(batch[0]));
	for (int i = 0; i < batch_count; ++i) {
		checkEq(hal_input_push_action(batch[i]), HAL_OK, "push batch action");
	}

	checkEq(hal_input_poll(&state), 8, "one poll reports at most 8");
	checkEq(state.pressed_count, 8, "pressed_count is 8");
	for (int i = 0; i < 8; ++i) {
		checkEq(state.pressed[i], batch[i], "batch order in the first poll");
	}
	checkEq(hal_input_poll(&state), 2, "the next poll reports the remaining 2");
	checkEq(state.pressed[0], batch[8], "9th press kept for the next poll");
	checkEq(state.pressed[1], batch[9], "10th press kept for the next poll");
	checkEq(hal_input_poll(&state), 0, "queue is empty again");
}

void fill_ring() {
	int accepted = 0;
	while (hal_input_push_action(cycle_action(accepted)) == HAL_OK) {
		++accepted;
	}
	// kQueueCap is 32, but next == head marks full: 31 fit, the 32nd is
	// refused.
	checkEq(accepted, 31, "31 actions fill the 32-slot ring");
	checkEq(hal_input_push_action(HAL_ACT_N), HAL_ERR_NOSPACE,
	        "the 32nd push => NOSPACE");
}

void drain_ring() {
	int expected = 0;
	HalInputState state{};
	int n = 0;
	while ((n = hal_input_poll(&state)) != 0) {
		check(n <= 8, "a poll never reports more than 8");
		checkEq(state.pressed_count, n, "pressed_count matches the return value");
		for (int i = 0; i < n; ++i) {
			checkEq(state.pressed[i], cycle_action(expected),
			        "FIFO order across polls");
			++expected;
		}
	}
	checkEq(expected, 31, "every queued action was reported exactly once");
}

void test_ring_full_and_wrap() {
	// Round 1 fills indices 0..30. Round 2 starts with head == tail == 31, so
	// its writes and reads cross the end of the ring - the wrap case.
	for (int round = 0; round < 2; ++round) {
		fill_ring();
		drain_ring();
	}
}

void test_pointer_edges() {
	// Runs before any pointer push, so the untouched state is still the
	// documented "no pointer seen".
	HalInputState state{};
	hal_input_poll(&state);
	checkEq(state.pointer.x, -1, "no pointer yet: x is -1");
	checkEq(state.pointer.y, -1, "no pointer yet: y is -1");
	checkEq(state.pointer.down, 0, "no pointer yet: not down");

	checkEq(hal_input_push_pointer(100, 50, 1, 1, 0), HAL_OK, "push press");
	hal_input_poll(&state);
	checkEq(state.pointer.x, 100, "press x");
	checkEq(state.pointer.y, 50, "press y");
	checkEq(state.pointer.down, 1, "press down");
	checkEq(state.pointer.pressed, 1, "press edge latched");
	checkEq(state.pointer.released, 0, "no release edge");

	hal_input_poll(&state);
	checkEq(state.pointer.pressed, 0, "press edge is one poll only");
	checkEq(state.pointer.down, 1, "down persists between polls");

	// A later push without an edge must not clear a pending edge.
	checkEq(hal_input_push_pointer(10, 20, 1, 1, 0), HAL_OK, "push press");
	checkEq(hal_input_push_pointer(11, 21, 1, 0, 0), HAL_OK,
	        "push a move without an edge");
	hal_input_poll(&state);
	checkEq(state.pointer.pressed, 1, "the pending press edge survived");
	checkEq(state.pointer.x, 11, "the newest coordinates are reported");
	checkEq(state.pointer.y, 21, "the newest coordinates are reported");

	checkEq(hal_input_push_pointer(120, 70, 0, 0, 1), HAL_OK, "push release");
	hal_input_poll(&state);
	checkEq(state.pointer.down, 0, "release clears down");
	checkEq(state.pointer.released, 1, "release edge latched");
	checkEq(state.pointer.pressed, 0, "no press edge");
	hal_input_poll(&state);
	checkEq(state.pointer.released, 0, "release edge is one poll only");
	checkEq(state.pointer.x, 120, "coordinates persist after the release");
	checkEq(state.pointer.y, 70, "coordinates persist after the release");
}

void test_scroll_latch() {
	checkEq(hal_input_push_scroll(1.5f, -2.0f), HAL_OK, "push scroll");
	checkEq(hal_input_push_scroll(0.5f, 0.25f), HAL_OK, "push scroll again");

	HalInputState state{};
	hal_input_poll(&state);
	checkNear(state.scroll_x, 2.0f, "horizontal deltas accumulate");
	checkNear(state.scroll_y, -1.75f, "vertical deltas accumulate");

	hal_input_poll(&state);
	checkNear(state.scroll_x, 0.0f, "scroll_x clears after the poll");
	checkNear(state.scroll_y, 0.0f, "scroll_y clears after the poll");
}

void test_held_direction_and_quit_are_hardware_only() {
	// held[] and direction are only fed by poll_bindings() -> press_action(),
	// which needs a GPIO reading high; the host fallback's gpio_down() is a
	// constant false. Synthetic pushes are queue-only (same as pc_sdl2), so
	// they report edges but never set held: the 8-way direction and the
	// one-poll release cannot be exercised without hardware, and are not
	// faked here.
	const int presses[] = { HAL_ACT_N, HAL_ACT_S, HAL_ACT_E, HAL_ACT_W };
	for (int action : presses) {
		checkEq(hal_input_push_action(action), HAL_OK, "push a movement edge");
	}
	HalInputState state{};
	checkEq(hal_input_poll(&state), 4, "the movement presses are reported");
	checkEq(state.held, 0, "synthetic presses do not set held");
	checkEq(state.direction, HAL_ACT_NONE, "no held bits => no direction");

	// g_quit has no setter in this backend, so quit_requested is always 0;
	// its one-shot clear needs a board event source (power button, close).
	checkEq(state.quit_requested, 0, "quit_requested is 0 without a quit source");
	HalInputState again{};
	hal_input_poll(&again);
	checkEq(again.quit_requested, 0, "and stays 0 (one-shot clear needs hardware)");
}

void test_action_names() {
	checkStr(hal_action_name(HAL_ACT_NONE), "none", "action 0 is none");
	checkStr(hal_action_name(HAL_ACT_N), "n", "N is \"n\"");
	checkStr(hal_action_name(HAL_ACT_QUICKSLOT_1), "quickslot_1",
	         "QUICKSLOT_1 is \"quickslot_1\"");
	checkStr(hal_action_name(HAL_ACT_TAG_RESUME), "tag_resume",
	         "TAG_RESUME is \"tag_resume\"");

	for (int action = 1; action < HAL_ACT_COUNT; ++action) {
		const char* name = hal_action_name(action);
		check(name != nullptr, "every enum value has a non-null name");
		check(name != nullptr && std::strcmp(name, "invalid") != 0,
		      "every in-range enum value is named");
	}

	checkStr(hal_action_name(-1), "invalid", "negative => invalid");
	checkStr(hal_action_name(HAL_ACT_COUNT), "invalid", "COUNT => invalid");
	checkStr(hal_action_name(1000), "invalid", "far out of range => invalid");
}

void test_gpio_bindings() {
	// Last on purpose: this fills the 24-entry binding table for good.
	checkEq(input_bind_gpio(-1, HAL_ACT_N), HAL_ERR_INVAL,
	        "negative gpio => INVAL");
	checkEq(input_bind_gpio(0, HAL_ACT_NONE), HAL_ERR_INVAL,
	        "action 0 => INVAL");
	checkEq(input_bind_gpio(0, HAL_ACT_COUNT), HAL_ERR_INVAL,
	        "action COUNT => INVAL");

	// Rebinding gpio 0 must reuse its slot, not take a second one: the loop
	// below can then still reach 24 distinct bindings.
	checkEq(input_bind_gpio(0, HAL_ACT_N), HAL_OK, "bind gpio 0");
	checkEq(input_bind_gpio(0, HAL_ACT_S), HAL_OK, "rebind gpio 0");
	for (int gpio = 1; gpio < 24; ++gpio) {
		checkEq(input_bind_gpio(gpio, HAL_ACT_E), HAL_OK,
		        "fill a binding slot");
	}
	checkEq(input_bind_gpio(24, HAL_ACT_W), HAL_ERR_NOSPACE,
	        "the 25th distinct binding => NOSPACE");
	// If the refused call had been recorded, this would find it and return OK.
	checkEq(input_bind_gpio(24, HAL_ACT_W), HAL_ERR_NOSPACE,
	        "the refused gpio was not recorded");
	checkEq(input_bind_gpio(0, HAL_ACT_E), HAL_OK,
	        "rebinding still works when the table is full");

	// Bound but idle: the host fallback reads every GPIO as low, so no press
	// or release is reported.
	HalInputState state{};
	checkEq(hal_input_poll(&state), 0, "idle bindings press nothing on the host");
	checkEq(state.held, 0, "no held bits from idle bindings");
}

}  // namespace

int main() {
	test_poll_argument_and_invalid_actions();
	test_press_fifo_order();
	test_ring_full_and_wrap();
	test_pointer_edges();
	test_scroll_latch();
	test_held_direction_and_quit_are_hardware_only();
	test_action_names();
	test_gpio_bindings();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("pico host input: all %d checks passed\n", g_checks);
	return 0;
}
