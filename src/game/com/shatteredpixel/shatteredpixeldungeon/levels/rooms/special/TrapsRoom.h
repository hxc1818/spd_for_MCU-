// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.TrapsRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/TrapsRoom.java (172 lines)
//
// WHAT THIS IS: the trap room. It picks one trap family from the depth's
// region table (or a chasm variant on a 1-in-4 draw), fills the room with that
// terrain, carves a safe walkway from the door, arms every TRAP tile with a
// fresh instance of the chosen trap, and places a pedestal/chest prize (or a
// plain chest when the room is a chasm). A Potion of Levitation is spawned
// elsewhere on the floor.
//
// PORTED: the size overrides (6..8), the whole paint layout, the trap-family
// draw, the per-region table (every named trap exists in this tree), the trap
// arming loop, the chest/pedestal branch and prize() in full.
//
// REPRESENTATION DECISIONS
//   * Java's `Class<? extends Trap>[][] levelTraps` becomes per-region arrays
//     of dotted Java names, resolved through the save registry on demand (a
//     static array of spd::Class* could run before the registry is populated).
//   * Level::setTrap(Trap, int) is not ported at this commit, so its Java body
//     is reproduced from Level's public members in setTrapAt() -- the map state
//     the rest of paint() depends on is identical.
//
// UNPORTED DEPENDENCIES (TODO at each site in the .cpp): Level::drop() is a
// loud stub (Item/Heap), so prize placement aborts after the draws Java makes
// before it.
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

class TrapsRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"TrapsRoom";

	TrapsRoom() = default;
	~TrapsRoom() override = default;

	// Java: @Override public int minWidth() (:51-52) / maxWidth() (:53) /
	// minHeight() (:55-56) / maxHeight() (:57)
	int minWidth() const override;
	int maxWidth() const override;
	int minHeight() const override;
	int maxHeight() const override;

	// Java: public void paint( Level level ) (:59-123)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
	// -fno-rtti type test: true for TrapsRoom, SpecialRoom and Room.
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
