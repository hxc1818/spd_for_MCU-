// SPD-MCU -- port of ...items.weapon.enchantments.Grim, implementation.
// Grim.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Grim.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Grim";
const char* const kTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Grim$GrimTracker";

}  // namespace

// Java (:39-62).
int Grim::proc(Weapon& weapon, actors::Char& attacker,
               actors::Char& defender, int damage) {
	// Java: if (defender.isImmune(Grim.class)) return damage; (:41-43)
	if (defender.isImmune(actors::Char::DamageSource(javaClassName()))) {
		return damage;
	}

	const int level = spd::Math::max(0, weapon.buffedLvl());

	// scales from 0 - 50% based on how low hp the enemy is, plus 0-5% per
	// level (:48-50)
	float maxChance = 0.5f + 0.05f * level;
	maxChance *= procChanceMultiplier(attacker);

	// we defer logic using a buff here so we can know the true final damage
	// (see Char.damage) (:52-55)
	actors::buffs::Buff::affect<GrimTracker>(refOf(attacker), kTracker)
		->maxChance = maxChance;

	// Java: if (attacker.buff(GrimTracker.class) != null
	//             && attacker instanceof Hero
	//             && weapon.hasEnchant(Grim.class, attacker))
	//           attacker.buff(GrimTracker.class).qualifiesForBadge = true;
	// (:57-61). Char::asHero() is the port's `instanceof Hero` seam; the hero
	// branch of hasEnchant is itself a loud stub in Weapon.cpp (Hero,
	// Belongings, HolyWeapon, HeroSubClass).
	const spd::Ref<actors::buffs::Buff> tracker = attacker.buff(kTracker);
	if (tracker != nullptr && attacker.asHero() != nullptr &&
	    weapon.hasEnchant(javaClassName(), &attacker)) {
		static_cast<GrimTracker*>(tracker.get())->qualifiesForBadge = true;
	}

	return damage;
}

// Java (:46).
float Grim::procChanceMultiplier(actors::Char& attacker) {
	return enchantProcChanceMultiplier(attacker);
}

const char* Grim::javaClassName() const {
	return kName;
}

bool Grim::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Grim::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// GrimTracker (:67-85).
// ---------------------------------------------------------------------------

Grim::GrimTracker::GrimTracker() {
	// Java's instance initializer: { actPriority = Actor.VFX_PRIO; } (:69-71)
	actPriority_ = actors::Actor::VFX_PRIO;
}

// Java (:75-79).
bool Grim::GrimTracker::act() {
	detach();
	return true;
}

const char* Grim::GrimTracker::javaClassName() const {
	return kTracker;
}

bool Grim::GrimTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kTracker) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Grim::GrimTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kTracker, actors::buffs::Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Grim",
	Grim);
const bool kRegisteredTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Grim$GrimTracker",
	Grim::GrimTracker);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
