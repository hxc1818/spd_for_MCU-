// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PitRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/PitRoom.java (117 lines)
//
// WHAT THIS IS: the crystal-key pit room. A walled room with a well on the
// edge opposite the entrance, a skeleton heap in the middle holding one main
// piece of loot (ring / artifact / equipment), one or two extra prizes and the
// floor's crystal key. Traps and grass are refused so the well stays visible
// from the door.
//
// PORTED: the four size overrides, the full paint layout (well placement and
// its Random.Int(2) draw), the main-loot do/while over Generator, the extra
// prize count and the crystal key, plus the two canPlace* refusals and the
// prize() generator draw.
//
// REPRESENTATION DECISIONS
//   * Java's nullable `Point well` is a bool-guarded Point: a missing edge
//     branch is Java's null and raises the same NullPointerException at
//     Painter.set.
//   * Challenges.isItemBlocked(Item) takes the one fact its Java body derives
//     from the item (`item instanceof Dewdrop`); Dewdrop is unported, so the
//     port asks Item::isInstanceOf for its dotted name (always false today).
//
// UNPORTED DEPENDENCIES (TODO at each site in the .cpp): Level::drop() is a
// loud stub (Item/Heap), so the skeleton/prize/key placement aborts after the
// draws Java makes before it.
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

class PitRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PitRoom";

	PitRoom() = default;
	~PitRoom() override = default;

	// Java: @Override public int minWidth() (:39) / minHeight() (:40) /
	// maxWidth() (:43) / maxHeight() (:44)
	int minWidth() const override;
	int maxWidth() const override;
	int minHeight() const override;
	int maxHeight() const override;

	// Java: public void paint( Level level ) (:46-95)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceTrap(Point p) (:106-111)
	bool canPlaceTrap(const spd::game::com::watabou::utils::Point& p) const override;
	// Java: @Override public boolean canPlaceGrass(Point p) (:113-116)
	bool canPlaceGrass(const spd::game::com::watabou::utils::Point& p) const override;

	// Registry identity.
	const char* javaClassName() const override;
	// -fno-rtti type test: true for PitRoom, SpecialRoom and Room.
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
