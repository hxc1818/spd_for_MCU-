// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.Kunai (SPN v4.0.3), implementation. Kunai.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Kunai.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Kunai";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test (an instanceof stand-in).
bool isHero(const actors::Char* ch) {
	return ch != nullptr && std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

}  // namespace

// Java (:34-41). image_/hitSound_ are unported asset ids (see Kunai.h); the
// rest of the block is real data.
Kunai::Kunai() {
	hitSoundPitch = 1.1f;
	tier = 3;
	baseUses = 8.0f;
}

// Java (:43-47): 12 base, down from 15; scaling unchanged.
int Kunai::max(int32_t lvl) {
	return 4 * tier + tier * lvl;
}

// Java (:49-71).
int Kunai::damageRoll(actors::Char* owner) {
	if (isHero(owner)) {
		// Java: enemy = hero.attackTarget();
		// if (enemy instanceof Mob && ((Mob) enemy).surprisedBy(hero)) {
		//   ... Hero.heroDamageIntRange, Momentum.freerunning and
		//   Talent.PROJECTILE_MOMENTUM ...
		// }
		//
		// Hero::attackTarget() and Mob::surprisedBy() are ported, but
		// `instanceof Mob` cannot be decided (Char carries no isInstanceOf
		// seam -- Talent.cpp documents the same gap), and the body also needs
		// Hero::heroDamageIntRange and the unported Momentum buff.
		unportedMethod("Kunai::damageRoll(surprise)",
		               "Mob (the instanceof test has no RTTI seam on Char), "
		               "Hero::heroDamageIntRange, Momentum and "
		               "Talent::PROJECTILE_MOMENTUM");
	}
	return MissileWeapon::damageRoll(owner);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Kunai::javaClassName() const {
	return kName;
}

const messages::MessageClass* Kunai::staticMessageClass() {
	static const messages::MessageClass kKunaiClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kKunaiClass;
}

const messages::MessageClass* Kunai::messageClass() const {
	return staticMessageClass();
}

bool Kunai::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Kunai",
	Kunai);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
