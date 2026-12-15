// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.GrassyGraveRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/GrassyGraveRoom.java (70 lines)
//
// WHAT THIS IS: a grass-floored graveyard. Merging with another GrassyGraveRoom
// (or a PlantsRoom) turns the shared seam into grass; the paint lays grass and
// drops one tomb per two tiles along the longer axis, one of them a random
// generator item and the rest gold.
//
// MERGE CHECK: Java uses `instanceof`; with -fno-rtti the port asks
// Room::isInstanceOf by Java class name (Room.h). PlantsRoom is unported, so
// its name can never match yet -- the literal is kept so the branch starts
// working the moment PlantsRoom is ported and chains its name.
//
// PAINT: Level::drop is a loud stub in this build (Item/Heap placement is not
// wired into the level), so paint compiles and follows Java exactly but cannot
// run to completion until that lands.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class GrassyGraveRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"GrassyGraveRoom";

	// Java: @Override public void merge(Level l, Room other, Rect merge,
	//                                    int mergeTerrain) (:36-44)
	void merge(Level& l, Room& other,
	           const spd::game::com::watabou::utils::Rect& merge,
	           int mergeTerrain) override;

	// Java: @Override public void paint(Level level) (:46-69)
	void paint(Level& level) override;

	// -fno-rtti type test: `instanceof GrassyGraveRoom` in other rooms.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
