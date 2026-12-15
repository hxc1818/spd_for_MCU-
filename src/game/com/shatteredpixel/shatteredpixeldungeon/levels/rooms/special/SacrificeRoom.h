// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SacrificeRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/SacrificeRoom.java (109 lines)
//
// WHAT THIS IS: the sacrifice room. A chasm ring around an embers-and-pedestal
// centre, a walkway from the door, four statue corners for cover, and a
// SacrificialFire blob seeded on the pedestal with a weapon prize.
//
// PORTED: the size overrides, the full paint layout (walkway carving, the two
// Random.Int(2) draws, the statue bounds checks, the embers/pedestal fill), the
// blob seed call, and prize() in full (weapon generation, challenge block ->
// Gold fallback, curse generation, upgrade/enchant flow, cursed flags).
//
// REPRESENTATION DECISIONS: prize() is a public static in Java, so it stays a
// static member here. Java's checked `(Weapon)` cast uses the -fno-rtti type
// test before static_cast (ClassCastException instead of UB).
//
// UNPORTED DEPENDENCIES (TODO at each site in the .cpp): SacrificialFire is not
// ported at this commit, so its setPrize() tail is a TODO while the prize draw
// itself is kept (Java evaluates it). Weapon.Enchantment.randomCurse() is a
// loud stub in this build (Weapon.h), and Level::drop() is a loud stub
// (Item/Heap) wherever a prize is dropped.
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

class SacrificeRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"SacrificeRoom";

	SacrificeRoom() = default;
	~SacrificeRoom() override = default;

	// Java: @Override public int minWidth() (:40-41) / minHeight() (:42)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public void paint(Level level) (:44-82)
	void paint(Level& level) override;

	// Java: public static Item prize( Level level ) (:84-107). Public in Java.
	static spd::Ref<items::Item> prize(Level& level);

	// Registry identity.
	const char* javaClassName() const override;
	// -fno-rtti type test: true for SacrificeRoom, SpecialRoom and Room.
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
