// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.StorageRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/StorageRoom.java (75 lines)
//
// WHAT THIS IS: the barricaded storage room. A walled room of EMPTY_SP floor
// holding three or four drops -- the first may be a Honeypot, the rest are
// prizes -- behind a barricaded door, with a Potion of Liquid Flame spawned
// elsewhere on the floor.
//
// PORTED: the whole layout and drop loop, the honeypot coin flip, the prize
// generator, the barricade and the potion spawn.
//
// REPRESENTATION DECISIONS: none beyond the base class's -- Java's local
// honeyPot flag and the map/heaps retry loop are kept literally (the map read
// is bounds-checked like Java's array access).
//
// UNPORTED DEPENDENCIES: Level::drop() is a loud stub (Item/Heap), so the loop
// aborts at its first drop after the draws Java makes before it. Java's
// findPrizeItem() is ported for an empty spawn list (the only state reachable
// here) and aborts on a non-empty one.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

class StorageRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"StorageRoom";

	StorageRoom() = default;
	~StorageRoom() override = default;

	// Java: public void paint( Level level ) (:35-58)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
	// -fno-rtti type test: true for StorageRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
