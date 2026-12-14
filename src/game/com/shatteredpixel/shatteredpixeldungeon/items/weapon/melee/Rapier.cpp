// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Rapier (SPN v4.0.3), implementation. Rapier.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Rapier.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Rapier";

}  // namespace

// Java (:44-52). image_ and hitSound are unported asset ids (see Rapier.h).
Rapier::Rapier() {
	hitSoundPitch = 1.3f;
	tier = 1;
	DLY = 1.0f;  // Java never assigns DLY: it stays Weapon's default of 1.
	bones = false;
}

// Java (:54-58): 4*(tier+1) base, lvl*(tier+1) scaling.
int Rapier::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:60-63).
int Rapier::defenseFactor(actors::Char* owner) {
	(void)owner;
	return 1;
}

// Java (:65-68). The key resolves to meleeweapon.prompt through the chain.
spd::String Rapier::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:70-75).
void Rapier::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(5+1.5*lvl) damage, roughly +111% base damage, +100% scaling.
	const int dmgBoost =
		augment.damageFactor(5 + spd::Math::round(1.5f * buffedLvl()));
	lungeAbility(hero, target, 1.0f, dmgBoost, *this);
}

// Java (:77-85).
spd::String Rapier::abilityInfo() {
	const int dmgBoost =
		levelKnown ? 5 + spd::Math::round(1.5f * buffedLvl()) : 5;
	if (levelKnown) {
		return messages::Messages::get(
			messageClass(), "ability_desc",
			augment.damageFactor(min() + dmgBoost),
			augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                                min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:87-90).
spd::String Rapier::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 5 + spd::Math::round(1.5f * level);
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// Java (:92-177).
void Rapier::lungeAbility(actors::hero::Hero* hero, int32_t target,
                          float dmgMulti, int32_t dmgBoost,
                          MeleeWeapon& wep) {
	(void)hero;
	(void)target;
	(void)dmgMulti;
	(void)dmgBoost;
	(void)wep;
	unportedMethod("Rapier::lungeAbility",
	               "Hero, Actor, Dungeon, Door, PathFinder, GameScene, "
	               "AttackIndicator, Invisibility, Sample and the Charger buff");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Rapier::javaClassName() const {
	return kName;
}

const messages::MessageClass* Rapier::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		&kItemClass};
	static const messages::MessageClass kKindOfWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon",
		&kEquipableItemClass};
	static const messages::MessageClass kWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon",
		&kKindOfWeaponClass};
	static const messages::MessageClass kMeleeWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		"MeleeWeapon",
		&kWeaponClass};
	static const messages::MessageClass kRapierClass{
		kName, &kMeleeWeaponClass};
	return &kRapierClass;
}

const messages::MessageClass* Rapier::messageClass() const {
	return staticMessageClass();
}

bool Rapier::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Rapier",
	Rapier);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
