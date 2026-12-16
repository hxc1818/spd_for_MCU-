// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// RegionDecoLineExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/RegionDecoLineExitRoom.java (33 lines) on StatueLineExitRoom.
//
// WHAT THIS IS: StatueLineExitRoom with the decoration terrain changed from
// STATUE to REGION_DECO. It only overrides decoTerrain(); the paint and the
// exit placement are the parent's.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/StatueLineExitRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class RegionDecoLineExitRoom : public StatueLineExitRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"RegionDecoLineExitRoom";

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: @Override protected int decoTerrain() (:28-31)
	int decoTerrain() override;
};

}  // namespace exit
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
