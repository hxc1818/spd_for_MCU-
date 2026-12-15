// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Mace (SPN v4.0.3), implementation. Mace.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Mace.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Mace";

}  // namespace

// Java (:42-49). image_ and hitSound are unported asset ids (see Mace.h).
Mace::Mace() {
	hitSoundPitch = 1.0f;
	tier = 3;
	ACC = 1.28f;  // 28% boost to accuracy
}

// Java (:51-55): 16 base, down from 20; scaling unchanged.
int Mace::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:57-60). The key resolves to meleeweapon.prompt through the chain.
spd::String Mace::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:62-67).
void Mace::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(5+1.5*lvl) damage, roughly +55% base dmg, +60% scaling
	const int dmgBoost =
		augment.damageFactor(5 + spd::Math::round(1.5f * buffedLvl()));
	Mace::heavyBlowAbility(hero, target, 1.0f, dmgBoost, *this);
}

// Java (:69-77).
spd::String Mace::abilityInfo() {
	const int dmgBoost =
		levelKnown ? 5 + spd::Math::round(1.5f * buffedLvl()) : 5;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(min() + dmgBoost),
		                               augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:79-82).
spd::String Mace::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 5 + spd::Math::round(1.5f * level);
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// Java (:84-129).
void Mace::heavyBlowAbility(actors::hero::Hero* hero, int32_t target,
                            float dmgMulti, int dmgBoost,
                            MeleeWeapon& wep) {
	(void)hero;
	(void)target;
	(void)dmgMulti;
	(void)dmgBoost;
	(void)wep;
	unportedMethod("Mace::heavyBlowAbility",
	               "Hero, Actor, Dungeon, GLog, AttackIndicator, Callback, "
	               "Sample, Daze, Invisibility and MeleeWeapon::beforeAbilityUsed/"
	               "afterAbilityUsed/onAbilityKill");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Mace::javaClassName() const {
	return kName;
}

const messages::MessageClass* Mace::staticMessageClass() {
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
	static const messages::MessageClass kMaceClass{kName, &kMeleeWeaponClass};
	return &kMaceClass;
}

const messages::MessageClass* Mace::messageClass() const {
	return staticMessageClass();
}

bool Mace::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Mace", Mace);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
