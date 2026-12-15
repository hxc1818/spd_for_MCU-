// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Glaive (SPN v4.0.3), implementation. Glaive.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Glaive.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Glaive";

}  // namespace

// Java (:31-39). image_ and hitSound are unported asset ids (see the header).
Glaive::Glaive() {
	hitSoundPitch = 0.8f;
	tier = 5;
	DLY = 1.5f;  // 0.67x speed
	RCH = 2;     // extra reach
}

// Java (:41-45): round(6.67*(tier+1)) base, lvl*round(1.33*(tier+1)) scaling.
int Glaive::max(int32_t lvl) {
	return spd::Math::round(6.67f * (tier + 1)) +
	       lvl * spd::Math::round(1.33f * (tier + 1));
}

// Java (:47-50). The key resolves to meleeweapon.prompt through the chain.
spd::String Glaive::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:52-57).
void Glaive::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)hero;
	(void)target;
	// Java: int dmgBoost = augment.damageFactor(12 + Math.round(2.5f*buffedLvl()));
	//       Spear.spikeAbility(hero, target, 1, dmgBoost, this);
	unportedMethod("Glaive::duelistAbility",
	               "Spear::spikeAbility (Hero, Actor, Dungeon, "
	               "AttackIndicator, Invisibility, Sample and Spear)");
}

// Java (:59-62).
spd::String Glaive::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 12 + spd::Math::round(2.5f * level);
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// Java (:64-72).
spd::String Glaive::abilityInfo() {
	const int dmgBoost =
		levelKnown ? 12 + spd::Math::round(2.5f * buffedLvl()) : 12;
	if (levelKnown) {
		return messages::Messages::get(
			messageClass(), "ability_desc",
			augment.damageFactor(min() + dmgBoost),
			augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                                min(0) + dmgBoost, max(0) + dmgBoost);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Glaive::javaClassName() const {
	return kName;
}

const messages::MessageClass* Glaive::staticMessageClass() {
	static const messages::MessageClass kGlaiveClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kGlaiveClass;
}

const messages::MessageClass* Glaive::messageClass() const {
	return staticMessageClass();
}

bool Glaive::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// SPD_REGISTER_CLASS for this class is intentionally absent: the temporary
// generated registry file (generated_melee_weapons.generated.cpp) owns the
// registration until this wave merges, and the global registry is
// first-wins. Integration moves the registration here afterwards.

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
