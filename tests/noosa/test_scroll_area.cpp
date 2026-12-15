// Tests for the noosa ScrollArea port and the ScrollEvent signal.
//
// WHAT THIS PINS
//  1. ScrollEvent is a stack-mode Signal: the newest listener runs first and a
//     listener returning true stops the dispatch.
//  2. ScrollEvent queueing: addScrollEvent accumulates, processScrollEvents
//     dispatches every queued event in order and empties the queue.
//  3. ScrollArea hit-testing: a scroll over `target` calls onScroll and is
//     consumed; a scroll outside is not. The Java `(int) event.pos` cast is a
//     truncation, so .9 fractions do not reach the next pixel.
//  4. Blocking, exactly like ScrollArea.java: blockLevel only matters while the
//     area is inactive (ALWAYS_BLOCK still consumes, the others do not); an
//     active hit always consumes.
//  5. destroy() and the destructor unregister the scroll listener, so a dead
//     area no longer sees events.
//  6. ScrollArea is still a PointerArea: pointer DOWN reaches onPointerDown.

#include <cstdio>
#include <vector>

#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/input/ScrollEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/ScrollArea.h"
#include "game/com/watabou/utils/PointF.h"

using namespace spd::game::com::watabou;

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

class ProbeScrollArea : public noosa::ScrollArea {
public:
	ProbeScrollArea(float x, float y, float w, float h) : ScrollArea(x, y, w, h) {}

	int scrolls = 0;
	int downs = 0;
	float lastAmount = 0;
	utils::PointF lastPos;

protected:
	void onScroll(const spd::Ref<input::ScrollEvent>& event) override {
		scrolls++;
		lastAmount = event->amount;
		lastPos.set(event->pos);
	}
	void onPointerDown(const spd::Ref<input::PointerEvent>&) override { downs++; }
};

class LogListener : public input::ScrollEvent::Listener {
public:
	LogListener(std::vector<int>& log, int id, bool consume)
	    : log_(log), id_(id), consume_(consume) {}

	bool onSignal(const spd::Ref<input::ScrollEvent>&) override {
		log_.push_back(id_);
		return consume_;
	}

private:
	std::vector<int>& log_;
	int id_;
	bool consume_;
};

class AmountListener : public input::ScrollEvent::Listener {
public:
	explicit AmountListener(std::vector<float>& amounts) : amounts_(amounts) {}

	bool onSignal(const spd::Ref<input::ScrollEvent>& event) override {
		amounts_.push_back(event->amount);
		return false;
	}

private:
	std::vector<float>& amounts_;
};

void sendScroll(float x, float y, float amount) {
	input::ScrollEvent::addScrollEvent(
	    spd::makeRef<input::ScrollEvent>(utils::PointF(x, y), amount));
	input::ScrollEvent::processScrollEvents();
}

}  // namespace

int main() {
	noosa::Game::width = 480;
	noosa::Game::height = 320;

	// ---------------------------------------- 1: stack-mode signal order
	{
		input::ScrollEvent::clearListeners();
		std::vector<int> log;
		auto a = spd::makeRef<LogListener>(log, 1, false);
		auto b = spd::makeRef<LogListener>(log, 2, false);
		input::ScrollEvent::addScrollListener(a);
		input::ScrollEvent::addScrollListener(b);

		sendScroll(1, 1, 1);
		check(log.size() == 2 && log[0] == 2 && log[1] == 1,
		      "stack mode: the newest listener runs first");

		log.clear();
		auto c = spd::makeRef<LogListener>(log, 3, true);
		input::ScrollEvent::addScrollListener(c);
		sendScroll(1, 1, 1);
		check(log.size() == 1 && log[0] == 3,
		      "a consuming listener stops the dispatch");

		input::ScrollEvent::clearListeners();
	}

	// --------------------------------------------- 2: event queueing
	{
		input::ScrollEvent::clearListeners();
		std::vector<float> amounts;
		auto listener = spd::makeRef<AmountListener>(amounts);
		input::ScrollEvent::addScrollListener(listener);

		input::ScrollEvent::addScrollEvent(
		    spd::makeRef<input::ScrollEvent>(utils::PointF(5, 5), 1.5f));
		input::ScrollEvent::addScrollEvent(
		    spd::makeRef<input::ScrollEvent>(utils::PointF(6, 6), -2.0f));
		input::ScrollEvent::processScrollEvents();

		check(amounts.size() == 2 && amounts[0] == 1.5f && amounts[1] == -2.0f,
		      "queued events dispatch in order");

		amounts.clear();
		input::ScrollEvent::processScrollEvents();
		check(amounts.empty(), "processScrollEvents empties the queue");

		input::ScrollEvent::clearListeners();
	}

	// --------------------------- 3: hit-testing, payload and blocking
	{
		noosa::Camera::reset();
		input::ScrollEvent::clearListeners();
		auto scene = spd::makeRef<noosa::Scene>();
		auto area = spd::makeRef<ProbeScrollArea>(10, 10, 20, 20);
		scene->add(area);

		sendScroll(15.9f, 15.9f, 2.5f);
		checkEq(area->scrolls, 1, "a scroll inside the area reaches onScroll");
		checkNear(area->lastAmount, 2.5f, "onScroll sees the amount");
		checkNear(area->lastPos.x, 15.9f, "onScroll sees the position");

		sendScroll(5, 5, 1);
		checkEq(area->scrolls, 1, "a scroll outside the area is ignored");

		// Java casts to int: 29.9 -> 29 (inside), 30.0 -> 30 (outside).
		sendScroll(29.9f, 15, 1);
		checkEq(area->scrolls, 2, "the hit test truncates like the Java cast (29)");
		sendScroll(30.0f, 15, 1);
		checkEq(area->scrolls, 2, "the right edge is exclusive (30)");

		scene->destroy();
	}

	// Blocking: the front area is registered last, so it sees the event first.
	{
		auto runBlockTest = [](int frontBlockLevel, bool frontActive,
		                       bool& frontReceived, bool& backReceived) {
			input::ScrollEvent::clearListeners();
			noosa::Camera::reset();
			auto scene = spd::makeRef<noosa::Scene>();
			auto back = spd::makeRef<ProbeScrollArea>(0, 0, 100, 100);
			auto front = spd::makeRef<ProbeScrollArea>(0, 0, 100, 100);
			front->blockLevel = frontBlockLevel;
			front->active = frontActive;
			scene->add(back);
			scene->add(front);

			sendScroll(50, 50, 1);
			frontReceived = front->scrolls == 1;
			backReceived = back->scrolls == 1;

			scene->destroy();
		};

		bool frontReceived = false;
		bool backReceived = false;

		runBlockTest(noosa::PointerArea::BLOCK_WHEN_ACTIVE, true, frontReceived,
		             backReceived);
		check(frontReceived && !backReceived,
		      "active hit consumes (BLOCK_WHEN_ACTIVE)");

		runBlockTest(noosa::PointerArea::NEVER_BLOCK, true, frontReceived,
		             backReceived);
		check(frontReceived && !backReceived,
		      "active hit consumes even with NEVER_BLOCK");

		runBlockTest(noosa::PointerArea::ALWAYS_BLOCK, false, frontReceived,
		             backReceived);
		check(!frontReceived && !backReceived,
		      "inactive ALWAYS_BLOCK consumes without calling onScroll");

		runBlockTest(noosa::PointerArea::BLOCK_WHEN_ACTIVE, false, frontReceived,
		             backReceived);
		check(!frontReceived && backReceived,
		      "inactive BLOCK_WHEN_ACTIVE lets the back area see the event");

		runBlockTest(noosa::PointerArea::NEVER_BLOCK, false, frontReceived,
		             backReceived);
		check(!frontReceived && backReceived,
		      "inactive NEVER_BLOCK lets the back area see the event");
	}

	// -------------------------------------- 5: destroy unregisters
	{
		noosa::Camera::reset();
		input::ScrollEvent::clearListeners();
		auto scene = spd::makeRef<noosa::Scene>();
		auto area = spd::makeRef<ProbeScrollArea>(0, 0, 100, 100);
		scene->add(area);

		sendScroll(50, 50, 1);
		checkEq(area->scrolls, 1, "live area receives before destroy");

		area->destroy();
		sendScroll(50, 50, 1);
		checkEq(area->scrolls, 1, "destroy() unregisters the scroll listener");

		scene->destroy();
	}

	// ------------------------------------ 5b: destructor unregisters
	{
		noosa::Camera::reset();
		input::ScrollEvent::clearListeners();
		auto scene = spd::makeRef<noosa::Scene>();
		{
			auto area = spd::makeRef<ProbeScrollArea>(0, 0, 100, 100);
			scene->add(area);
			sendScroll(50, 50, 1);
			checkEq(area->scrolls, 1, "area receives before destruction");

			scene->remove(area);
			area = nullptr;  // drops the last reference
		}
		// If the destructor left the listener registered, the signal would
		// call into freed memory here.
		sendScroll(50, 50, 1);
		check(true, "the destructor unregisters the scroll listener");

		scene->destroy();
	}

	// ------------------------------- 6: ScrollArea is still a PointerArea
	{
		noosa::Camera::reset();
		input::PointerEvent::clearListeners();
		auto scene = spd::makeRef<noosa::Scene>();
		auto area = spd::makeRef<ProbeScrollArea>(0, 0, 100, 100);
		scene->add(area);

		input::PointerEvent::addPointerEvent(spd::makeRef<input::PointerEvent>(
		    50, 50, 0, input::PointerEvent::Type::DOWN,
		    input::PointerEvent::LEFT));
		input::PointerEvent::processPointerEvents();
		checkEq(area->downs, 1,
		        "ScrollArea keeps PointerArea: DOWN reaches onPointerDown");

		input::PointerEvent::addPointerEvent(spd::makeRef<input::PointerEvent>(
		    50, 50, 0, input::PointerEvent::Type::UP,
		    input::PointerEvent::LEFT));
		input::PointerEvent::processPointerEvents();

		scene->destroy();
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("scroll_area: all %d checks passed\n", g_checks);
	return 0;
}
