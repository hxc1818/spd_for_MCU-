// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Grim (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Grim.java (86 lines):
//
//   * proc() (:39-62): the defender immunity check, the max execution chance
//     (0.5 + 0.05*level) * procChanceMultiplier, the GrimTracker it attaches
//     to the attacker (Char.damage consumes maxChance once the final damage is
//     known), and the hero badge flag when a hero wields the Grim weapon;
//   * GrimTracker (:67-85): the VFX-priority one-shot buff carrying maxChance
//     and qualifiesForBadge; act() detaches and returns true.
//
// NOT PORTED:
//   * glowing() (:64-67) -- ItemSprite.Glowing is unported;
//   * Char.damage()'s consumption of GrimTracker stays a loud stub in
//     Char.cpp (it needs ShadowParticle and the badge validation), so the
//     tracker is attached but never acted on by a damage call.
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

class Grim : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Grim() = default;
	~Grim() override = default;

	// Java (:39-62).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:46), through the headless generic multiplier.
	float procChanceMultiplier(actors::Char& attacker) override;

	// Java (:67-85): public static class GrimTracker extends Buff.
	class GrimTracker;

	// -fno-rtti seams (see Item.h / Weapon.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Out of line after Grim's closing brace (the C++ nested-class rule): the
// tracker is a Buff, not an Enchantment, so it cannot be declared inside
// Grim's inheritance-based body anyway.
class Grim::GrimTracker : public actors::buffs::Buff {
public:
	GrimTracker();
	~GrimTracker() override = default;

	// Java: public float maxChance; (:70)
	float maxChance = 0.0f;
	// Java: public boolean qualifiesForBadge; (:71)
	bool qualifiesForBadge = false;

	// Java (:75-79): detach + true -- the tracker lives one turn.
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
