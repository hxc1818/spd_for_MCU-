// Test fixture for the Mob suite: the smallest concrete Level plus helpers.
//
// Level is abstract in Java too (build/createMobs/createItems are abstract),
// so every test that wants an instance needs a subclass. Header-only and
// shared by tests/mobs/*.cpp; a copy of tests/dungeon/TestLevel.h because
// check_includes forbids `../` includes across test suites.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"

namespace testmobs {

class TestLevel
	: public spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::
	      Level {
public:
	static constexpr const char* JAVA_NAME = "com.testmobs.TestLevel";

	const char* javaName = JAVA_NAME;

	int buildCalls = 0;
	int mobsCreated = 0;
	int itemsCreated = 0;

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

// Fill a rectangle of the map with one terrain id (inclusive bounds).
inline void paint(
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level& level,
	int left, int top, int right, int bottom, int32_t terrain) {
	for (int y = top; y <= bottom; y++) {
		for (int x = left; x <= right; x++) {
			level.map[static_cast<size_t>(x + y * level.width())] = terrain;
		}
	}
}

// w x h fully open floor: every cell passable, none solid/avoided, openSpace
// true. This is the only level shape the mob tests need unless they say
// otherwise.
inline void makeOpen(
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level& level,
	int w, int h) {
	level.setSize(w, h);
	paint(level, 0, 0, w - 1, h - 1,
	      spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::
	          Terrain::EMPTY);
	level.buildFlagMaps();
}

// Apply an ASCII map ('#' wall, '.' floor, other chars floor) to an existing
// level of the same dimensions, then rebuild the flag maps.
inline void applyMap(
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level& level,
	const char* const* rows) {
	using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
	for (int y = 0; y < level.height(); y++) {
		const char* row = rows[y];
		for (int x = 0; x < level.width(); x++) {
			level.map[static_cast<size_t>(x + y * level.width())] =
				row[x] == '#' ? Terrain::WALL : Terrain::EMPTY;
		}
	}
	level.buildFlagMaps();
}

}  // namespace testmobs
