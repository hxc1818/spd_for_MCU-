// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Cudgel (SPN v4.0.3), implementation. Cudgel.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Cudgel.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Cudgel";

}  // namespace

// Java (:31-40). image_ and hitSound are unported asset ids (see the header).
Cudgel::Cudgel() {
	hitSoundPitch = 1.2f;
	tier = 1;
	ACC = 1.40f;  // 40% boost to accuracy
	bones = false;
}

// Java (:42-46): 4*(tier+1) base, lvl*(tier+1) scaling.
int Cudgel::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:48-51). The key resolves to meleeweapon.prompt through the chain.
spd::String Cudgel::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:53-58).
void Cudgel::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)hero;
	(void)target;
	// Java: int dmgBoost = augment.damageFactor(3 + Math.round(1.5f*buffedLvl()));
	//       Mace.heavyBlowAbility(hero, target, 1, dmgBoost, this);
	unportedMethod("Cudgel::duelistAbility",
	               "Mace::heavyBlowAbility (Hero, Actor, Dungeon, "
	               "AttackIndicator, Invisibility, Sample and Mace)");
}

// Java (:60-68).
spd::String Cudgel::abilityInfo() {
	const int dmgBoost =
		levelKnown ? 3 + spd::Math::round(1.5f * buffedLvl()) : 3;
	if (levelKnown) {
		return messages::Messages::get(
			messageClass(), "ability_desc",
			augment.damageFactor(min() + dmgBoost),
			augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                                min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:70-73).
spd::String Cudgel::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 3 + spd::Math::round(1.5f * level);
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Cudgel::javaClassName() const {
	return kName;
}

const messages::MessageClass* Cudgel::staticMessageClass() {
	static const messages::MessageClass kCudgelClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kCudgelClass;
}

const messages::MessageClass* Cudgel::messageClass() const {
	return staticMessageClass();
}

bool Cudgel::isInstanceOf(const char* javaClassName) const {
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
