// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Greataxe (SPN v4.0.3), implementation. Greataxe.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Greataxe.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Greataxe";

}  // namespace

// Java (:39-45). image_ and hitSound are unported asset ids (see the header).
Greataxe::Greataxe() {
	hitSoundPitch = 1.0f;
	tier = 5;
}

// Java (:47-51): 5*(tier+4) base, lvl*(tier+1) scaling.
int Greataxe::max(int32_t lvl) {
	return 5 * (tier + 4) + lvl * (tier + 1);
}

// Java (:53-60): 20 base strength req, up from 18.
int Greataxe::STRReq(int32_t lvl) {
	int req = STRReq(tier + 1, lvl);
	if (masteryPotionBonus) {
		req -= 2;
	}
	return req;
}

// Java (:62-65). The key resolves to meleeweapon.prompt through the chain.
spd::String Greataxe::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:67-115).
void Greataxe::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)hero;
	(void)target;
	// Java's early exits are all GLog messages (GLog is unported), the attack
	// itself is Hero::attack/Callback/AttackIndicator/Invisibility/Sample.
	unportedMethod("Greataxe::duelistAbility",
	               "GLog, Hero sprite/Callback, Actor, Dungeon.level FOV, "
	               "Belongings.abilityWeapon, AttackIndicator, Invisibility and "
	               "Sample");
}

// Java (:117-125).
spd::String Greataxe::abilityInfo() {
	const int dmgBoost = levelKnown ? 15 + 2 * buffedLvl() : 15;
	if (levelKnown) {
		return messages::Messages::get(
			messageClass(), "ability_desc",
			augment.damageFactor(min() + dmgBoost),
			augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                                min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:127-130).
spd::String Greataxe::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 15 + 2 * level;
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Greataxe::javaClassName() const {
	return kName;
}

const messages::MessageClass* Greataxe::staticMessageClass() {
	static const messages::MessageClass kGreataxeClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kGreataxeClass;
}

const messages::MessageClass* Greataxe::messageClass() const {
	return staticMessageClass();
}

bool Greataxe::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Greataxe",
	Greataxe);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
