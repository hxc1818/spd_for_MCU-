// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.
// VaultSkeleton (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   quest/vault/VaultSkeleton.java (64 lines)
//
// A dwarven-vault Skeleton: stealth gameplay enabled, the vault sprite,
// tougher defense and one extra point of DR, with a guaranteed DwarfToken
// drop.
//
// PORTED IN FULL: the instance initializer (:32-42), attackSkill (:44-47),
// lootChance (:49-52), createLoot (:54-57) and drRoll (:59-63).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Skeleton.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace quest {
namespace vault {

class VaultSkeleton : public Skeleton {
public:
	VaultSkeleton();

	const char* javaClassName() const override;

	// Java: @Override public int attackSkill( Char target ) (:44-47)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public float lootChance() (:49-52)
	float lootChance() override;

	// Java: @Override public Item createLoot() (:54-57)
	spd::Ref<items::Item> createLoot() override;

	// Java: @Override public int drRoll() (:59-63)
	int32_t drRoll() override;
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
