// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.Terrain
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.java
//
// WHAT THIS IS: the terrain id space and the per-id flag table. Java declares
// every id as a plain `public static final int`, and level tiles store those
// ints, so the port keeps int32_t constants -- not a scoped enum -- with the
// SAME names and values. The numbers ARE the save format: Level tiles are
// serialized as ints, level arrays are indexed by them, and discover() maps a
// secret id to its revealed id. Renumbering anything corrupts saves.
//
// The 40 named ids are exactly 0..39 (a permutation), but Java declares them
// in non-numeric order (ENTRANCE_SP is 37, declared next to ENTRANCE = 7).
// tests/levels/test_terrain.cpp pins the complete name -> ordinal table.
//
// flags is `int[256]` in Java, indexed by terrain id. Here it is a fixed-size
// std::array -- no heap -- filled at static-init time from a constexpr builder
// (Terrain.cpp). Java's array reference is final but its elements are
// mutable; nothing in the reference tree ever writes to it, so the port
// exposes it as const rather than carrying silently writable global state.
//
// NOTE: this SPD version has NO TRANSITION flag. The flag bits are PASSABLE,
// LOS_BLOCKING, FLAMABLE, SECRET, SOLID, AVOID, LIQUID and PIT, exactly as
// declared in Terrain.java:73-80.
#pragma once

#include <array>
#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class Terrain {
public:
	// Java: public static final int ... (:26-71), in Java's declaration
	// order. These ids are serialized in saves -- see the header note.
	static constexpr int32_t CHASM = 0;
	static constexpr int32_t EMPTY = 1;
	static constexpr int32_t GRASS = 2;
	static constexpr int32_t EMPTY_WELL = 3;
	static constexpr int32_t WALL = 4;
	static constexpr int32_t DOOR = 5;
	static constexpr int32_t OPEN_DOOR = 6;
	static constexpr int32_t ENTRANCE = 7;
	static constexpr int32_t ENTRANCE_SP = 37;
	static constexpr int32_t EXIT = 8;
	static constexpr int32_t EMBERS = 9;
	static constexpr int32_t LOCKED_DOOR = 10;
	static constexpr int32_t HERO_LKD_DR = 38;  // locked by the skeleton key
	static constexpr int32_t CRYSTAL_DOOR = 31;
	static constexpr int32_t PEDESTAL = 11;
	static constexpr int32_t WALL_DECO = 12;
	static constexpr int32_t BARRICADE = 13;
	static constexpr int32_t EMPTY_SP = 14;
	static constexpr int32_t HIGH_GRASS = 15;
	static constexpr int32_t FURROWED_GRASS = 30;

	static constexpr int32_t SECRET_DOOR = 16;
	static constexpr int32_t SECRET_TRAP = 17;
	static constexpr int32_t TRAP = 18;
	static constexpr int32_t INACTIVE_TRAP = 19;

	static constexpr int32_t EMPTY_DECO = 20;
	static constexpr int32_t LOCKED_EXIT = 21;
	static constexpr int32_t UNLOCKED_EXIT = 22;
	static constexpr int32_t WELL = 24;
	static constexpr int32_t BOOKSHELF = 27;
	static constexpr int32_t ALCHEMY = 28;

	// Regular empty tile that can't be overridden, used for custom visuals.
	static constexpr int32_t CUSTOM_DECO_EMPTY = 32;
	// Solid environment decorations.
	static constexpr int32_t CUSTOM_DECO = 23;      // reuses the old sign id
	static constexpr int32_t CUSTOM_DECO_WTR = 39;  // needs water passthrough
	static constexpr int32_t STATUE = 25;
	static constexpr int32_t STATUE_SP = 26;
	// These decorations are environment-specific.
	static constexpr int32_t REGION_DECO = 33;
	static constexpr int32_t REGION_DECO_ALT = 34;
	static constexpr int32_t MINE_CRYSTAL = 35;
	static constexpr int32_t MINE_BOULDER = 36;

	static constexpr int32_t WATER = 29;

	// Java: flag bits (:73-80).
	static constexpr int32_t PASSABLE = 0x01;
	static constexpr int32_t LOS_BLOCKING = 0x02;
	static constexpr int32_t FLAMABLE = 0x04;
	static constexpr int32_t SECRET = 0x08;
	static constexpr int32_t SOLID = 0x10;
	static constexpr int32_t AVOID = 0x20;
	static constexpr int32_t LIQUID = 0x40;
	static constexpr int32_t PIT = 0x80;

	// Java: public static final int[] flags = new int[256]; (:82),
	// initialised by the static block at :83-129.
	static const std::array<int32_t, 256> flags;

	// Java: public static int discover(int terr) (:131-140).
	static int32_t discover(int32_t terr);
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
