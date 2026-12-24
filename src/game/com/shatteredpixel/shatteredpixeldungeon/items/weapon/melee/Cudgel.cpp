// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Cudgel (SPN v4.0.3), implementation. Cudgel.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Cudgel.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Mace.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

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
	image_ = sprites::ItemSpriteSheet::CUDGEL;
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
	// +(3+1.5*lvl) damage, roughly +67% base dmg, +100% scaling
	const int dmgBoost =
		augment.damageFactor(3 + spd::Math::round(1.5f * buffedLvl()));
	Mace::heavyBlowAbility(hero, target, 1.0f, dmgBoost, *this);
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

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Cudgel",
	Cudgel);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
