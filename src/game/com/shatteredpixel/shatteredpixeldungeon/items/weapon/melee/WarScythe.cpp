// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.WarScythe (SPN v4.0.3), implementation. WarScythe.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WarScythe.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sickle.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WarScythe";

}  // namespace

// Java (:31-38). image_ and hitSound are unported asset ids (see
// WarScythe.h).
WarScythe::WarScythe() {
	image_ = sprites::ItemSpriteSheet::WAR_SCYTHE;
	hitSoundPitch = 0.9f;
	tier = 5;
	ACC = 0.8f;  // 20% penalty to accuracy
}

// Java (:40-44): 40 base, up from 30; scaling unchanged.
int WarScythe::max(int32_t lvl) {
	return spd::Math::round(6.67f * (tier + 1)) + lvl * (tier + 1);
}

// Java (:46-49). The key resolves to meleeweapon.prompt through the chain.
spd::String WarScythe::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:51-56).
void WarScythe::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// replaces damage with 30+4.5*lvl bleed, roughly 133% avg base dmg,
	// 129% avg scaling
	const int bleedAmt =
		augment.damageFactor(spd::Math::round(30.0f + 4.5f * buffedLvl()));
	Sickle::harvestAbility(hero, target, 0.0f, bleedAmt, *this);
}

// Java (:59-66).
spd::String WarScythe::abilityInfo() {
	const int bleedAmt =
		levelKnown ? spd::Math::round(30.0f + 4.5f * buffedLvl()) : 30;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(bleedAmt));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               bleedAmt);
}

// Java (:68-71).
spd::String WarScythe::upgradeAbilityStat(int32_t level) {
	return spd::String(std::to_string(
		augment.damageFactor(spd::Math::round(30.0f + 4.5f * level))));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WarScythe::javaClassName() const {
	return kName;
}

const messages::MessageClass* WarScythe::staticMessageClass() {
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
	static const messages::MessageClass kWarScytheClass{kName,
	                                                    &kMeleeWeaponClass};
	return &kWarScytheClass;
}

const messages::MessageClass* WarScythe::messageClass() const {
	return staticMessageClass();
}

bool WarScythe::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WarScythe",
	WarScythe);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
