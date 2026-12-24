// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Greatsword (SPN v4.0.3), implementation. Greatsword.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Greatsword.h"

#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sword.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Greatsword";

// The JVM binary name Java's Sword.CleaveTracker.class lookup resolves to.
// Sword is not ported, so Char::buff (an exact-class name test) can never
// match it in this build -- which is Java's own "buff absent" result.
const char* const kCleaveTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sword$CleaveTracker";

}  // namespace

// Java (:32-38). image_ and hitSound are unported asset ids (see the header).
Greatsword::Greatsword() {
	image_ = sprites::ItemSpriteSheet::GREATSWORD;
	hitSoundPitch = 1.0f;
	tier = 5;
}

// Java (:40-47).
int Greatsword::baseChargeUse(actors::hero::Hero* hero,
                              actors::Char* target) {
	(void)target;
	if (hero != nullptr && hero->buff(kCleaveTrackerName) != nullptr) {
		return 0;
	}
	return 1;
}

// Java (:49-52). The key resolves to meleeweapon.prompt through the chain.
spd::String Greatsword::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:54-59).
void Greatsword::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(7+lvl) damage, roughly +40% base dmg, +30% scaling
	const int dmgBoost = augment.damageFactor(7 + buffedLvl());
	Sword::cleaveAbility(hero, target, 1.0f, dmgBoost, *this);
}

// Java (:61-69).
spd::String Greatsword::abilityInfo() {
	const int dmgBoost = levelKnown ? 7 + buffedLvl() : 7;
	if (levelKnown) {
		return messages::Messages::get(
			messageClass(), "ability_desc",
			augment.damageFactor(min() + dmgBoost),
			augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                                min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:71-74).
spd::String Greatsword::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 7 + level;
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Greatsword::javaClassName() const {
	return kName;
}

const messages::MessageClass* Greatsword::staticMessageClass() {
	static const messages::MessageClass kGreatswordClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kGreatswordClass;
}

const messages::MessageClass* Greatsword::messageClass() const {
	return staticMessageClass();
}

bool Greatsword::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Greatsword",
	Greatsword);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
