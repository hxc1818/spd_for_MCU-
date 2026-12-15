// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Wayward (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   curses/Wayward.java (98 lines):
//     * proc() (:50-62): the 1/4 proc roll; an active WaywardBuff is detached
//       and a fresh roll only prolongs it again. Weapon.accuracyFactor already
//       divides accuracy by 5 while this curse's buff is on the owner;
//     * the nested WaywardBuff (:65-96): a NEGATIVE, announced FlavourBuff
//       with a 10-turn DURATION, BuffIndicator.WEAKNESS and the
//       remaining-time fade;
//     * curse() is true (:44-46);
//     * the black glowing tint (:48) is the unported sprite layer.
//
// UNPORTED DEPENDENCIES:
//   * tintIcon(Image) -- the noosa Image layer is unported; Buff::tintIcon is
//     the no-op default (the same omission Buff.h documents).
//
// Wayward::WaywardBuff is forward-declared here and defined in the .cpp (Java's
// nested class, kept out of the header like Explosive::ExplosiveCurseBomb).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace curses {

class Wayward : public Weapon::Enchantment {
public:
	// Java (:50-62).
	int proc(Weapon& weapon, actors::Char& attacker,
	         actors::Char& defender, int damage) override;

	// Java (:44-46).
	bool curse() override;

	// Java (:65-96): public static class WaywardBuff extends FlavourBuff.
	class WaywardBuff;

	const char* javaClassName() const override;
	// Weapon::accuracyFactor asks `enchantment instanceof Wayward`.
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace curses
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
