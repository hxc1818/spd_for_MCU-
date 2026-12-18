// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.RunicBlade (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/RunicBlade.java (127 lines)
//
// PORTED: the tier-4 instance data, max(int), targetingPrompt(),
// abilityInfo()/upgradeAbilityStat() over the real Messages data, and the
// class identity.
//
// PORTED: the nested RunicSlashTracker FlavourBuff (its boost field has no
// save key in Java), so the registry no longer needs a stub for it. The class
// is declared in this header so Weapon$Enchantment::genericProcChanceMultiplier
// (Weapon.cpp) can read its boost.
//
// PORTED: duelistAbility() (:63-104), the only in-game writer of the
// tracker's boost: it validates the target, applies RunicSlashTracker with
// boost = 3 + 0.5*buffedLvl(), attacks with infinite accuracy and detaches the
// tracker afterwards. The hero-sprite attack animation is inlined headless
// (the Sai::comboStrikeAbility precedent).

#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace melee {

class RunicBlade : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:41-47): the instance initializer.
	RunicBlade();

	// Java (:52-56). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:58-61). The key resolves to meleeweapon.prompt through the chain.
	spd::String targetingPrompt() override;

	// Java (:106-113).
	spd::String abilityInfo() override;

	// Java (:115-118).
	spd::String upgradeAbilityStat(int32_t level) override;

	// Java (:121-125): public static class RunicSlashTracker extends
	// FlavourBuff. The definition lives here (not in the .cpp) because
	// Weapon$Enchantment::genericProcChanceMultiplier reads boost.
	class RunicSlashTracker : public actors::buffs::FlavourBuff {
	public:
		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;

		// Java: public float boost = 2f; (:123) -- no save key in Java.
		float boost = 2.0f;
	};

protected:
	// Java (:63-104). Real body; see the file comment above.
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

public:
	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
