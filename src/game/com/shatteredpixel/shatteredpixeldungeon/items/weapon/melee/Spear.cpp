// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Spear (SPN v4.0.3), implementation. Spear.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Spear.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Spear";

}  // namespace

// Java (:42-50). image_ and hitSound are unported asset ids (see Spear.h).
Spear::Spear() {
	hitSoundPitch = 0.9f;
	tier = 2;
	DLY = 1.5f;  // 0.67x speed
	RCH = 2;     // extra reach
}

// Java (:52-56): 20 base, up from 15; +4 per level, up from +3.
int Spear::max(int32_t lvl) {
	return spd::Math::round(6.67f * (tier + 1)) +
	       lvl * spd::Math::round(1.33f * (tier + 1));
}

// Java (:58-61). The key resolves to meleeweapon.prompt through the chain.
spd::String Spear::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:63-68).
void Spear::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(9+2*lvl) damage, roughly +83% base damage, +80% scaling
	const int dmgBoost =
		augment.damageFactor(9 + spd::Math::round(2.0f * buffedLvl()));
	Spear::spikeAbility(hero, target, 1.0f, dmgBoost, *this);
}

// Java (:70-78).
spd::String Spear::abilityInfo() {
	const int dmgBoost =
		levelKnown ? 9 + spd::Math::round(2.0f * buffedLvl()) : 9;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(min() + dmgBoost),
		                               augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:80-83).
spd::String Spear::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 9 + spd::Math::round(2.0f * level);
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// Java (:85-129).
void Spear::spikeAbility(actors::hero::Hero* hero, int32_t target,
                         float dmgMulti, int dmgBoost, MeleeWeapon& wep) {
	(void)hero;
	(void)target;
	(void)dmgMulti;
	(void)dmgBoost;
	(void)wep;
	unportedMethod("Spear::spikeAbility",
	               "Hero, Actor, Dungeon, GLog, AttackIndicator, Callback, "
	               "Pushing, Ballistica, WandOfBlastWave, Sample, Invisibility "
	               "and MeleeWeapon::beforeAbilityUsed/afterAbilityUsed/"
	               "onAbilityKill");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Spear::javaClassName() const {
	return kName;
}

const messages::MessageClass* Spear::staticMessageClass() {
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
	static const messages::MessageClass kSpearClass{kName,
	                                                &kMeleeWeaponClass};
	return &kSpearClass;
}

const messages::MessageClass* Spear::messageClass() const {
	return staticMessageClass();
}

bool Spear::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Spear", Spear);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
