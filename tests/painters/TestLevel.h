// Test fixture for the Painter suite: the smallest concrete Level.
//
// Level is abstract in Java too (build/createMobs/createItems are abstract),
// so a painter test that paints needs an instance. Header-only and local to
// tests/painters, which tools/check_includes.py allows.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace testpainters {

class TestLevel
	: public spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::
	      Level {
public:
	// Deliberately NOT registered: no test bundles it by name.
	static constexpr const char* JAVA_NAME = "com.testpainters.TestLevel";

	const char* javaClassName() const override { return JAVA_NAME; }

	// Build a w x h map so a painter can write into it (Level::setSize fills
	// WALL, or CHASM on the CHASM feeling, and sizes PathFinder).
	void makeLevel(int w, int h) { setSize(w, h); }

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

}  // namespace testpainters
