// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Annoying (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   curses/Annoying.java (79 lines):
//     * proc() (:49-70): the 1/20 proc roll, beckoning every mob on the level,
//       the invisibility dispel, and the random flavour line (1/33 rare);
//     * curse() is true (:73-75);
//     * the black glowing tint (:78-80) belongs to the unported sprite layer
//       (ItemSprite.Glowing), skipped like Weapon's own glowing().
//
// UNPORTED DEPENDENCIES (each skipped at its Java line):
//   * attacker.sprite.centerEmitter() and Sample.INSTANCE.play -- sprite and
//     audio layers.
//   * GLog.n(...) -- the message log. The Messages lookup for the line is
//     still executed (and its Random draws are kept), then discarded.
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

class Annoying : public Weapon::Enchantment {
public:
	// Java (:49-70).
	int proc(Weapon& weapon, actors::Char& attacker,
	         actors::Char& defender, int damage) override;

	// Java (:73-75).
	bool curse() override;

	const char* javaClassName() const override;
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
