// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Quarterstaff (SPN v4.0.3), implementation. Quarterstaff.h owns the
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Quarterstaff.h"

#include <algorithm>
#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Quarterstaff";
// Java's Quarterstaff.DefensiveStance.class lookup name.
const char* const kDefensiveStanceName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Quarterstaff$DefensiveStance";

}  // namespace

// Java (:35-41). image_ and hitSound are unported asset ids (see
// Quarterstaff.h).
Quarterstaff::Quarterstaff() {
	image_ = sprites::ItemSpriteSheet::QUARTERSTAFF;
	hitSoundPitch = 1.0f;
	tier = 2;
}

// Java (:43-47): 12 base, down from 15; scaling unchanged.
int Quarterstaff::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:49-52).
int Quarterstaff::defenseFactor(actors::Char* owner) {
	(void)owner;
	return 2;  // 2 extra defence
}

// Java (:78-94): public static class DefensiveStance extends FlavourBuff.
// Defined here, before duelistAbility(), so Buff::prolong<DefensiveStance>
// sees the complete type (the Sickle::HarvestBleedTracker precedent); the
// method bodies keep their Java position below.
class Quarterstaff::DefensiveStance : public actors::buffs::FlavourBuff {
public:
	DefensiveStance();

	int32_t icon() override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:54-62).
void Quarterstaff::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)target;
	beforeAbilityUsed(hero, nullptr);
	// 1 turn less as using the ability is instant
	actors::buffs::Buff::prolong<DefensiveStance>(
		hero->shared_from_this(), kDefensiveStanceName,
		3.0f + static_cast<float>(buffedLvl()));
	if (hero->sprite != nullptr) {
		hero->sprite->operate(hero->pos);
	}
	hero->next();
	afterAbilityUsed(hero);
}

// Java (:64-71).
spd::String Quarterstaff::abilityInfo() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               4 + buffedLvl());
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc", 4);
}

// Java (:73-76): Integer.toString(4+level).
spd::String Quarterstaff::upgradeAbilityStat(int32_t level) {
	return spd::String(std::to_string(4 + level));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Quarterstaff::javaClassName() const {
	return kName;
}

const messages::MessageClass* Quarterstaff::staticMessageClass() {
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
	static const messages::MessageClass kQuarterstaffClass{
		kName, &kMeleeWeaponClass};
	return &kQuarterstaffClass;
}

const messages::MessageClass* Quarterstaff::messageClass() const {
	return staticMessageClass();
}

bool Quarterstaff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Quarterstaff$DefensiveStance (:78-94) method bodies. The class definition
// sits above, before duelistAbility().
// ---------------------------------------------------------------------------

Quarterstaff::DefensiveStance::DefensiveStance() {
	announced = true;
	type = buffType::POSITIVE;
}

// Java: @Override public int icon() -- BuffIndicator.DUEL_EVASIVE.
int32_t Quarterstaff::DefensiveStance::icon() {
	return ui::BuffIndicator::DUEL_EVASIVE;
}

// Java: @Override public float iconFadePercent().
float Quarterstaff::DefensiveStance::iconFadePercent() {
	return std::max(0.0f, (4.0f - visualcooldown()) / 4.0f);
}

const char* Quarterstaff::DefensiveStance::javaClassName() const {
	return kDefensiveStanceName;
}

bool Quarterstaff::DefensiveStance::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kDefensiveStanceName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Quarterstaff::DefensiveStance::messageClass()
	const {
	static const messages::MessageClass kChain{
		kDefensiveStanceName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Quarterstaff",
	Quarterstaff);
const bool kDefensiveStanceRegistered = SPD_REGISTER_CLASS(
	kDefensiveStanceName, Quarterstaff::DefensiveStance);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
