// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.TunnelRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   connection/TunnelRoom.java
//
// WHAT THIS IS: tunnels along the room centre with straight lines. It is the
// base of BridgeRoom and RingTunnelRoom, and its getDoorCenter() is the one
// place connection-room painting consumes RNG (two Random.Float() rounding
// draws per door centre).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/ConnectionRoom.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace connection {

class TunnelRoom : public ConnectionRoom {
public:
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection."
		"TunnelRoom";

	// Java: public void paint(Level level)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// returns the space which all doors must connect to (usually 1 cell, but
	// can be more). Inclusive of right/bottom, like rooms.
	// Java: protected Rect getConnectionSpace()
	virtual spd::game::com::watabou::utils::Rect getConnectionSpace();

	// returns a point equidistant from all doors this room has
	// Java: protected final Point getDoorCenter()
	spd::game::com::watabou::utils::Point getDoorCenter();
};

}  // namespace connection
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
