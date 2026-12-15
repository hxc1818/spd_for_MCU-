// SPD-MCU -- port of ...mobs.quest.vault.VaultDM100. See VaultDM100.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultDM100.h"

#include "compat/Bundle.h"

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
	"VaultDM100";

}  // namespace

// Java's instance initializer (:31-41). Base construction (DM100's own
// initializer) already ran, exactly like Java's super().
VaultDM100::VaultDM100() {
	activateSteathGameplayBehaviour();
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.DM100Sprite$Vault";

	defenseSkill_ = 18;

	maxLvl = 30;
	EXP = 0;
	// Java's single Object loot is overwritten by this assignment; the
	// port's two typed slots must not both stay set (Mob::createLoot).
	lootCategory.reset();
	loot = "com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken";
	lootChance_ = 1.0f;
}

const char* VaultDM100::javaClassName() const {
	return kName;
}

// Java: return 25; (:45)
int32_t VaultDM100::attackSkill(Char* target) {
	(void)target;
	return 25;
}

// Java: return super.drRoll() + 4; (:51)
// The two calls are sequenced explicitly: DM100::drRoll draws from Random and
// C++ does not order the operands of `+`, while Java evaluates left to right.
int32_t VaultDM100::drRoll() {
	const int32_t base = DM100::drRoll();
	return base + 4;
}

namespace {

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegisteredVaultDM100 = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultDM100",
	VaultDM100);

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
