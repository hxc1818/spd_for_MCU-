// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.CleansingDart (SPN v4.0.3), implementation. CleansingDart.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/CleansingDart.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {
namespace darts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"CleansingDart";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kChampionEnemy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ChampionEnemy";
const char* const kChargedShot =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Crossbow$ChargedShot";

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test (an instanceof stand-in).
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

}  // namespace

// Java (:41-49).
int CleansingDart::damageRoll(actors::Char* owner) {
	if (isHero(owner)) {
		actors::hero::Hero* const hero =
			static_cast<actors::hero::Hero*>(owner);
		actors::Char* const target = hero->attackTarget();
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CleansingDart::damageRoll: Hero::attackTarget() is null "
				"(Java NPE'd at .alignment, CleansingDart.java:44)");
		}
		if (target->alignment == owner->alignment) {
			return 0;  // does not deal damage to allies
		}
	}
	return MissileWeapon::damageRoll(owner);
}

// Java (:51-89).
int CleansingDart::proc(actors::Char* attacker, actors::Char* defender,
                        int damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CleansingDart::proc: attacker/defender is null (Java NPE'd at "
			"CleansingDart.java:54)");
	}

	if (processingChargedShot && defender == attacker) {
		// do nothing to the hero when processing charged shot
	} else if (attacker->alignment == defender->alignment) {
		// Java: PotionOfCleansing.cleanse(defender,
		//     PotionOfCleansing.Cleanse.DURATION*2f);
		unportedMethod("CleansingDart::proc", "PotionOfCleansing");
	} else {
		for (const spd::Ref<actors::buffs::Buff>& b : defender->buffs()) {
			// Both instanceof tests are false while those classes have no
			// C++ port (an unported class can never be a runtime class).
			if (!b->isInstanceOf(kChampionEnemy) &&
			    b->type == actors::buffs::Buff::buffType::POSITIVE &&
			    !b->isInstanceOf(kChargedShot)) {
				b->detach();
			}
		}
		// for when cleansed effects were keeping defender alive (e.g.
		// raging brutes)
		if (!defender->isAlive()) {
			// Java: defender.die(attacker); the port's Char::die() takes no
			// source (the falling visual it fed is unported).
			defender->die();
			return TippedDart::proc(attacker, defender, damage);
		}
		// Java: if (defender instanceof Mob) { schedule a FlavourBuff that
		// resets HUNTING/FLEEING to WANDERING, beckons the Mob to a random
		// destination and shows the lost icon. }
		//
		// `instanceof Mob` cannot be decided: Char carries no isInstanceOf
		// seam in this port (the same gap ThrowingKnife.cpp documents).
		unportedMethod("CleansingDart::proc",
		               "Mob (the instanceof test has no -fno-rtti seam on "
		               "Char), FlavourBuff, beckon and the sprite");
	}

	return TippedDart::proc(attacker, defender, damage);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* CleansingDart::javaClassName() const {
	return kName;
}

const messages::MessageClass* CleansingDart::staticMessageClass() {
	static const messages::MessageClass kCleansingDartClass{
		kName, TippedDart::staticMessageClass()};
	return &kCleansingDartClass;
}

const messages::MessageClass* CleansingDart::messageClass() const {
	return staticMessageClass();
}

bool CleansingDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TippedDart::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"CleansingDart",
	CleansingDart);

}  // namespace

}  // namespace darts
}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
