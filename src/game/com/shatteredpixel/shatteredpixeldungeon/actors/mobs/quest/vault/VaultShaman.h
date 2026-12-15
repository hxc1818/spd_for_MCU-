// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.VaultShaman
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   quest/vault/VaultShaman.java (107 lines)
//
// A dwarven-vault Shaman: stealth gameplay enabled, the vault sprite, a
// guaranteed DwarfToken drop, a brute-strength melee roll, extra DR, and one of
// Weakness/Vulnerable/Hex chosen at construction (saved as "type") applied on
// its coin-flip debuff.
//
// PORTED IN FULL: the instance initializer (:38-48), attackSkill (:50-53),
// lootChance (:55-58), createLoot (:60-63), the type field (:65), debuff
// (:67-80), damageRoll (:82-86), drRoll (:88-92) and the type save key
// (:94-106).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Shaman.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace quest {
namespace vault {

class VaultShaman : public Shaman {
public:
	VaultShaman();

	const char* javaClassName() const override;

	// Java: @Override public int attackSkill( Char target ) (:50-53)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public float lootChance() (:55-58)
	float lootChance() override;

	// Java: @Override public Item createLoot() (:60-63)
	spd::Ref<items::Item> createLoot() override;

	// Java: @Override public int damageRoll() (:82-86)
	int32_t damageRoll() override;

	// Java: @Override public int drRoll() (:88-92)
	int32_t drRoll() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:96-100)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle)
	// (:102-106)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: int type = Random.Int(5); (:65). Package-private in Java; public
	// here because the unit test must set it to drive every debuff branch
	// (compare Ghoul::partnerID). Initialised in the constructor AFTER the
	// instance initializer block, exactly like Java's textual order.
	int32_t type = 0;

protected:
	// Java: @Override protected void debuff( Char enemy ) (:67-80)
	void debuff(Char* enemy) override;
};

}  // namespace vault
}  // namespace quest
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
