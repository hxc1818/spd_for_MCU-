// SPD-MCU -- port of ...mobs.quest.vault.VaultGolem. See VaultGolem.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultGolem.h"

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DwarfToken.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace quest {
namespace vault {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultGolem";

}  // namespace

// Java's instance initializer (:31-40). Base construction (Golem's own
// initializer, including its loot-category draw and replaced AI states)
// already ran, exactly like Java's super().
VaultGolem::VaultGolem() {
	activateSteathGameplayBehaviour();

	// uses base golem ACC and EVA

	maxLvl = 30;
	EXP = 0;
	// Java's single Object loot is overwritten by this assignment; the
	// port's two typed slots must not both stay set (Mob::createLoot).
	lootCategory.reset();
	loot = "com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken";
	lootChance_ = 1.0f;
}

const char* VaultGolem::javaClassName() const {
	return kName;
}

// Java: return 1; (:44)
float VaultGolem::lootChance() {
	return 1.0f;
}

// Java: return new DwarfToken(); (:49)
spd::Ref<items::Item> VaultGolem::createLoot() {
	return spd::makeRef<items::quest::DwarfToken>();
}

namespace {

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegisteredVaultGolem = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultGolem",
	VaultGolem);

}  // namespace

}  // namespace vault
}  // namespace quest
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
