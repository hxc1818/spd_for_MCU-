// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.VaultGolem
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   quest/vault/VaultGolem.java (52 lines)
//
// A dwarven-vault Golem: stealth gameplay enabled, base golem ACC/EVA, and a
// guaranteed DwarfToken drop. It currently does not teleport itself because
// the wandering AI state is swapped for the stealth variant.
//
// PORTED IN FULL: the instance initializer (:31-40), lootChance (:42-45) and
// createLoot (:47-50).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Golem.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace quest {
namespace vault {

class VaultGolem : public Golem {
public:
	VaultGolem();

	const char* javaClassName() const override;

	// Java: @Override public float lootChance() (:42-45)
	float lootChance() override;

	// Java: @Override public Item createLoot() (:47-50)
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
