// Test fixture for the Level/Dungeon suite: the smallest concrete Level.
//
// Level is abstract in Java too (build/createMobs/createItems are abstract),
// so every test that wants an instance needs a subclass. This one implements
// the three hooks with observable counters and a configurable build(), which
// is exactly what Level::create() drives.
//
// Header-only and shared by tests/dungeon/*.cpp; the include is local to this
// directory, which tools/check_includes.py allows.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace testdungeon {

class TestLevel : public spd::game::com::shatteredpixel::shatteredpixeldungeon::
                      levels::Level {
public:
    // The registry name of this fixture. It is deliberately NOT registered:
    // Level exposes a pure javaClassName() and tests never bundle this class
    // by name. Tests that exercise name-based branches (e.g. Dungeon's Mining
    // level check) override javaName with a real dotted class name.
    static constexpr const char* JAVA_NAME = "com.testdungeon.TestLevel";

    const char* javaName = JAVA_NAME;

    int buildCalls = 0;
    int mobsCreated = 0;
    int itemsCreated = 0;

    // build() behaviour: optionally resize the level, then return
    // `buildCalls >= buildTrueAtCall` (default: true on the first call).
    int buildTrueAtCall = 1;
    int buildWidth = 0;
    int buildHeight = 0;

    const char* javaClassName() const override { return javaName; }

protected:
    bool build() override {
        ++buildCalls;
        if (buildWidth > 0 && buildHeight > 0) {
            setSize(buildWidth, buildHeight);
        }
        return buildCalls >= buildTrueAtCall;
    }

    void createMobs() override { ++mobsCreated; }

    void createItems() override { ++itemsCreated; }
};

// Fill a rectangle of the map with one terrain id (inclusive bounds), the way
// a level painter would. Does not update the flag arrays -- call
// buildFlagMaps() afterwards.
inline void paint(spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level& level,
                  int left, int top, int right, int bottom, int32_t terrain) {
    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++) {
            level.map[static_cast<size_t>(x + y * level.width())] = terrain;
        }
    }
}

}  // namespace testdungeon
