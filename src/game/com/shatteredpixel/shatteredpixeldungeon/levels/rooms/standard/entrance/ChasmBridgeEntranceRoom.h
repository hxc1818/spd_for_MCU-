// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// ChasmBridgeEntranceRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/entrance/ChasmBridgeEntranceRoom.java
//
// WHAT THIS IS: the chasm-bridge standard room as a level entrance. It raises
// the minimum size to 7, then picks a random inner cell outside the chasm
// strip (and with no mob), clears its 8 neighbours to EMPTY, writes ENTRANCE
// and records a REGULAR_ENTRANCE transition. No sizeCatProbs() override
// exists in Java, so the inherited size table (and its single constructor
// draw) is unchanged.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/ChasmBridgeRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

class ChasmBridgeEntranceRoom : public ChasmBridgeRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance."
		"ChasmBridgeEntranceRoom";

	// Java: @Override public int minWidth()/minHeight()
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public boolean isEntrance() { return true; }
	bool isEntrance() const override;

	// Java: @Override public void paint(Level level)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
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
