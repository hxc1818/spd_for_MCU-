// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Dagger (SPN v4.0.3), implementation. Dagger.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"

#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

}  // namespace

// Java (:45-53). image_ and hitSound are unported asset ids (see Dagger.h).
Dagger::Dagger() {
	hitSoundPitch = 1.1f;
	tier = 1;
	bones = false;
}

// Java (:55-59): 4*(tier+1) base, lvl*(tier+1) scaling.
int Dagger::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:61-80).
int Dagger::damageRoll(actors::Char* owner) {
	if (isHero(owner)) {
		// Java: hero.attackTarget(), Mob.surprisedBy, Hero.heroDamageIntRange,
		// hero.STR(). All unported.
		unportedMethod("Dagger::damageRoll(surprise)",
		               "Hero, Mob, Belongings and heroDamageIntRange");
	}
	return MeleeWeapon::damageRoll(owner);
}

// Java (:82-85). The key resolves to meleeweapon.prompt through the chain.
spd::String Dagger::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:87-89).
bool Dagger::useTargeting() {
	return false;
}

// Java (:91-94).
void Dagger::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	sneakAbility(hero, target, 5, 2 + buffedLvl(), *this);
}

// Java (:96-103).
spd::String Dagger::abilityInfo() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               2 + buffedLvl());
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc", 2);
}

// Java (:105-108).
spd::String Dagger::upgradeAbilityStat(int32_t level) {
	return spd::String(std::to_string(2 + level));
}

// Java (:110-143).
void Dagger::sneakAbility(actors::hero::Hero* hero, int32_t target,
                          int32_t maxDist, int32_t invisTurns,
                          MeleeWeapon& wep) {
	(void)hero;
	(void)target;
	(void)maxDist;
	(void)invisTurns;
	(void)wep;
	unportedMethod("Dagger::sneakAbility",
	               "Hero, PathFinder, Dungeon, GameScene, CellEmitter, Speck "
	               "and Sample");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Dagger::javaClassName() const {
	return kName;
}

const messages::MessageClass* Dagger::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		&kItemClass};
	static const messages::MessageClass kKindOfWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon",
		&kEquipableClass};
	static const messages::MessageClass kWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon",
		&kKindOfWeaponClass};
	static const messages::MessageClass kMeleeWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		"MeleeWeapon",
		&kWeaponClass};
	static const messages::MessageClass kDaggerClass{kName, &kMeleeWeaponClass};
	return &kDaggerClass;
}

const messages::MessageClass* Dagger::messageClass() const {
	return staticMessageClass();
}

bool Dagger::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger",
	Dagger);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
