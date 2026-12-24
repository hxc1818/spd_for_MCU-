// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Shortsword (SPN v4.0.3), implementation. Shortsword.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Shortsword.h"

#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Shortsword";

// The JVM binary name Java's Sword.CleaveTracker.class lookup resolves to.
// Sword's nested buff is not ported, so Char::buff (an exact-class name test)
// can never match it in this build -- which is Java's own "buff absent" result.
const char* const kCleaveTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sword$CleaveTracker";

}  // namespace

// Java (:32-38). image_ and hitSound are unported asset ids (see
// Shortsword.h).
Shortsword::Shortsword() {
	image_ = sprites::ItemSpriteSheet::SHORTSWORD;
	hitSoundPitch = 1.1f;
	tier = 2;
}

// Java (:40-47).
int Shortsword::baseChargeUse(actors::hero::Hero* hero,
                              actors::Char* target) {
	(void)target;
	if (hero != nullptr && hero->buff(kCleaveTrackerName) != nullptr) {
		return 0;
	}
	return 1;
}

// Java (:49-52). The key resolves to meleeweapon.prompt through the chain.
spd::String Shortsword::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:54-59).
void Shortsword::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(4+lvl) damage, roughly +50% base dmg, +50% scaling
	const int dmgBoost = augment.damageFactor(4 + buffedLvl());
	Sword::cleaveAbility(hero, target, 1.0f, dmgBoost, *this);
}

// Java (:61-69).
spd::String Shortsword::abilityInfo() {
	const int dmgBoost = levelKnown ? 4 + buffedLvl() : 4;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(min() + dmgBoost),
		                               augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:71-74).
spd::String Shortsword::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 4 + level;
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Shortsword::javaClassName() const {
	return kName;
}

const messages::MessageClass* Shortsword::staticMessageClass() {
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
	static const messages::MessageClass kShortswordClass{
		kName, &kMeleeWeaponClass};
	return &kShortswordClass;
}

const messages::MessageClass* Shortsword::messageClass() const {
	return staticMessageClass();
}

bool Shortsword::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Shortsword",
	Shortsword);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
