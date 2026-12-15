// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Sai (SPN v4.0.3), implementation. Sai.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sai.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sai";

}  // namespace

// Java (:44-51). image_ and hitSound are unported asset ids (see Sai.h).
Sai::Sai() {
	hitSoundPitch = 1.3f;
	tier = 3;
	DLY = 0.5f;  // 2x speed
}

// Java (:53-57): 10 base, down from 20; +2 per level, down from +4.
int Sai::max(int32_t lvl) {
	return spd::Math::round(2.5f * (tier + 1)) +
	       lvl * spd::Math::round(0.5f * (tier + 1));
}

// Java (:59-62). The key resolves to meleeweapon.prompt through the chain.
spd::String Sai::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:64-69).
void Sai::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(4+lvl) damage, roughly +60% base damage, +67% scaling
	const int dmgBoost = augment.damageFactor(4 + buffedLvl());
	Sai::comboStrikeAbility(hero, target, 0.0f, dmgBoost, *this);
}

// Java (:71-79).
spd::String Sai::abilityInfo() {
	const int dmgBoost = levelKnown ? 4 + buffedLvl() : 4;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               augment.damageFactor(dmgBoost));
}

// Java (:81-83).
spd::String Sai::upgradeAbilityStat(int32_t level) {
	return spd::String("+" + std::to_string(augment.damageFactor(4 + level)));
}

// Java (:85-131).
void Sai::comboStrikeAbility(actors::hero::Hero* hero, int32_t target,
                             float multiPerHit, int boostPerHit,
                             MeleeWeapon& wep) {
	(void)hero;
	(void)target;
	(void)multiPerHit;
	(void)boostPerHit;
	(void)wep;
	unportedMethod("Sai::comboStrikeAbility",
	               "Hero, Actor, Dungeon, GLog, AttackIndicator, Callback, "
	               "Sample, Invisibility, ComboStrikeTracker and MeleeWeapon::"
	               "beforeAbilityUsed/afterAbilityUsed/onAbilityKill");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Sai::javaClassName() const {
	return kName;
}

const messages::MessageClass* Sai::staticMessageClass() {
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
	static const messages::MessageClass kSaiClass{kName, &kMeleeWeaponClass};
	return &kSaiClass;
}

const messages::MessageClass* Sai::messageClass() const {
	return staticMessageClass();
}

bool Sai::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sai", Sai);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
