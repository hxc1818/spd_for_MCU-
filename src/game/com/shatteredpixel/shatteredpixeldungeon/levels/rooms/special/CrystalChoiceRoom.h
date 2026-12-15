// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.CrystalChoiceRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/CrystalChoiceRoom.java (138 lines)
//
// WHAT THIS IS: the crystal-key choice room. A small entry corridor leads to
// two crystal-door-guarded prize rooms; one gets 3-4 random potions/scrolls,
// the other a chest with a wand/ring/artifact. It also hands out a CrystalKey
// and an IronKey and locks the entrance.
//
// PORTED
//   * minWidth()/minHeight() = 7 (:40-42);
//   * paint() (:44-137) in full: the four entrance-side layouts with every
//     centre() draw, the crystal doors, the fills, the room swap, the reward
//     loop with its placement retry, the hidden chest and the two keys.
//
// REPRESENTATION DECISIONS
//   * Java's `Room room1/room2` references become pointers so the swap is a
//     pointer swap (Room is non-copyable: a Room owns graph links).
//   * `room1.square()` in Java calls Rect.square(), which calls the
//     OVERRIDDEN Room.width()/height() (inclusive). The ported Rect's
//     width()/height() are non-virtual, so the port computes
//     width()*height() explicitly on the Room -- same inclusive value.
//   * Generator.Category varargs `Random.oneOf(POTION, SCROLL)` become a
//     two-element array plus Random.oneOf(array, 2), which draws Int(2) exactly
//     like Java's varargs version.
//
// UNPORTED DEPENDENCIES: Level::drop (loud stub); Generator selections that
// name unported item classes (loud refusal inside Generator).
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

class CrystalChoiceRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"CrystalChoiceRoom";

	CrystalChoiceRoom() = default;
	~CrystalChoiceRoom() override = default;

	// Java: @Override public int minWidth() { return 7; } (:40-41)
	int minWidth() const override;
	// Java: public int minHeight() { return 7; } (:42)
	int minHeight() const override;

	// Java: @Override public void paint(Level level) (:44-137)
	void paint(Level& level) override;

	// -fno-rtti type test: true for CrystalChoiceRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
