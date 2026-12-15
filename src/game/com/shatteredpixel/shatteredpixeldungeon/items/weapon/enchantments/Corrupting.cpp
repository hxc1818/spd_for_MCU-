// SPD-MCU -- port of ...items.weapon.enchantments.Corrupting, implementation.
// Corrupting.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Corrupting.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Adrenaline.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corruption.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Multiplicity.h"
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
	"Corrupting";
const char* const kTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Corrupting$CorruptingTracker";
const char* const kCorruption =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";
const char* const kAdrenaline =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Adrenaline";

// Static-archive linkage anchors (GrippingTrap.cpp's kLinkCripple pattern):
// Corruption and Adrenaline are reached by dotted name and through the
// Buff::affect template, neither of which references their constructor
// symbols.
spd::Ref<actors::buffs::Corruption> (*volatile const kLinkCorruption)() =
	[]() { return spd::makeRef<actors::buffs::Corruption>(); };
spd::Ref<actors::buffs::Adrenaline> (*volatile const kLinkAdrenaline)() =
	[]() { return spd::makeRef<actors::buffs::Adrenaline>(); };

}  // namespace

// Java (:42-62).
int Corrupting::proc(Weapon& weapon, actors::Char& attacker,
                     actors::Char& defender, int damage) {
	const int level = spd::Math::max(0, weapon.buffedLvl());

	// lvl 0 - 25%, lvl 1 ~ 28.5%, lvl 2 ~ 32% (:46-49).
	const float procChance =
		(level + 5.0f) / (level + 20.0f) * procChanceMultiplier(attacker);
	if (Random::Float() < procChance &&
	    attacker.alignment == actors::Char::Alignment::ALLY &&
	    !defender.isImmune(actors::Char::DamageSource(kCorruption)) &&
	    defender.buff(kCorruption) == nullptr &&
	    // Java: defender instanceof Mob. Hero and Mob are the only direct
	    // Char subclasses in the game tree, so "not a Hero" is the -fno-rtti
	    // form (the Multiplicity::proc convention).
	    defender.asHero() == nullptr && defender.isAlive()) {
		// We use a tracker so that anything that kills the enemy as part of
		// this attack triggers (:54-60).
		actors::buffs::Buff::affect<CorruptingTracker>(refOf(defender),
		                                               kTracker)
			->powerMulti = spd::Math::max(1.0f, procChance);

		// Linker anchors, not calls: see kLinkCorruption/kLinkAdrenaline.
		(void)kLinkCorruption;
		(void)kLinkAdrenaline;
	}

	return damage;
}

// Java (:46).
float Corrupting::procChanceMultiplier(actors::Char& attacker) {
	return enchantProcChanceMultiplier(attacker);
}

const char* Corrupting::javaClassName() const {
	return kName;
}

bool Corrupting::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Corrupting::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// CorruptingTracker (:64-106).
// ---------------------------------------------------------------------------

Corrupting::CorruptingTracker::CorruptingTracker() {
	// Java's instance initializer: { actPriority = Actor.VFX_PRIO; }
	// (:66-68)
	actPriority_ = actors::Actor::VFX_PRIO;
}

// Java (:73-77).
bool Corrupting::CorruptingTracker::act() {
	detach();
	return true;
}

// Java (:79-104).
void Corrupting::CorruptingTracker::detach() {
	if (target != nullptr && !target->isAlive()) {
		if (target->asHero() != nullptr) {
			// Java's unchecked (Mob) cast throws ClassCastException here.
			spd::throwJavaException(
				"ClassCastException",
				"Corrupting$CorruptingTracker::detach: %s is not a Mob",
				target->javaClassName());
		}
		actors::mobs::Mob& mob =
			*static_cast<actors::mobs::Mob*>(target);

		const spd::Ref<actors::mobs::Mob> corrupted =
			armor::curses::Multiplicity::duplicate(mob);
		if (corrupted != nullptr) {
			// Java: target.sprite.killAndErase(); -- CharSprite is unported.
			if (target->sprite != nullptr) {
				spd::throwJavaException(
					"UnsupportedOperationException",
					"Corrupting$CorruptingTracker::detach: CharSprite is "
					"not ported (Corrupting.java:84)");
			}

			corrupted->timeToNow();
			corrupted->pos = target->pos;
			// Java: GameScene.add(corrupted); -- the real half is the
			// scheduler insert; the mob sprite is rendering.
			actors::Actor::add(corrupted);

			actors::buffs::Corruption::corruptionHeal(*corrupted);
			actors::buffs::Buff::affect<actors::buffs::Corruption>(
				corrupted, kCorruption);

			if (powerMulti > 1.1f) {
				// 1 turn of adrenaline for each 20% above 100% proc rate.
				actors::buffs::Buff::affect<actors::buffs::Adrenaline>(
					corrupted, kAdrenaline,
					static_cast<float>(
						spd::Math::round(5 * (powerMulti - 1.0f))));
			}
		}
	}
	actors::buffs::Buff::detach();
}

const char* Corrupting::CorruptingTracker::javaClassName() const {
	return kTracker;
}

bool Corrupting::CorruptingTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTracker) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Corrupting::CorruptingTracker::messageClass()
	const {
	static const messages::MessageClass kChain{
		kTracker, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Corrupting",
	Corrupting);
const bool kRegisteredTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Corrupting$CorruptingTracker",
	Corrupting::CorruptingTracker);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
