// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.
// ConnectionRoom (SPN v4.0.3). See ConnectionRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/ConnectionRoom.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/BridgeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/PerimeterRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/RingBridgeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/RingTunnelRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/TunnelRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/WalkwayRoom.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace connection {

using spd::game::com::watabou::utils::Random;

// Java: @Override public int minWidth() { return 3; } (:34)
int ConnectionRoom::minWidth() const { return 3; }
// Java: public int maxWidth() { return 10; } (:35)
int ConnectionRoom::maxWidth() const { return 10; }
// Java: @Override public int minHeight() { return 3; } (:38)
int ConnectionRoom::minHeight() const { return 3; }
// Java: public int maxHeight() { return 10; } (:39)
int ConnectionRoom::maxHeight() const { return 10; }

// Java: @Override public int minConnections(int direction) (:42-45)
int ConnectionRoom::minConnections(int direction) const {
	if (direction == ALL) return 2;
	return 0;
}

bool ConnectionRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       Room::isInstanceOf(javaClassName);
}

// Java: public static ConnectionRoom createRoom() (:81-83)
spd::Ref<ConnectionRoom> ConnectionRoom::createRoom() {
	// Java: rooms = { TunnelRoom, BridgeRoom, PerimeterRoom, WalkwayRoom,
	//                 RingTunnelRoom, RingBridgeRoom } (:49-58)
	//
	// Direct factories, not registry lookups: every entry is ported, and a
	// function-pointer reference keeps each room's registration TU in the
	// link (a static library prunes unreferenced members, which would make a
	// registry lookup fail at runtime for a class that merely is not linked).
	struct Entry {
		const char* name;
		ConnectionRoom* (*factory)();
	};
	static const Entry kEntries[] = {
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.TunnelRoom",
		 []() -> ConnectionRoom* { return new TunnelRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.BridgeRoom",
		 []() -> ConnectionRoom* { return new BridgeRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.PerimeterRoom",
		 []() -> ConnectionRoom* { return new PerimeterRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.WalkwayRoom",
		 []() -> ConnectionRoom* { return new WalkwayRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.RingTunnelRoom",
		 []() -> ConnectionRoom* { return new RingTunnelRoom(); }},
		{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.RingBridgeRoom",
		 []() -> ConnectionRoom* { return new RingBridgeRoom(); }},
	};

	// Java: private static float[][] chances = new float[27][] (:60-79).
	// Rows not listed stay null; row 21 aliases row 5.
	static const float r1[] = {20, 1, 0, 2, 2, 1};
	static const float r5[] = {20, 0, 0, 0, 0, 0};
	static const float r6[] = {0, 0, 22, 3, 0, 0};
	static const float r11[] = {12, 0, 0, 5, 5, 3};
	static const float r16[] = {0, 0, 18, 3, 3, 1};
	static const float r22[] = {15, 4, 0, 2, 3, 2};
	static const float* const kRows[27] = {
		nullptr, r1, r1, r1, r1, r5,  // 0-5
		r6, r6, r6, r6, r6, r11,      // 6-11
		r11, r11, r11, r11, r16, r16, // 12-17
		r16, r16, r16, r5, r22, r22,  // 18-23
		r22, r22, r22,               // 24-26
	};

	const int depth = Dungeon::depth;
	if (depth < 0 || depth >= 27) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ConnectionRoom::createRoom(): Dungeon.depth %d", depth);
	}
	const float* const row = kRows[depth];
	if (row == nullptr) {
		// Java: Random.chances(null) -> NullPointerException.
		spd::throwJavaException(
			"NullPointerException",
			"ConnectionRoom::createRoom(): no chance table for depth %d",
			depth);
	}
	const int index = Random::chances(row, 6);
	if (index < 0) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ConnectionRoom::createRoom(): chances() returned %d", index);
	}
	const Entry& entry = kEntries[index];
	ConnectionRoom* const raw = entry.factory();
	if (raw == nullptr ||
	    std::strcmp(raw->javaClassName(), entry.name) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"ConnectionRoom::createRoom(): table entry %s built %s", entry.name,
			raw == nullptr ? "null" : raw->javaClassName());
	}
	return spd::Ref<ConnectionRoom>(raw);
}

}  // namespace connection
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
