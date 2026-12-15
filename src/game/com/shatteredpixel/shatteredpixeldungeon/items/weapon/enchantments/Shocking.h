// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Shocking (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Shocking.java (96 lines):
//
//   * proc() (:43-73): the flat 33% proc chance times procChanceMultiplier,
//     the arcing chain from the defender (distance 2), the removal of the
//     defender from the hit list, and half the incoming damage
//     (round(damage * 0.5f * powerMulti)) to every reached char of a different
//     alignment;
//   * arc() (:81-95): the recursive chain -- a PathFinder distance map at
//     `dist` over non-solid cells, every char in range that is not the
//     attacker and not already affected, then recurse with distance 2 on
//     water (for non-flying chars) or 1 otherwise.
//
// REPRESENTATION: Java's ArrayList<Char> field stays spd::ArrayList<Char*>
// (the entries are non-owning, exactly like Java's references). `arcs`
// (ArrayList<Lightning.Arc>) is dropped: it only feeds the unported Lightning
// effect. The public static arc() loses its `arcs` parameter for the same
// reason.
//
// NOT PORTED: the SparkParticle burst / sprite flash (:83-84), the Lightning
// effect and Sample sound (:68-69), and glowing() (:75-79).
//
// procChanceMultiplier() is overridden with the headless subset of Java's
// generic multiplier; see EnchantmentProc.h.
#pragma once

#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

class Shocking : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Shocking() = default;
	~Shocking() override = default;

	// Java (:43-73).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:45), through the headless generic multiplier.
	float procChanceMultiplier(actors::Char& attacker) override;

	// Java (:81-95). `arcs` is dropped -- see the header note.
	static void arc(actors::Char& attacker, actors::Char& defender, int dist,
	                spd::ArrayList<actors::Char*>& affected);

	// -fno-rtti seams (see Item.h / Weapon.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private ArrayList<Char> affected = new ArrayList<>(); (:77)
	spd::ArrayList<actors::Char*> affected_;
};

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
