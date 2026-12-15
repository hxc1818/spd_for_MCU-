// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Whip (SPN v4.0.3), implementation. Whip.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Whip.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Whip";

}  // namespace

// Java (:39-46). image_ and hitSound are unported asset ids (see Whip.h).
Whip::Whip() {
	hitSoundPitch = 1.1f;
	tier = 3;
	RCH = 3;  // lots of extra reach
}

// Java (:48-52): 15 base, down from 20; +3 per level, down from +4.
int Whip::max(int32_t lvl) {
	return 5 * (tier) + lvl * (tier);
}

// Java (:54-97).
void Whip::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)hero;
	(void)target;
	unportedMethod("Whip::duelistAbility",
	               "Actor::chars, Dungeon level FOV/trueDistance, Hero::"
	               "canAttack, Hero sprite, GLog, throwSound, Invisibility and "
	               "MeleeWeapon::beforeAbilityUsed/afterAbilityUsed/onAbilityKill");
}

// Java (:99-106).
spd::String Whip::abilityInfo() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(min()),
		                               augment.damageFactor(max()));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               min(0), max(0));
}

// Java (:108-110).
spd::String Whip::upgradeAbilityStat(int32_t level) {
	return spd::String(
		std::to_string(augment.damageFactor(min(level))) + "-" +
		std::to_string(augment.damageFactor(max(level))));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Whip::javaClassName() const {
	return kName;
}

const messages::MessageClass* Whip::staticMessageClass() {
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
	static const messages::MessageClass kWhipClass{kName,
	                                               &kMeleeWeaponClass};
	return &kWhipClass;
}

const messages::MessageClass* Whip::messageClass() const {
	return staticMessageClass();
}

bool Whip::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Whip", Whip);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
