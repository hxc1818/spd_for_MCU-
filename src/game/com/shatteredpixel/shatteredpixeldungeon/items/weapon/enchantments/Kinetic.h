// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Kinetic (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Kinetic.java (146 lines):
//
//   * proc() (:39-54): read the attacker's ConservedDamage bonus, park it on
//     a KineticTracker (so the true final damage can be known later) and add
//     it to the damage;
//   * KineticTracker (:56-70): the VFX-priority one-shot buff carrying the
//     conserved damage;
//   * ConservedDamage (:72-145): the POSITIVE buff with the WEAPON icon that
//     decays by max(2.5%, 0.1) per turn, exposes damageBonus() = ceil(bonus),
//     can be delayed, and round-trips its "preserve_damage" key (an old save
//     without it seeds from cooldown()/10).
//
// NOT PORTED (visual-only):
//   * glowing() (:56-58) -- ItemSprite.Glowing is unported;
//   * ConservedDamage::tintIcon (:86-94) -- Image is unported and refuses
//     loudly.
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

class Kinetic : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Kinetic() = default;
	~Kinetic() override = default;

	// Java (:39-54).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:56-70): public static class KineticTracker extends Buff.
	class KineticTracker;
	// Java (:72-145): public static class ConservedDamage extends Buff.
	class ConservedDamage;

	// -fno-rtti seams (see Item.h / Weapon.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Out of line after Kinetic's closing brace (the C++ nested-class rule).
class Kinetic::KineticTracker : public actors::buffs::Buff {
public:
	KineticTracker();
	~KineticTracker() override = default;

	// Java: public int conservedDamage; (:61)
	int32_t conservedDamage = 0;

	// Java (:63-67).
	bool act() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class Kinetic::ConservedDamage : public actors::buffs::Buff {
public:
	// Java's instance initializer (:74-77): POSITIVE only.
	ConservedDamage();
	~ConservedDamage() override = default;

	// Java (:79-82).
	int32_t icon() override;

	// Java (:84-94) -- Image is unported.
	void tintIcon(watabou::noosa::Image& icon) override;

	// Java (:96-99).
	spd::String iconTextDisplay() override;

	// Java (:103-105).
	void setBonus(int bonus);

	// Java (:107-109): ceil(preservedDamage).
	int damageBonus();

	// Java (:111-118).
	bool act() override;

	// Java (:120-122).
	void delay(float value);

	// Java (:124-127).
	spd::String desc() override;

	// Java: private static final String PRESERVED_DAMAGE =
	// "preserve_damage"; (:129)
	static constexpr const char* PRESERVED_DAMAGE = "preserve_damage";

	// Java (:131-145).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private float preservedDamage; (:101)
	float preservedDamage = 0.0f;
};

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
