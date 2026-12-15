// SPD-MCU -- port of ...mobs.quest.vault.VaultRat. See VaultRat.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultRat.h"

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
	"VaultRat";

}  // namespace

// Java's instance initializer (:34-43). Base construction (Rat's own
// initializer) already ran, exactly like Java's super().
VaultRat::VaultRat() {
	activateSteathGameplayBehaviour();

	defenseSkill_ = 18;

	maxLvl = 30;
	EXP = 0;
	loot = "com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken";
	lootChance_ = 1.0f;
}

const char* VaultRat::javaClassName() const {
	return kName;
}

// Java: return 24; (:47)
int32_t VaultRat::attackSkill(Char* target) {
	(void)target;
	return 24;
}

// Java: return Messages.get(Rat.class, "desc") + "\n\n" + super.description();
// (:50-53)
// The Rat prefix needs the mob Messages chain, which is unported; Mob's body
// is already the documented loud refusal, so the concatenation is unreachable
// and the refusal is delegated unchanged.
spd::String VaultRat::description() {
	return Mob::description();
}

namespace {

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegisteredVaultRat = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultRat",
	VaultRat);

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
