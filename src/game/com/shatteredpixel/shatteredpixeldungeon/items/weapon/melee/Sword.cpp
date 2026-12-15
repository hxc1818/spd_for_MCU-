// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Sword (SPN v4.0.3), implementation. Sword.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sword.h"

#include <cstring>
#include <string>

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sword";

// The JVM binary name Java's Sword.CleaveTracker.class lookup resolves to.
// The nested buff is not ported, so Char::buff (an exact-class name test) can
// never match it in this build -- which is Java's own "buff absent" result.
const char* const kCleaveTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sword$CleaveTracker";

}  // namespace

// Java (:42-48). image_ and hitSound are unported asset ids (see Sword.h).
Sword::Sword() {
	hitSoundPitch = 1.0f;
	tier = 3;
}

// Java (:50-57).
int Sword::baseChargeUse(actors::hero::Hero* hero, actors::Char* target) {
	(void)target;
	if (hero != nullptr && hero->buff(kCleaveTrackerName) != nullptr) {
		return 0;
	}
	return 1;
}

// Java (:59-62). The key resolves to meleeweapon.prompt through the chain.
spd::String Sword::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:64-69).
void Sword::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(5+lvl) damage, roughly +45% base dmg, +40% scaling
	const int dmgBoost = augment.damageFactor(5 + buffedLvl());
	Sword::cleaveAbility(hero, target, 1.0f, dmgBoost, *this);
}

// Java (:71-79).
spd::String Sword::abilityInfo() {
	const int dmgBoost = levelKnown ? 5 + buffedLvl() : 5;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(min() + dmgBoost),
		                               augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:81-84).
spd::String Sword::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 5 + level;
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// Java (:86-133).
void Sword::cleaveAbility(actors::hero::Hero* hero, int32_t target,
                          float dmgMulti, int dmgBoost, MeleeWeapon& wep) {
	(void)hero;
	(void)target;
	(void)dmgMulti;
	(void)dmgBoost;
	(void)wep;
	unportedMethod("Sword::cleaveAbility",
	               "Hero, Actor, Dungeon, GLog, AttackIndicator, Callback, "
	               "Sample, Invisibility, CleaveTracker and MeleeWeapon::"
	               "beforeAbilityUsed/afterAbilityUsed/onAbilityKill");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Sword::javaClassName() const {
	return kName;
}

const messages::MessageClass* Sword::staticMessageClass() {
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
	static const messages::MessageClass kSwordClass{kName,
	                                                &kMeleeWeaponClass};
	return &kSwordClass;
}

const messages::MessageClass* Sword::messageClass() const {
	return staticMessageClass();
}

bool Sword::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sword", Sword);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
