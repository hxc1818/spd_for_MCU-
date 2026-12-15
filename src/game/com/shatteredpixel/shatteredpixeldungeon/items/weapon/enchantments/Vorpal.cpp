// SPD-MCU -- port of ...items.weapon.enchantments.Vorpal, implementation.
// Vorpal.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vorpal.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Vorpal";
const char* const kTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Vorpal$VorpalTracker";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";

// Static-archive linkage anchor (GrippingTrap.cpp's kLinkCripple pattern):
// Bleeding is referenced by dotted name only here, so its registry entry
// would be dropped with its object file.
spd::Ref<actors::buffs::Bleeding> (*volatile const kLinkBleeding)() = []() {
	return spd::makeRef<actors::buffs::Bleeding>();
};

}  // namespace

// Java (:39-57).
int Vorpal::proc(Weapon& weapon, actors::Char& attacker,
                 actors::Char& defender, int damage) {
	(void)weapon;  // no level scaling: flat chance, damage-scaled effect

	// Java: if (defender.isImmune(Bleeding.class)) return damage; (:41-43)
	if (defender.isImmune(actors::Char::DamageSource(kBleeding))) {
		return damage;
	}

	// flat 25% proc chance, effect scales with damage dealt (:46-48)
	const float procChance = (1 / 4.0f) * procChanceMultiplier(attacker);
	if (Random::Float() < procChance) {
		const float powerMulti = spd::Math::max(1.0f, procChance);

		// we use a buff to track so we can know the final dmg (:52-55)
		actors::buffs::Buff::affect<VorpalTracker>(refOf(attacker), kTracker)
			->powerMulti = powerMulti;

		// Linker anchor, not a call: see kLinkBleeding.
		(void)kLinkBleeding;
	}

	return damage;
}

// Java (:46).
float Vorpal::procChanceMultiplier(actors::Char& attacker) {
	return enchantProcChanceMultiplier(attacker);
}

const char* Vorpal::javaClassName() const {
	return kName;
}

bool Vorpal::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Vorpal::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// VorpalTracker (:54-73).
// ---------------------------------------------------------------------------

Vorpal::VorpalTracker::VorpalTracker() {
	// Java's instance initializer: { actPriority = Actor.VFX_PRIO; }
	// (:56-58)
	actPriority_ = actors::Actor::VFX_PRIO;
}

// Java (:67-71).
bool Vorpal::VorpalTracker::act() {
	detach();
	return true;
}

const char* Vorpal::VorpalTracker::javaClassName() const {
	return kTracker;
}

bool Vorpal::VorpalTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kTracker) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Vorpal::VorpalTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kTracker, actors::buffs::Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Vorpal",
	Vorpal);
const bool kRegisteredTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Vorpal$VorpalTracker",
	Vorpal::VorpalTracker);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
