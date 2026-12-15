// SPD-MCU -- port of ...mobs.quest.vault.VaultElemental. See VaultElemental.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultElemental.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DwarfToken.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace quest {
namespace vault {

using spd::game::com::watabou::utils::Random;

namespace {

// The JVM binary names of the nested classes: '$', not '.'.
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultElemental$Fire";
const char* const kFrostName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultElemental$Frost";
const char* const kShockName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultElemental$Shock";

// Java: loot = DwarfToken.class;
const char* const kDwarfToken =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken";

}  // namespace

// Java: public static Class<? extends Elemental> random() (:30-39)
//   float roll = Random.Float();
//   if (roll < 0.4f) return Fire.class;
//   else if (roll < 0.8f) return Frost.class;
//   else return Shock.class;
const spd::Class* VaultElemental::random() {
	const float roll = Random::Float();

	const char* name;
	if (roll < 0.4f) {
		name = kFireName;
	} else if (roll < 0.8f) {
		name = kFrostName;
	} else {
		name = kShockName;
	}

	const spd::Class* const cls = spd::findClass(name);
	if (cls == nullptr) {
		// Java's Class object always exists; a missing registry entry means
		// this port's registration was dropped, never a game state.
		spd::throwJavaException(
			"ClassNotFoundException",
			"VaultElemental::random(): %s is not registered", name);
	}
	return cls;
}

// ---------------------------------------------------------------------------
// VaultElemental$Fire (:41-54), $Frost (:56-69), $Shock (:71-84).
// ---------------------------------------------------------------------------

// Java's instance initializer (:43-52). The Elemental base initializer ran
// first (it draws rangedCooldown), exactly like Java's super().
VaultElemental::Fire::Fire() {
	activateSteathGameplayBehaviour();

	// uses base elemental ACC and EVA

	maxLvl = 30;
	EXP = 0;
	loot = kDwarfToken;
	lootChance_ = 1.0f;
}

const char* VaultElemental::Fire::javaClassName() const {
	return kFireName;
}

// Java's instance initializer (:58-67).
VaultElemental::Frost::Frost() {
	activateSteathGameplayBehaviour();

	// uses base elemental ACC and EVA

	maxLvl = 30;
	EXP = 0;
	loot = kDwarfToken;
	lootChance_ = 1.0f;
}

const char* VaultElemental::Frost::javaClassName() const {
	return kFrostName;
}

// Java's instance initializer (:73-82).
VaultElemental::Shock::Shock() {
	activateSteathGameplayBehaviour();

	// uses base elemental ACC and EVA

	maxLvl = 30;
	EXP = 0;
	loot = kDwarfToken;
	lootChance_ = 1.0f;
}

const char* VaultElemental::Shock::javaClassName() const {
	return kShockName;
}

namespace {

// Registered by hand, so the generated registry drops their stubs. The
// literals must be spelled here (not through the k*Name constants):
// tools/gen_class_registry.py recognises registrations by their string
// literal.
const bool kRegisteredFire = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultElemental$Fire",
	VaultElemental::Fire);
const bool kRegisteredFrost = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultElemental$Frost",
	VaultElemental::Frost);
const bool kRegisteredShock = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultElemental$Shock",
	VaultElemental::Shock);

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
