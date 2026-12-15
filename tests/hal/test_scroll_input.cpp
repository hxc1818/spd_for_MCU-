// Tests for the HAL scroll primitive and its InputHandler wiring.
//
// WHAT THIS PINS
//  1. hal_input_poll latches one frame of wheel delta: it reports scroll_x /
//     scroll_y once and the next poll reports 0. Positive y is wheel-up.
//  2. hal_input_push_scroll (and the hal_stub_scroll hook) inject deltas that
//     accumulate until the next poll.
//  3. InputHandler::pollHal turns state.scroll_y into a ScrollEvent at the
//     current hover position (wheel-up positive, wheel-down negative), and
//     InputHandler::processAllEvents dispatches it to a ScrollEvent listener.

#include <cstdio>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/compat.h"
#include "game/com/watabou/input/InputHandler.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/input/ScrollEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/PointF.h"

using namespace spd::game::com::watabou;

namespace {

int g_failures = 0;
int g_checks = 0;

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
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

// One dispatched scroll event, copied out of the Ref so the test never keeps
// a PointF alive past the dispatch.
struct Seen {
	float amount;
	float x;
	float y;
};

class ScrollProbe : public input::ScrollEvent::Listener {
public:
	bool onSignal(const spd::Ref<input::ScrollEvent>& event) override {
		if (event) {
			events.push_back(Seen{ event->amount, event->pos.x, event->pos.y });
		}
		return false;
	}

	std::vector<Seen> events;
};

}  // namespace

int main() {
	noosa::Game::width = 480;
	noosa::Game::height = 320;

	// ------------------------------------------- 1: HAL one-shot latch
	{
		hal_stub_reset_input();
		hal_stub_scroll(0.0f, 1.0f);

		HalInputState st{};
		checkEq(hal_input_poll(&st), 0, "scroll is not an action press");
		checkNear(st.scroll_x, 0.0f, "no horizontal delta");
		checkNear(st.scroll_y, 1.0f, "wheel-up reports +1");

		HalInputState again{};
		hal_input_poll(&again);
		checkNear(again.scroll_y, 0.0f, "the delta is one-frame");
	}

	// ------------------------------ 2: injection accumulates until poll
	{
		hal_stub_reset_input();
		hal_input_push_scroll(2.0f, -1.0f);
		hal_input_push_scroll(0.5f, -2.0f);

		HalInputState st{};
		hal_input_poll(&st);
		checkNear(st.scroll_x, 2.5f, "horizontal deltas accumulate");
		checkNear(st.scroll_y, -3.0f, "wheel-down is negative and accumulates");

		HalInputState again{};
		hal_input_poll(&again);
		checkNear(again.scroll_y, 0.0f, "injected delta clears after the poll");
	}

	// --------------------- 3: InputHandler queues and dispatches scroll
	{
		hal_stub_reset_input();
		input::ScrollEvent::clearListeners();
		auto probe = spd::makeRef<ScrollProbe>();
		input::ScrollEvent::addScrollListener(probe);

		input::InputHandler ih;
		hal_stub_set_pointer(123, 45, 0);
		input::PointerEvent::setHoverPos(utils::PointF(123.0f, 45.0f));

		// wheel up
		hal_stub_scroll(0.0f, 1.0f);
		ih.pollHal();
		ih.processAllEvents();
		checkEq(static_cast<int>(probe->events.size()), 1,
		        "pollHal queues one scroll event");
		if (!probe->events.empty()) {
			checkNear(probe->events[0].amount, 1.0f, "wheel-up amount is positive");
			checkNear(probe->events[0].x, 123.0f, "scroll carries hover x");
			checkNear(probe->events[0].y, 45.0f, "scroll carries hover y");
		}

		// no new wheel input: the latched delta is already consumed
		ih.pollHal();
		ih.processAllEvents();
		checkEq(static_cast<int>(probe->events.size()), 1,
		        "the delta is consumed by one poll");

		// wheel down
		hal_stub_scroll(0.0f, -2.0f);
		ih.pollHal();
		ih.processAllEvents();
		checkEq(static_cast<int>(probe->events.size()), 2,
		        "wheel-down queues another event");
		if (probe->events.size() == 2) {
			checkNear(probe->events[1].amount, -2.0f,
			          "wheel-down amount is negative");
		}

		input::ScrollEvent::removeScrollListener(probe);
		input::ScrollEvent::clearListeners();
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("scroll_input: all %d checks passed\n", g_checks);
	return 0;
}
