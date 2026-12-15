// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Quarterstaff (SPN v4.0.3), implementation. Quarterstaff.h owns the
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Quarterstaff.h"

#include <cstring>
#include <string>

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Quarterstaff";

}  // namespace

// Java (:35-41). image_ and hitSound are unported asset ids (see
// Quarterstaff.h).
Quarterstaff::Quarterstaff() {
	hitSoundPitch = 1.0f;
	tier = 2;
}

// Java (:43-47): 12 base, down from 15; scaling unchanged.
int Quarterstaff::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:49-52).
int Quarterstaff::defenseFactor(actors::Char* owner) {
	(void)owner;
	return 2;  // 2 extra defence
}

// Java (:54-62).
void Quarterstaff::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)hero;
	(void)target;
	// Java: beforeAbilityUsed(hero, null);
	//       Buff.prolong(hero, DefensiveStance.class, 3 + buffedLvl());
	//       hero.sprite.operate(hero.pos); hero.next(); afterAbilityUsed(hero);
	unportedMethod("Quarterstaff::duelistAbility",
	               "DefensiveStance buff, Hero sprite and MeleeWeapon::"
	               "beforeAbilityUsed/afterAbilityUsed");
}

// Java (:64-71).
spd::String Quarterstaff::abilityInfo() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               4 + buffedLvl());
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc", 4);
}

// Java (:73-76): Integer.toString(4+level).
spd::String Quarterstaff::upgradeAbilityStat(int32_t level) {
	return spd::String(std::to_string(4 + level));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Quarterstaff::javaClassName() const {
	return kName;
}

const messages::MessageClass* Quarterstaff::staticMessageClass() {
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
	static const messages::MessageClass kQuarterstaffClass{
		kName, &kMeleeWeaponClass};
	return &kQuarterstaffClass;
}

const messages::MessageClass* Quarterstaff::messageClass() const {
	return staticMessageClass();
}

bool Quarterstaff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Quarterstaff",
	Quarterstaff);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
