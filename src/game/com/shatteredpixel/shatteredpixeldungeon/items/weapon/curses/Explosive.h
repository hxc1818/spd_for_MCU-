// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Explosive (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   curses/Explosive.java (146 lines):
//     * the `durability` tracker (:54, starts at 100), its save format under
//       Java's "durability" key (:125-137), merge(Explosive) (:97-101) and
//       clear() (:103-105);
//     * proc() (:56-95): a thrown missile weapon inherits its parent stack's
//       tracker, each proc spends round(Random.IntRange(0, 10) *
//       procChanceMultiplier(attacker)), the two warning thresholds at 50/10
//       emit their Messages, and at <= 0 an ExplosiveCurseBomb explodes on the
//       free cell adjacent to the defender that is closest to the attacker
//       (the attacker's own cell when adjacent). Afterwards the tracker resets
//       by +100 and a missile weapon loses 9 uses of durability. A thrown
//       missile weapon writes its tracker back to the parent stack and resets
//       itself to 100;
//     * desc() (:107-123) appends the cool/warm/hot text for the tracker;
//     * the nested ExplosiveCurseBomb (:144), a Bomb.ConjuredBomb;
//     * curse() is true (:139-141); the glowing tint (:143-145) belongs to the
//       unported sprite layer.
//
// SEAMS (each skipped at its Java line):
//   * attacker.sprite.showStatus / emitter().burst -- sprite and particle
//     layers. The Messages lookups are kept (pure text); the GLog lines are
//     still skipped at their call sites (GLog itself is ported).
//   * Item.updateQuickslot() is ported (Wave 51): it flags the GameScene
//     item-display refresh.
//
// The tracker itself is private like Java's; it is read and written through
// the bundle (see the test).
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

class Explosive : public Weapon::Enchantment {
public:
	// Java (:56-95).
	int proc(Weapon& weapon, actors::Char& attacker,
	         actors::Char& defender, int damage) override;

	// Java (:97-101). Java passes the other enchantment by reference; the
	// body only reads it, so the port takes it by const reference.
	void merge(const Explosive& other);

	// Java (:103-105).
	void clear();

	// Java (:139-141).
	bool curse() override;

	// Java (:107-123).
	spd::String desc() override;

	// Java (:125-137).
	void restoreFromBundle(spd::Bundle& bundle) override;
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java (:144): public static class ExplosiveCurseBomb extends
	// Bomb.ConjuredBomb {}. Forward-declared here; defined in the .cpp so this
	// header does not need Bomb.h.
	class ExplosiveCurseBomb;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private int durability = 100; (:54). The save key is the only
	// public window onto it.
	int durability = 100;
};

}  // namespace curses
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
