// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.WarHammer (SPN v4.0.3), implementation. WarHammer.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WarHammer.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WarHammer";

}  // namespace

// Java (:31-38). image_ and hitSound are unported asset ids (see
// WarHammer.h).
WarHammer::WarHammer() {
	image_ = sprites::ItemSpriteSheet::WAR_HAMMER;
	hitSoundPitch = 1.0f;
	tier = 5;
	ACC = 1.20f;  // 20% boost to accuracy
}

// Java (:40-44): 24 base, down from 30; scaling unchanged.
int WarHammer::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:46-49). The key resolves to meleeweapon.prompt through the chain.
spd::String WarHammer::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:51-56).
void WarHammer::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(6+1.5*lvl) damage, roughly +40% base dmg, +45% scaling
	const int dmgBoost =
		augment.damageFactor(6 + spd::Math::round(1.5f * buffedLvl()));
	Mace::heavyBlowAbility(hero, target, 1.0f, dmgBoost, *this);
}

// Java (:58-61).
spd::String WarHammer::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 6 + spd::Math::round(1.5f * level);
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// Java (:63-71).
spd::String WarHammer::abilityInfo() {
	const int dmgBoost =
		levelKnown ? 6 + spd::Math::round(1.5f * buffedLvl()) : 6;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(min() + dmgBoost),
		                               augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               min(0) + dmgBoost, max(0) + dmgBoost);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WarHammer::javaClassName() const {
	return kName;
}

const messages::MessageClass* WarHammer::staticMessageClass() {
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
	static const messages::MessageClass kWarHammerClass{kName,
	                                                    &kMeleeWeaponClass};
	return &kWarHammerClass;
}

const messages::MessageClass* WarHammer::messageClass() const {
	return staticMessageClass();
}

bool WarHammer::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WarHammer",
	WarHammer);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
