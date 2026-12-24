// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Dirk (SPN v4.0.3), implementation. Dirk.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dirk.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace melee {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dirk";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test (an instanceof stand-in).
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

}  // namespace

// Java (:33-39). image_ and hitSound are unported asset ids (see the header).
Dirk::Dirk() {
	image_ = sprites::ItemSpriteSheet::DIRK;
	hitSoundPitch = 1.0f;
	tier = 2;
}

// Java (:41-45): 4*(tier+1) base, lvl*(tier+1) scaling.
int Dirk::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:47-66).
int Dirk::damageRoll(actors::Char* owner) {
	if (isHero(owner)) {
		// Hero has no subclasses in the Java tree, so the exact-name test is
		// the instanceof above and the downcast is sound.
		actors::hero::Hero* const hero =
			static_cast<actors::hero::Hero*>(owner);
		actors::Char* const enemy = hero->attackTarget();
		actors::mobs::Mob* const mob =
			enemy != nullptr ? enemy->asMob() : nullptr;
		if (mob != nullptr && mob->surprisedBy(hero)) {
			// deals 67% toward max to max on surprise, instead of min to max.
			const int diff = max() - min();
			int damage = augment.damageFactor(
				actors::hero::Hero::heroDamageIntRange(
					min() + spd::Math::round(diff * 0.67f), max()));
			const int exStr = hero->STR() - STRReq();
			if (exStr > 0) {
				damage += actors::hero::Hero::heroDamageIntRange(0, exStr);
			}
			return damage;
		}
	}
	return MeleeWeapon::damageRoll(owner);
}

// Java (:68-71). The key resolves to meleeweapon.prompt through the chain.
spd::String Dirk::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:73-75).
bool Dirk::useTargeting() {
	return false;
}

// Java (:77-80).
void Dirk::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	Dagger::sneakAbility(hero, target, 4, 2 + buffedLvl(), *this);
}

// Java (:82-89).
spd::String Dirk::abilityInfo() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               2 + buffedLvl());
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc", 2);
}

// Java (:91-94).
spd::String Dirk::upgradeAbilityStat(int32_t level) {
	return spd::String(std::to_string(2 + level));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Dirk::javaClassName() const {
	return kName;
}

const messages::MessageClass* Dirk::staticMessageClass() {
	static const messages::MessageClass kDirkClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kDirkClass;
}

const messages::MessageClass* Dirk::messageClass() const {
	return staticMessageClass();
}

bool Dirk::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dirk", Dirk);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
