// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.ThrowingKnife (SPN v4.0.3), implementation. ThrowingKnife.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingKnife.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"ThrowingKnife";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test (an instanceof stand-in).
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

}  // namespace

// Java (:34-43). image_ and hitSound_ are unported asset ids (see
// ThrowingKnife.h); the rest of the block is real data.
ThrowingKnife::ThrowingKnife() {
	hitSoundPitch = 1.2f;
	bones = false;
	tier = 1;
	baseUses = 5.0f;
}

// Java (:45-49): 6 base (up from 5), scaling unchanged.
int ThrowingKnife::max(int32_t lvl) {
	return 6 * tier +                          // 6 base, up from 5
	       (tier == 1 ? 2 * lvl : tier * lvl);  // scaling unchanged
}

// Java (:51-73).
int ThrowingKnife::damageRoll(actors::Char* owner) {
	if (isHero(owner)) {
		// Java: enemy = hero.attackTarget(); if (enemy instanceof Mob &&
		// ((Mob) enemy).surprisedBy(hero)) { ... }.
		//
		// Hero::attackTarget() and Mob::surprisedBy() are ported, but
		// `instanceof Mob` cannot be decided: Char carries no isInstanceOf
		// seam in this port (the same gap Talent.cpp documents for
		// SUCKER_PUNCH). Even past that test, the body needs
		// Hero.heroDamageIntRange for its first term and the Momentum buff
		// for its last, and neither is ported.
		//
		// A Hero owner aborts either way, so this is not a silent behaviour
		// change: the non-surprise fallback is MissileWeapon::damageRoll,
		// whose KindOfWeapon::damageRoll also refuses a Hero
		// (heroDamageIntRange).
		unportedMethod("ThrowingKnife::damageRoll(surprise)",
		               "Mob (the instanceof test has no RTTI seam on Char), "
		               "Hero::heroDamageIntRange and Momentum");
	}
	return MissileWeapon::damageRoll(owner);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ThrowingKnife::javaClassName() const {
	return kName;
}

const messages::MessageClass* ThrowingKnife::staticMessageClass() {
	static const messages::MessageClass kThrowingKnifeClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kThrowingKnifeClass;
}

const messages::MessageClass* ThrowingKnife::messageClass() const {
	return staticMessageClass();
}

bool ThrowingKnife::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"ThrowingKnife",
	ThrowingKnife);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
