// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.BattleAxe (SPN v4.0.3), implementation. BattleAxe.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/BattleAxe.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.BattleAxe";

}  // namespace

// Java (:31-38). image_ and hitSound are unported asset ids (see the header).
BattleAxe::BattleAxe() {
	image_ = sprites::ItemSpriteSheet::BATTLE_AXE;
	hitSoundPitch = 0.9f;
	tier = 4;
	ACC = 1.24f;  // 24% boost to accuracy
}

// Java (:40-44): 4*(tier+1) base, lvl*(tier+1) scaling.
int BattleAxe::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:46-49). The key resolves to meleeweapon.prompt through the chain.
spd::String BattleAxe::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:51-56).
void BattleAxe::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(5+1.5*lvl) damage, roughly +40% base dmg, +50% scaling
	const int dmgBoost =
		augment.damageFactor(5 + spd::Math::round(1.5f * buffedLvl()));
	Mace::heavyBlowAbility(hero, target, 1.0f, dmgBoost, *this);
}

// Java (:58-66).
spd::String BattleAxe::abilityInfo() {
	const int dmgBoost =
		levelKnown ? 5 + spd::Math::round(1.5f * buffedLvl()) : 5;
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
spd::String BattleAxe::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 5 + spd::Math::round(1.5f * level);
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* BattleAxe::javaClassName() const {
	return kName;
}

const messages::MessageClass* BattleAxe::staticMessageClass() {
	static const messages::MessageClass kBattleAxeClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kBattleAxeClass;
}

const messages::MessageClass* BattleAxe::messageClass() const {
	return staticMessageClass();
}

bool BattleAxe::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.BattleAxe",
	BattleAxe);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
