// Test fixture for the Room suite: the smallest concrete Level.
//
// Level is abstract in Java too (build/createMobs/createItems are abstract),
// so a room test that paints needs an instance. This one implements the three
// hooks with observable counters; setSize() gives it a map of the requested
// size (filled with WALL, like Level.setSize).
//
// Header-only and local to tests/rooms, which tools/check_includes.py allows.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace testrooms {

class TestLevel : public spd::game::com::shatteredpixel::shatteredpixeldungeon::
                      levels::Level {
public:
    // The registry name of this fixture. Deliberately NOT registered: no test
    // bundles it by name.
    static constexpr const char* JAVA_NAME = "com.testrooms.TestLevel";

    int buildCalls = 0;
    int mobsCreated = 0;
    int itemsCreated = 0;

    const char* javaClassName() const override { return JAVA_NAME; }

    // Build a w x h map so a painter can write into it.
    void makeLevel(int w, int h) { setSize(w, h); }

protected:
    bool build() override {
        ++buildCalls;
        return true;
    }

    void createMobs() override { ++mobsCreated; }

    void createItems() override { ++itemsCreated; }
};

}  // namespace testrooms
