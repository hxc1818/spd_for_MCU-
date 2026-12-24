// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.WornShortsword (SPN v4.0.3), implementation. WornShortsword.h owns
// the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WornShortsword";

// The JVM binary name Java's Sword.CleaveTracker.class lookup resolves to.
// Sword is not ported, so Char::buff (an exact-class name test) can never
// match it in this build -- which is Java's own "buff absent" result.
const char* const kCleaveTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sword$CleaveTracker";

}  // namespace

// Java (:32-40). image_ and hitSound are unported asset ids (see the header).
WornShortsword::WornShortsword() {
	image_ = sprites::ItemSpriteSheet::WORN_SHORTSWORD;
	hitSoundPitch = 1.1f;
	tier = 1;
	bones = false;
}

// Java (:42-49).
int WornShortsword::baseChargeUse(actors::hero::Hero* hero,
                                  actors::Char* target) {
	(void)target;
	if (hero != nullptr && hero->buff(kCleaveTrackerName) != nullptr) {
		return 0;
	}
	return 1;
}

// Java (:51-54). The key resolves to meleeweapon.prompt through the chain.
spd::String WornShortsword::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:56-61).
void WornShortsword::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(3+lvl) damage, roughly +55% base dmg, +67% scaling
	const int dmgBoost = augment.damageFactor(3 + buffedLvl());
	Sword::cleaveAbility(hero, target, 1.0f, dmgBoost, *this);
}

// Java (:63-71).
spd::String WornShortsword::abilityInfo() {
	const int dmgBoost = levelKnown ? 3 + buffedLvl() : 3;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                                augment.damageFactor(min() + dmgBoost),
		                                augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                                min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:73-76).
spd::String WornShortsword::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 3 + level;
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WornShortsword::javaClassName() const {
	return kName;
}

const messages::MessageClass* WornShortsword::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		&kItemClass};
	static const messages::MessageClass kKindOfWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon",
		&kEquipableItemClass};
	static const messages::MessageClass kWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon",
		&kKindOfWeaponClass};
	static const messages::MessageClass kMeleeWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		"MeleeWeapon",
		&kWeaponClass};
	static const messages::MessageClass kWornShortswordClass{
		kName, &kMeleeWeaponClass};
	return &kWornShortswordClass;
}

const messages::MessageClass* WornShortsword::messageClass() const {
	return staticMessageClass();
}

bool WornShortsword::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WornShortsword",
	WornShortsword);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
