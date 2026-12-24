// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Scimitar (SPN v4.0.3), implementation. Scimitar.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Scimitar.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Scimitar";
// Java's Scimitar.SwordDance.class lookup name.
const char* const kSwordDanceName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Scimitar$SwordDance";

}  // namespace

// Java (:34-41). image_ and hitSound are unported asset ids (see
// Scimitar.h).
Scimitar::Scimitar() {
	image_ = sprites::ItemSpriteSheet::SCIMITAR;
	hitSoundPitch = 1.2f;
	tier = 3;
	DLY = 0.8f;  // 1.25x speed
}

// Java (:43-47): 16 base, down from 20; scaling unchanged.
int Scimitar::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:73-89): public static class SwordDance extends FlavourBuff. Defined
// here, before duelistAbility(), so Buff::prolong<SwordDance> sees the
// complete type (the Sickle::HarvestBleedTracker precedent); the method
// bodies keep their Java position below.
class Scimitar::SwordDance : public actors::buffs::FlavourBuff {
public:
	SwordDance();

	int32_t icon() override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:49-57).
void Scimitar::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)target;
	beforeAbilityUsed(hero, nullptr);
	// 1 turn less as using the ability is instant
	actors::buffs::Buff::prolong<SwordDance>(
		hero->shared_from_this(), kSwordDanceName,
		3.0f + static_cast<float>(buffedLvl()));
	if (hero->sprite != nullptr) {
		hero->sprite->operate(hero->pos);
	}
	hero->next();
	afterAbilityUsed(hero);
}

// Java (:59-66).
spd::String Scimitar::abilityInfo() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               4 + buffedLvl());
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc", 4);
}

// Java (:68-71): Integer.toString(4+level).
spd::String Scimitar::upgradeAbilityStat(int32_t level) {
	return spd::String(std::to_string(4 + level));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Scimitar::javaClassName() const {
	return kName;
}

const messages::MessageClass* Scimitar::staticMessageClass() {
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
	static const messages::MessageClass kScimitarClass{kName,
	                                                   &kMeleeWeaponClass};
	return &kScimitarClass;
}

const messages::MessageClass* Scimitar::messageClass() const {
	return staticMessageClass();
}

bool Scimitar::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Scimitar$SwordDance (:73-89) method bodies. The class definition sits
// above, before duelistAbility().
// ---------------------------------------------------------------------------

Scimitar::SwordDance::SwordDance() {
	announced = true;
	type = buffType::POSITIVE;
}

// Java: @Override public int icon() -- BuffIndicator.DUEL_DANCE.
int32_t Scimitar::SwordDance::icon() {
	return ui::BuffIndicator::DUEL_DANCE;
}

// Java: @Override public float iconFadePercent().
float Scimitar::SwordDance::iconFadePercent() {
	return std::max(0.0f, (4.0f - visualcooldown()) / 4.0f);
}

const char* Scimitar::SwordDance::javaClassName() const {
	return kSwordDanceName;
}

bool Scimitar::SwordDance::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSwordDanceName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Scimitar::SwordDance::messageClass() const {
	static const messages::MessageClass kChain{
		kSwordDanceName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Scimitar",
	Scimitar);
const bool kSwordDanceRegistered = SPD_REGISTER_CLASS(
	kSwordDanceName, Scimitar::SwordDance);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
