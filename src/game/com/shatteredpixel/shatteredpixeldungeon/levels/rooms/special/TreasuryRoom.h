// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.TreasuryRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/TreasuryRoom.java (78 lines)
//
// WHAT THIS IS: the locked treasury. A walled empty room with a central statue,
// two or three piles of loot (chests or plain heaps -- a chest may be a mimic),
// six extra gold piles for the heap variant, a locked door and an iron key
// spawned elsewhere on the floor.
//
// PORTED: the whole layout, the chest/heap draw, the count draw, the position
// retry loops, the mimic chance (MimicTooth::mimicChanceMultiplier() and the
// Mimic branch), the extra-gold loop, the locked door and the key spawn.
//
// REPRESENTATION DECISIONS: Heap::Type is a scoped enum, so the ternary stays
// typed; Java's `Class` literal for TrinketCatalyst is a registry lookup
// (TrinketCatalyst is ported and registered).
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

class TreasuryRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"TreasuryRoom";

	TreasuryRoom() = default;
	~TreasuryRoom() override = default;

	// Java: public void paint( Level level ) (:39-77)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
	// -fno-rtti type test: true for TreasuryRoom, SpecialRoom and Room.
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
