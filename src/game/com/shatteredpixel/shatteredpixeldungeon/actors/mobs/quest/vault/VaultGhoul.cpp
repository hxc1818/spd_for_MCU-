// SPD-MCU -- port of ...mobs.quest.vault.VaultGhoul. See VaultGhoul.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultGhoul.h"

#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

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
	"VaultGhoul";

}  // namespace

// Java's instance initializer (:33-43). Base construction (Ghoul's own
// initializer, including its replaced Sleeping/Wandering states) already ran,
// exactly like Java's super().
VaultGhoul::VaultGhoul() {
	activateSteathGameplayBehaviour();
	partnerID = -2;  // does not spawn a partner

	// uses base ghoul ACC and EVA

	maxLvl = 30;
	EXP = 0;
	loot = "com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken";
	lootChance_ = 1.0f;
}

const char* VaultGhoul::javaClassName() const {
	return kName;
}

// Java: @Override protected boolean act() (:45-60)
bool VaultGhoul::act() {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultGhoul::act(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.mobs, VaultGhoul.java:50)");
	}
	levels::Level& level = *Dungeon::level;

	if (state == WANDERING || state == SLEEPING) {
		// finds nearby ghouls and is drawn to whatever they're targeting
		// to simulate normal ghoul behaviour of partners sharing aggro
		for (const spd::Ref<Mob>& m : level.mobs) {
			if (m == nullptr) {
				continue;
			}
			// Java: m instanceof VaultGhoul. VaultGhoul has no subclasses in
			// the Java tree, so the exact dotted class name is Java's answer
			// (-fno-rtti: the name stands in for the class).
			if (std::strcmp(m->javaClassName(), kName) == 0 &&
			    level.distance(pos, m->pos) < 4 &&
			    (m->state == m->INVESTIGATING || m->state == m->HUNTING)) {
				beckon(m->pos);
				break;
			}
		}
	}
	return Ghoul::act();
}

namespace {

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegisteredVaultGhoul = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultGhoul",
	VaultGhoul);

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
