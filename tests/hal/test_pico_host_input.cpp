// Host test for the real RP2350 Input backend (src/hal/rp2350/pico_hal.cpp).
//
// WHAT THIS PINS
//  1. Synthetic actions are queued FIFO and reported exactly once; the 8-entry
//     pressed[] bound of hal.h holds, the rest stays queued for the next poll.
//  2. The 32-slot ring reports NOSPACE when full instead of overwriting.
//  3. Pointer pressed/released edges latch exactly one poll; down/x/y persist.
//  4. Scroll accumulates between polls and is reported once.
//  5. Direction is NONE with nothing held; quit_requested is one-shot (nothing
//     sets it on the host backend, so it is always 0 here).
//  6. hal_action_name is non-null for every enum value and "invalid" outside.
//  7. input_bind_gpio validates, rebinds an existing GPIO, and caps at 24.
//     The GPIO edge itself needs a board (gpio_get); it is HW-only and not
//     faked here.
//
// Links the REAL backend (spd_hal_pico_host), not the headless stub.

#include "hal/hal.h"
#include "hal/rp2350/pico_hal.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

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

void drain() {
	HalInputState state;
	while (hal_input_poll(&state) > 0) {
	}
}

void test_action_fifo() {
	drain();
	checkEq(hal_input_push_action(HAL_ACT_N), HAL_OK, "push N");
	checkEq(hal_input_push_action(HAL_ACT_E), HAL_OK, "push E");
	checkEq(hal_input_push_action(HAL_ACT_CONFIRM), HAL_OK, "push CONFIRM");

	HalInputState state;
	checkEq(hal_input_poll(&state), 3, "three presses in one poll");
	checkEq(state.pressed_count, 3, "pressed_count agrees");
	checkEq(state.pressed[0], HAL_ACT_N, "FIFO order 0");
	checkEq(state.pressed[1], HAL_ACT_E, "FIFO order 1");
	checkEq(state.pressed[2], HAL_ACT_CONFIRM, "FIFO order 2");
	checkEq(hal_input_poll(&state), 0, "presses are not repeated");

	checkEq(hal_input_push_action(HAL_ACT_NONE), HAL_ERR_INVAL,
	        "NONE is not a press");
	checkEq(hal_input_push_action(HAL_ACT_COUNT), HAL_ERR_INVAL,
	        "out-of-range action is rejected");
	checkEq(hal_input_push_action(-1), HAL_ERR_INVAL, "negative action");
}

void test_eight_per_poll() {
	drain();
	for (int i = 0; i < 10; ++i) {
		checkEq(hal_input_push_action(HAL_ACT_QUICKSLOT_1), HAL_OK,
		        "queue a press");
	}
	HalInputState state;
	checkEq(hal_input_poll(&state), 8, "at most 8 pressed per poll");
	checkEq(hal_input_poll(&state), 2, "the remaining 2 come next poll");
	checkEq(hal_input_poll(&state), 0, "then the queue is empty");
}

void test_ring_full() {
	drain();
	// The ring is 32 slots with one reserved to tell full from empty: 31 fit.
	for (int i = 0; i < 31; ++i) {
		checkEq(hal_input_push_action(HAL_ACT_N), HAL_OK, "fills the ring");
	}
	checkEq(hal_input_push_action(HAL_ACT_N), HAL_ERR_NOSPACE,
	        "the 32nd press reports NOSPACE");
	drain();
	checkEq(hal_input_push_action(HAL_ACT_N), HAL_OK, "space after draining");
	drain();
}

void test_pointer() {
	drain();
	HalInputState state;
	hal_input_poll(&state);
	checkEq(state.pointer.x, -1, "no pointer seen yet");

	checkEq(hal_input_push_pointer(12, 34, 1, 1, 0), HAL_OK, "pointer down");
	hal_input_poll(&state);
	checkEq(state.pointer.x, 12, "pointer x");
	checkEq(state.pointer.y, 34, "pointer y");
	checkEq(state.pointer.down, 1, "pointer down");
	checkEq(state.pointer.pressed, 1, "press edge");
	checkEq(state.pointer.released, 0, "no release edge");
	hal_input_poll(&state);
	checkEq(state.pointer.pressed, 0, "press edge is one-shot");
	checkEq(state.pointer.down, 1, "down persists");

	hal_input_push_pointer(20, 40, 0, 0, 1);
	hal_input_poll(&state);
	checkEq(state.pointer.released, 1, "release edge");
	checkEq(state.pointer.pressed, 0, "no press edge on release");
	hal_input_poll(&state);
	checkEq(state.pointer.released, 0, "release edge is one-shot");
}

void test_scroll() {
	drain();
	HalInputState state;
	hal_input_push_scroll(0.0f, 1.0f);
	hal_input_push_scroll(0.0f, 2.0f);
	hal_input_push_scroll(-1.5f, 0.0f);
	hal_input_poll(&state);
	check(state.scroll_y == 3.0f, "scroll y accumulates");
	check(state.scroll_x == -1.5f, "scroll x accumulates");
	hal_input_poll(&state);
	check(state.scroll_y == 0.0f && state.scroll_x == 0.0f,
	      "scroll is one-shot");
}

void test_direction_and_quit() {
	drain();
	HalInputState state;
	hal_input_poll(&state);
	checkEq(state.direction, HAL_ACT_NONE, "no direction with nothing held");
	checkEq(state.held, 0u, "nothing held");
	checkEq(state.quit_requested, 0, "quit is not requested on the host");
	hal_input_poll(&state);
	checkEq(state.quit_requested, 0, "quit stays one-shot zero");

	drain();
	checkEq(hal_input_push_action(HAL_ACT_N), HAL_OK, "push N");
	hal_input_poll(&state);
	// push_action only queues; held[] is driven by physical GPIO bindings.
	checkEq(state.held, 0u, "a synthetic press is not a held key");
	checkEq(state.direction, HAL_ACT_NONE, "queued press sets no direction");
}

void test_action_names() {
	for (int action = 0; action < HAL_ACT_COUNT; ++action) {
		const char* name = hal_action_name(action);
		check(name != nullptr && name[0] != '\0',
		      "every action has a name");
	}
	check(std::strcmp(hal_action_name(HAL_ACT_NONE), "none") == 0,
	      "NONE is \"none\"");
	check(std::strcmp(hal_action_name(HAL_ACT_TAG_RESUME), "tag_resume") == 0,
	      "the last action name");
	check(std::strcmp(hal_action_name(HAL_ACT_COUNT), "invalid") == 0,
	      "past the end is invalid");
	check(std::strcmp(hal_action_name(-1), "invalid") == 0,
	      "negative is invalid");
}

void test_bindings() {
	checkEq(spd::pico::input_bind_gpio(-1, HAL_ACT_N), HAL_ERR_INVAL,
	        "negative gpio");
	checkEq(spd::pico::input_bind_gpio(5, HAL_ACT_NONE), HAL_ERR_INVAL,
	        "NONE cannot be bound");
	checkEq(spd::pico::input_bind_gpio(5, HAL_ACT_COUNT), HAL_ERR_INVAL,
	        "out-of-range action");

	checkEq(spd::pico::input_bind_gpio(5, HAL_ACT_N), HAL_OK, "bind gpio 5");
	checkEq(spd::pico::input_bind_gpio(5, HAL_ACT_S), HAL_OK,
	        "rebinding the same gpio succeeds");
	for (int gpio = 6; gpio < 6 + 23; ++gpio) {
		checkEq(spd::pico::input_bind_gpio(gpio, HAL_ACT_E), HAL_OK,
		        "fills a binding slot");
	}
	checkEq(spd::pico::input_bind_gpio(100, HAL_ACT_E), HAL_ERR_NOSPACE,
	        "the 25th binding reports NOSPACE");
}

void test_poll_errors() {
	checkEq(hal_input_poll(nullptr), HAL_ERR_INVAL, "null state => INVAL");
}

}  // namespace

int main() {
	test_poll_errors();
	test_action_fifo();
	test_eight_per_poll();
	test_ring_full();
	test_pointer();
	test_scroll();
	test_direction_and_quit();
	test_action_names();
	test_bindings();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("pico host input: all %d checks passed\n", g_checks);
	return 0;
}
