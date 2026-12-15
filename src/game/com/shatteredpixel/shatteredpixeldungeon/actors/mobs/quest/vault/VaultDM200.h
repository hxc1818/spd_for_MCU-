// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.VaultDM200
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   quest/vault/VaultDM200.java (58 lines)
//
// A dwarven-vault DM200: the same venting machine, with the stealth gameplay
// states enabled, the vault sprite, tougher defense and a guaranteed
// DwarfToken drop.
//
// PORTED IN FULL: the instance initializer (:32-42), attackSkill (:44-47),
// lootChance (:49-52) and createLoot (:54-57).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM200.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace quest {
namespace vault {

class VaultDM200 : public DM200 {
public:
	VaultDM200();

	const char* javaClassName() const override;

	// Java: @Override public int attackSkill( Char target ) (:44-47)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public float lootChance() (:49-52)
	float lootChance() override;

	// Java: @Override public Item createLoot() (:54-57)
	spd::Ref<items::Item> createLoot() override;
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
