// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// RegionDecoLineEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/RegionDecoLineEntranceRoom.java
//
// WHAT THIS IS: the statue-line entrance room with its decoration terrain
// swapped from statues to REGION_DECO. It adds no paint() of its own: the
// inherited StatueLineEntranceRoom paint runs unchanged and reads decoTerrain()
// virtually, exactly like Java. No sizeCatProbs() override exists in Java, so
// the inherited size table (and its single constructor draw) is unchanged.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/StatueLineEntranceRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

class RegionDecoLineEntranceRoom : public StatueLineEntranceRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"RegionDecoLineEntranceRoom";

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: @Override protected int decoTerrain() { return Terrain.REGION_DECO; }
	int decoTerrain() override;
};

}  // namespace entrance
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
