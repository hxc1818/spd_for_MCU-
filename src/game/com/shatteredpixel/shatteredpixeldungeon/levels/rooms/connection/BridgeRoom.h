// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.BridgeRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   connection/BridgeRoom.java
//
// WHAT THIS IS: a TunnelRoom over chasm, cutting chasm between adjacent
// bridge-like rooms. paint() calls TunnelRoom::paint() (so the tunnel RNG
// order is the parent's) after filling the border with chasm.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/TunnelRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace connection {

class BridgeRoom : public TunnelRoom {
public:
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection."
		"BridgeRoom";

	void paint(Level& level) override;
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace connection
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
