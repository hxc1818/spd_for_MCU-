// SPD-MCU -- port of ...mobs.quest.vault.VaultSkeleton. See VaultSkeleton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultSkeleton.h"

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
	"VaultSkeleton";

}  // namespace

// Java's instance initializer (:32-42). Base construction (Skeleton's own
// initializer) already ran, exactly like Java's super().
VaultSkeleton::VaultSkeleton() {
	activateSteathGameplayBehaviour();
	spriteClass = "com.shatteredpixel.shatteredpixeldungeon.sprites."
	              "SkeletonSprite$Vault";

	defenseSkill_ = 20;

	maxLvl = 30;
	EXP = 0;
	// Java's single Object loot is overwritten by this assignment; the
	// port's two typed slots must not both stay set (Mob::createLoot).
	lootCategory.reset();
	loot = "com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken";
	lootChance_ = 1.0f;
}

const char* VaultSkeleton::javaClassName() const {
	return kName;
}

// Java: return 24; (:46)
int32_t VaultSkeleton::attackSkill(Char* target) {
	(void)target;
	return 24;
}

// Java: return 1; (:51)
float VaultSkeleton::lootChance() {
	return 1.0f;
}

// Java: return new DwarfToken(); (:56)
spd::Ref<items::Item> VaultSkeleton::createLoot() {
	return spd::makeRef<items::quest::DwarfToken>();
}

// Java: return super.drRoll() + 4; (:62)
// The two calls are sequenced explicitly: Skeleton::drRoll draws from Random
// and C++ does not order the operands of `+`, while Java evaluates left to
// right.
int32_t VaultSkeleton::drRoll() {
	const int32_t base = Skeleton::drRoll();
	return base + 4;
}

namespace {

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegisteredVaultSkeleton = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultSkeleton",
	VaultSkeleton);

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
