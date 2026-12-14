// Tests for the noosa ui Component port.
//
// WHAT THIS PINS
//  1. setPos/setSize/setRect/fill return `this` and move the rectangle
//     accessors (left/right/centerX/top/bottom/centerY/width/height).
//  2. inside() is inclusive on left/top and exclusive on right/bottom.
//  3. The two-phase construction hook: the constructor does NOT call
//     createChildren(), init() does, and layout() runs once per rectangle
//     change (setPos/setSize/setRect/fill).
//  4. Component still behaves as a Group: add() links a child and destroy()
//     destroys and empties it.

#include <cstdio>

#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/ui/Component.h"

using spd::game::com::watabou::noosa::Gizmo;
using spd::game::com::watabou::noosa::ui::Component;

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

// Counts the protected hooks so the test can observe when they run.
class ProbeComponent : public Component {
public:
	int createCount = 0;
	int layoutCount = 0;

protected:
	void createChildren() override { ++createCount; }
	void layout() override { ++layoutCount; }
};

// A Gizmo child that records whether it was destroyed.
class ProbeChild : public Gizmo {
public:
	bool destroyed = false;

	void destroy() override {
		destroyed = true;
		Gizmo::destroy();
	}
};

}  // namespace

int main() {
	// ------------------------------------------------------- 1: rectangle
	{
		Component c;
		check(c.setPos(10.0f, 20.0f) == &c, "setPos returns this");
		checkNear(c.left(), 10.0f, "setPos left");
		checkNear(c.top(), 20.0f, "setPos top");

		check(c.setSize(100.0f, 50.0f) == &c, "setSize returns this");
		checkNear(c.width(), 100.0f, "setSize width");
		checkNear(c.height(), 50.0f, "setSize height");
		checkNear(c.right(), 110.0f, "setSize right");
		checkNear(c.centerX(), 60.0f, "setSize centerX");
		checkNear(c.bottom(), 70.0f, "setSize bottom");
		checkNear(c.centerY(), 45.0f, "setSize centerY");

		check(c.setRect(0.0f, 0.0f, 200.0f, 80.0f) == &c,
		      "setRect returns this");
		checkNear(c.left(), 0.0f, "setRect left");
		checkNear(c.top(), 0.0f, "setRect top");
		checkNear(c.width(), 200.0f, "setRect width");
		checkNear(c.height(), 80.0f, "setRect height");
		checkNear(c.right(), 200.0f, "setRect right");
		checkNear(c.centerX(), 100.0f, "setRect centerX");
		checkNear(c.bottom(), 80.0f, "setRect bottom");
		checkNear(c.centerY(), 40.0f, "setRect centerY");

		Component other;
		other.setRect(3.0f, 4.0f, 5.0f, 6.0f);
		check(c.fill(other) == &c, "fill returns this");
		checkNear(c.left(), 3.0f, "fill left");
		checkNear(c.top(), 4.0f, "fill top");
		checkNear(c.width(), 5.0f, "fill width");
		checkNear(c.height(), 6.0f, "fill height");
		checkNear(c.right(), 8.0f, "fill right");
		checkNear(c.bottom(), 10.0f, "fill bottom");
	}

	// ------------------------------------------------------- 2: inside
	{
		Component c;
		c.setRect(10.0f, 20.0f, 100.0f, 50.0f);

		check(c.inside(10.0f, 20.0f), "inside includes left/top corner");
		check(c.inside(50.0f, 40.0f), "inside includes interior point");
		check(c.inside(109.5f, 69.5f), "inside just before right/bottom");
		check(!c.inside(9.5f, 20.0f), "inside excludes below-left");
		check(!c.inside(10.0f, 19.5f), "inside excludes above-top");
		check(!c.inside(110.0f, 20.0f), "inside excludes right edge");
		check(!c.inside(10.0f, 70.0f), "inside excludes bottom edge");
	}

	// ------------------------------------------- 3: createChildren/layout
	{
		ProbeComponent c;
		checkEq(c.createCount, 0, "constructor does not call createChildren");
		checkEq(c.layoutCount, 0, "constructor does not call layout");

		c.init();
		checkEq(c.createCount, 1, "init calls createChildren once");
		checkEq(c.layoutCount, 0, "init does not call layout");

		c.setPos(1.0f, 2.0f);
		checkEq(c.layoutCount, 1, "setPos calls layout");
		c.setSize(3.0f, 4.0f);
		checkEq(c.layoutCount, 2, "setSize calls layout");
		c.setRect(5.0f, 6.0f, 7.0f, 8.0f);
		checkEq(c.layoutCount, 3, "setRect calls layout");

		Component other;
		other.setRect(9.0f, 10.0f, 11.0f, 12.0f);
		c.fill(other);
		checkEq(c.layoutCount, 4, "fill calls layout");
		checkEq(c.createCount, 1, "createChildren only runs through init");
	}

	// ------------------------------------------- 4: inherited Group lifecycle
	{
		Component c;
		auto child = spd::makeRef<ProbeChild>();

		check(c.add(child) == child, "Component.add returns the member");
		checkEq(c.length, 1, "Component.add increments length");
		check(child->parent == &c, "Component.add sets parent");

		c.destroy();
		checkEq(c.length, 0, "Component.destroy empties the group");
		check(child->destroyed, "Component.destroy destroys the child");
		check(child->parent == nullptr, "Component.destroy clears parent");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("component: all %d checks passed\n", g_checks);
	return 0;
}
