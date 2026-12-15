// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.HandAxe (SPN v4.0.3), implementation. HandAxe.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/HandAxe.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.HandAxe";

}  // namespace

// Java (:31-38). image_ and hitSound are unported asset ids (see the header).
HandAxe::HandAxe() {
	hitSoundPitch = 1.0f;
	tier = 2;
	ACC = 1.32f;  // 32% boost to accuracy
}

// Java (:40-44): 4*(tier+1) base, lvl*(tier+1) scaling.
int HandAxe::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:46-49). The key resolves to meleeweapon.prompt through the chain.
spd::String HandAxe::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:51-56).
void HandAxe::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)hero;
	(void)target;
	// Java: int dmgBoost = augment.damageFactor(4 + Math.round(1.5f*buffedLvl()));
	//       Mace.heavyBlowAbility(hero, target, 1, dmgBoost, this);
	unportedMethod("HandAxe::duelistAbility",
	               "Mace::heavyBlowAbility (Hero, Actor, Dungeon, "
	               "AttackIndicator, Invisibility, Sample and Mace)");
}

// Java (:58-66).
spd::String HandAxe::abilityInfo() {
	const int dmgBoost =
		levelKnown ? 4 + spd::Math::round(1.5f * buffedLvl()) : 4;
	if (levelKnown) {
		return messages::Messages::get(
			messageClass(), "ability_desc",
			augment.damageFactor(min() + dmgBoost),
			augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                                min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:68-71).
spd::String HandAxe::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 4 + spd::Math::round(1.5f * level);
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* HandAxe::javaClassName() const {
	return kName;
}

const messages::MessageClass* HandAxe::staticMessageClass() {
	static const messages::MessageClass kHandAxeClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kHandAxeClass;
}

const messages::MessageClass* HandAxe::messageClass() const {
	return staticMessageClass();
}

bool HandAxe::isInstanceOf(const char* javaClassName) const {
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
