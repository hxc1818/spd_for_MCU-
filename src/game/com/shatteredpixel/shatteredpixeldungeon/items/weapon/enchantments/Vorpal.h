// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Vorpal (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Vorpal.java (76 lines):
//
//   * proc() (:39-57): the Bleeding immunity check, the flat 25% proc chance
//     times procChanceMultiplier, and the VorpalTracker it attaches to the
//     attacker with powerMulti (Char.damage turns it into extra bleed once the
//     final damage is known);
//   * VorpalTracker (:54-73): the VFX-priority one-shot buff carrying
//     powerMulti; act() detaches and returns true.
//
// NOT PORTED:
//   * glowing() (:75-78) -- ItemSprite.Glowing is unported;
//   * Char.damage()'s consumption of VorpalTracker stays a loud stub in
//     Char.cpp (it needs the bleed source bookkeeping), so the tracker is
//     attached but never acted on by a damage call.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

class Vorpal : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Vorpal() = default;
	~Vorpal() override = default;

	// Java (:39-57).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:46), through the headless generic multiplier.
	float procChanceMultiplier(actors::Char& attacker) override;

	// Java (:54-73): public static class VorpalTracker extends Buff.
	class VorpalTracker;

	// -fno-rtti seams (see Item.h / Weapon.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Out of line after Vorpal's closing brace (the C++ nested-class rule).
class Vorpal::VorpalTracker : public actors::buffs::Buff {
public:
	VorpalTracker();
	~VorpalTracker() override = default;

	// Java: public float powerMulti; (:61)
	float powerMulti = 0.0f;

	// Java (:67-71): detach + true -- the tracker lives one turn.
	bool act() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
