// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.
// RingTunnelRoom (SPN v4.0.3)
//
// Faithful port of the Java class: a TunnelRoom whose connection space is at
// least a 3x3 ring with a wall in the middle, cached after the first call
// (Java `connSpace == null`).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/TunnelRoom.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace connection {

class RingTunnelRoom : public TunnelRoom {
public:
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection."
		"RingTunnelRoom";

	int minWidth() const override;
	int minHeight() const override;

	void paint(Level& level) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	spd::game::com::watabou::utils::Rect getConnectionSpace() override;

private:
	bool hasConnSpace = false;
	spd::game::com::watabou::utils::Rect connSpace;
};

}  // namespace connection
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
