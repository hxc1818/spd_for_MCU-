// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.
// ConnectionRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   connection/ConnectionRoom.java (84 lines)
//
// WHAT THIS IS: the abstract base of the tunnel rooms the builders insert
// between real rooms, plus the depth-dependent createRoom() table. All six
// concrete connection rooms (TunnelRoom, BridgeRoom, PerimeterRoom,
// WalkwayRoom, RingTunnelRoom, RingBridgeRoom) are ported in this batch, so
// the table is complete; an entry that is ever removed from the port aborts
// loudly with its binary name instead of silently returning a different room.
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace connection {

class ConnectionRoom : public Room {
public:
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection."
		"ConnectionRoom";

	// Java: @Override public int minWidth() { return 3; } / maxWidth 10 /
	// minHeight 3 / maxHeight 10 (:33-39)
	int minWidth() const override;
	int maxWidth() const override;
	int minHeight() const override;
	int maxHeight() const override;

	// Java: @Override public int minConnections(int direction) (:41-45)
	int minConnections(int direction) const override;

	// -fno-rtti type test: true for ConnectionRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Java: public static ConnectionRoom createRoom() (:81-83). The table of
	// six classes is complete; a missing port aborts with the Java name.
	static spd::Ref<ConnectionRoom> createRoom();
};

}  // namespace connection
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
