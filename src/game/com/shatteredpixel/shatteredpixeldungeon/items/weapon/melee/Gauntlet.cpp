// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Gauntlet (SPN v4.0.3), implementation. Gauntlet.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Gauntlet.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Gauntlet";

}  // namespace

// Java (:31-38). image_ and hitSound are unported asset ids (see the header).
Gauntlet::Gauntlet() {
	image_ = sprites::ItemSpriteSheet::GAUNTLETS;
	hitSoundPitch = 1.2f;
	tier = 5;
	DLY = 0.5f;  // 2x speed
}

// Java (:40-44): round(2.5*(tier+1)) base, lvl*round(0.5*(tier+1)) scaling.
int Gauntlet::max(int32_t lvl) {
	return spd::Math::round(2.5f * (tier + 1)) +
	       lvl * spd::Math::round(0.5f * (tier + 1));
}

// Java (:46-49). The key resolves to meleeweapon.prompt through the chain.
spd::String Gauntlet::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:51-56).
void Gauntlet::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(5+lvl) damage, roughly +50% base damage, +50% scaling
	const int dmgBoost = augment.damageFactor(5 + buffedLvl());
	Sai::comboStrikeAbility(hero, target, 0.0f, dmgBoost, *this);
}

// Java (:58-66).
spd::String Gauntlet::abilityInfo() {
	const int dmgBoost = levelKnown ? 5 + buffedLvl() : 5;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               augment.damageFactor(dmgBoost));
}

// Java (:68-70).
spd::String Gauntlet::upgradeAbilityStat(int32_t level) {
	return spd::String("+") + spd::String(
		std::to_string(augment.damageFactor(5 + level)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Gauntlet::javaClassName() const {
	return kName;
}

const messages::MessageClass* Gauntlet::staticMessageClass() {
	static const messages::MessageClass kGauntletClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kGauntletClass;
}

const messages::MessageClass* Gauntlet::messageClass() const {
	return staticMessageClass();
}

bool Gauntlet::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Gauntlet",
	Gauntlet);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
