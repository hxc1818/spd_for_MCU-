// SPD-MCU -- port of ...mobs.quest.vault.VaultDM200. See VaultDM200.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultDM200.h"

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
	"VaultDM200";

}  // namespace

// Java's instance initializer (:32-42). Base construction (DM200's own
// initializer, including its loot-category draw) already ran, exactly like
// Java's super().
VaultDM200::VaultDM200() {
	activateSteathGameplayBehaviour();
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.DM200Sprite$Vault";

	defenseSkill_ = 15;

	maxLvl = 30;
	EXP = 0;
	// Java's single Object loot is overwritten by this assignment; the
	// port's two typed slots must not both stay set (Mob::createLoot).
	lootCategory.reset();
	loot = "com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken";
	lootChance_ = 1.0f;
}

const char* VaultDM200::javaClassName() const {
	return kName;
}

// Java: return 28; (:46)
int32_t VaultDM200::attackSkill(Char* target) {
	(void)target;
	return 28;
}

// Java: return 1; (:51)
float VaultDM200::lootChance() {
	return 1.0f;
}

// Java: return new DwarfToken(); (:56)
spd::Ref<items::Item> VaultDM200::createLoot() {
	return spd::makeRef<items::quest::DwarfToken>();
}

namespace {

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegisteredVaultDM200 = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultDM200",
	VaultDM200);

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
