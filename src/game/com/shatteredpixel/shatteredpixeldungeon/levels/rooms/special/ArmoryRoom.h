// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.ArmoryRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/ArmoryRoom.java (97 lines)
//
// WHAT THIS IS: the locked armory. It walls itself, puts a statue in the
// corner opposite the entrance, drops two or three prizes (one per category:
// bomb, weapon, armor, missile), optionally drops a TrinketCatalyst found in
// the level's prize pool, then locks the entrance and adds an IronKey.
//
// PORTED
//   * the painting and the statue placement (:40-56), including Java's
//     entrance-side draw order;
//   * the prize loop (:58-66) with the per-category de-duplication array;
//   * prize() (:83-96): the four-way draw and the four item sources. Bomb IS
//     ported; the three Generator draws are ported calls whose selected
//     classes may still be unported (Generator refuses loudly then).
//   * the TrinketCatalyst lookup (:68-75) as a registry-resolved class name;
//     Level::findPrizeItem is a loud stub when the prize list is non-empty,
//     exactly as documented in Level.h.
//
// REPRESENTATION DECISIONS
//   * Java's `private static float[] prizeCats` (:82) is a fixed C++ array
//     re-filled with {1,1,1,1} at the start of paint() (Java rebinds a new
//     array; nothing else observes the identity).
//   * Java's `Point statue = null` is a Point plus a `hasStatue` flag.
//   * prize() returns spd::Ref<Item>. `new Bomb().random()` can return a
//     different item in Java; the port keeps the call and refuses if it ever
//     returns something other than the Bomb itself (Bomb::random already
//     refuses the DoubleBomb branch).
//
// UNPORTED DEPENDENCIES: TrinketCatalyst (registry stub); Level::drop (loud
// stub in this build); Generator selections that name unported item classes.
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

class ArmoryRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"ArmoryRoom";

	ArmoryRoom() = default;
	~ArmoryRoom() override = default;

	// Java: public void paint( Level level ) (:38-79)
	void paint(Level& level) override;

	// -fno-rtti type test: true for ArmoryRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private static float[] prizeCats; (:82) -- one zero per category
	// already dropped. Refilled by paint().
	static float prizeCats[4];

	// Java: private static Item prize( Level level ) (:83-96)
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
