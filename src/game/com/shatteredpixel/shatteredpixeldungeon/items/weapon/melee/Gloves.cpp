// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Gloves (SPN v4.0.3), implementation. Gloves.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Gloves.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sai.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Gloves";

}  // namespace

// Java (:31-40). image_ and hitSound are unported asset ids (see the header).
Gloves::Gloves() {
	image_ = sprites::ItemSpriteSheet::GLOVES;
	hitSoundPitch = 1.3f;
	tier = 1;
	DLY = 0.5f;  // 2x speed
	bones = false;
}

// Java (:42-46): round(2.5*(tier+1)) base, lvl*round(0.5*(tier+1)) scaling.
int Gloves::max(int32_t lvl) {
	return spd::Math::round(2.5f * (tier + 1)) +
	       lvl * spd::Math::round(0.5f * (tier + 1));
}

// Java (:48-51). The key resolves to meleeweapon.prompt through the chain.
spd::String Gloves::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:53-58).
void Gloves::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(3+lvl) damage, roughly +100% base damage, +100% scaling
	const int dmgBoost = augment.damageFactor(3 + buffedLvl());
	Sai::comboStrikeAbility(hero, target, 0.0f, dmgBoost, *this);
}

// Java (:60-68).
spd::String Gloves::abilityInfo() {
	const int dmgBoost = levelKnown ? 3 + buffedLvl() : 3;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               augment.damageFactor(dmgBoost));
}

// Java (:70-72).
spd::String Gloves::upgradeAbilityStat(int32_t level) {
	return spd::String("+") + spd::String(
		std::to_string(augment.damageFactor(3 + level)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Gloves::javaClassName() const {
	return kName;
}

const messages::MessageClass* Gloves::staticMessageClass() {
	static const messages::MessageClass kGlovesClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kGlovesClass;
}

const messages::MessageClass* Gloves::messageClass() const {
	return staticMessageClass();
}

bool Gloves::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Gloves",
	Gloves);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
