// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.CryptRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/CryptRoom.java (98 lines)
//
// WHAT THIS IS: the locked crypt. It walls itself, places two statues on the
// edge opposite the entrance, locks the entrance, adds an IronKey, and drops
// one armor prize in a TOMB at the (adjusted) centre.
//
// PORTED
//   * paint() (:39-72): both fills, the centre draw, the locked entrance and
//     key, the four entrance-side statue branches with Java's exact centre
//     adjustment, and the tomb drop.
//   * prize() (:74-97): the one-floor-higher armor draw, the challenge check,
//     the always-drawn curse glyph, the free upgrade when the armor is not
//     already cursed, and the forced curse/curseKnown flags.
//
// REPRESENTATION DECISIONS
//   * `(Armor) Generator.randomArmor(...)` is a checked downcast: the port
//     tests isInstanceOf(Armor) and refuses with a ClassCastException
//     otherwise (no RTTI), then static_pointer_cast shares the same object.
//   * `Challenges.isItemBlocked(prize)` takes the `item instanceof Dewdrop`
//     answer in the port (Challenges.h); an Armor is never a Dewdrop, so the
//     argument is false -- exact for this call site.
//   * `new Gold().random()` returns Item& in the port. Gold::random() always
//     returns *this, so the owning Ref is returned after the draw.
//
// UNPORTED DEPENDENCIES: Armor.Glyph's content family (randomCurse() is a loud
// stub in this build); Level::drop (loud stub); Generator armor selections that
// name unported armor classes.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}  // namespace items

namespace levels {
namespace rooms {
namespace special {

class CryptRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"CryptRoom";

	CryptRoom() = default;
	~CryptRoom() override = default;

	// Java: public void paint( Level level ) (:39-72)
	void paint(Level& level) override;

	// -fno-rtti type test: true for CryptRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private static Item prize( Level level ) (:74-97)
	static spd::Ref<items::Item> prize(Level& level);
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
