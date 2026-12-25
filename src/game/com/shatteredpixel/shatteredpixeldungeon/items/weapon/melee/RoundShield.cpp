// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.RoundShield (SPN v4.0.3), implementation. RoundShield.h owns the
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RoundShield.h"

#include <algorithm>
#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.RoundShield";
// Java's RoundShield.GuardTracker.class lookup name.
const char* const kGuardTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"RoundShield$GuardTracker";

}  // namespace

// Java (:38-44). image_ and hitSound are unported asset ids (see
// RoundShield.h).
RoundShield::RoundShield() {
	image_ = sprites::ItemSpriteSheet::ROUND_SHIELD;
	hitSoundPitch = 1.0f;
	tier = 3;
}

// Java (:46-50): 12 base, down from 20; +2 per level, down from +4.
int RoundShield::max(int32_t lvl) {
	return spd::Math::round(3.0f * (tier + 1)) + lvl * (tier - 1);
}

// Java (:52-55).
int RoundShield::defenseFactor(actors::Char* owner) {
	(void)owner;
	return DRMax();
}

// Java (:57-59).
int RoundShield::DRMax() {
	return DRMax(buffedLvl());
}

// Java (:61-64): 4 extra defence, plus 1 per level.
int RoundShield::DRMax(int32_t lvl) {
	return 4 + lvl;
}

// Java (:66-72).
spd::String RoundShield::statsInfo() {
	if (isIdentified()) {
		return messages::Messages::get(messageClass(), "stats_desc",
		                               4 + buffedLvl());
	}
	return messages::Messages::get(messageClass(), "typical_stats_desc", 4);
}

// Java (:74-77).
void RoundShield::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)target;
	RoundShield::guardAbility(hero, 5 + buffedLvl(), *this);
}

// Java (:79-86).
spd::String RoundShield::abilityInfo() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               5 + buffedLvl());
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc", 5);
}

// Java (:88-91): Integer.toString(5 + level).
spd::String RoundShield::upgradeAbilityStat(int32_t level) {
	return spd::String(std::to_string(5 + level));
}

// Java (:101-143): public static class GuardTracker extends FlavourBuff.
// Defined here, before guardAbility(), so Buff::prolong<GuardTracker> sees the
// complete type (the Sickle::HarvestBleedTracker precedent); the method bodies
// keep their Java position below.
class RoundShield::GuardTracker : public actors::buffs::FlavourBuff {
public:
	GuardTracker();

	int32_t icon() override;
	float iconFadePercent() override;

	void storeInBundle(Bundle& bundle) const override;
	void restoreFromBundle(Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java: public boolean hasBlocked = false; (:109)
	bool hasBlocked = false;
};

// Java (:93-99).
void RoundShield::guardAbility(actors::hero::Hero* hero, int32_t duration,
                               MeleeWeapon& wep) {
	wep.beforeAbilityUsed(hero, nullptr);
	actors::buffs::Buff::prolong<GuardTracker>(
		hero->shared_from_this(), kGuardTrackerName,
		static_cast<float>(duration))
		->hasBlocked = false;
	if (hero->sprite != nullptr) {
		hero->sprite->operate(hero->pos);
	}
	hero->spendAndNext(actors::Actor::TICK);
	wep.afterAbilityUsed(hero);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* RoundShield::javaClassName() const {
	return kName;
}

const messages::MessageClass* RoundShield::staticMessageClass() {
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
	static const messages::MessageClass kRoundShieldClass{
		kName, &kMeleeWeaponClass};
	return &kRoundShieldClass;
}

const messages::MessageClass* RoundShield::messageClass() const {
	return staticMessageClass();
}

bool RoundShield::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// RoundShield$GuardTracker (:101-143) method bodies. The class definition
// sits above, before guardAbility().
// ---------------------------------------------------------------------------

RoundShield::GuardTracker::GuardTracker() {
	announced = true;
	type = buffType::POSITIVE;
}

// Java: @Override public int icon() -- BuffIndicator.DUEL_GUARD.
int32_t RoundShield::GuardTracker::icon() {
	return ui::BuffIndicator::DUEL_GUARD;
}

// Java: @Override public float iconFadePercent().
float RoundShield::GuardTracker::iconFadePercent() {
	return std::max(0.0f, (5.0f - visualcooldown()) / 5.0f);
}

// Java: private static final String BLOCKED = "blocked";
void RoundShield::GuardTracker::storeInBundle(Bundle& bundle) const {
	FlavourBuff::storeInBundle(bundle);
	bundle.putBool("blocked", hasBlocked);
}

void RoundShield::GuardTracker::restoreFromBundle(Bundle& bundle) {
	FlavourBuff::restoreFromBundle(bundle);
	hasBlocked = bundle.getBoolean("blocked");
}

const char* RoundShield::GuardTracker::javaClassName() const {
	return kGuardTrackerName;
}

bool RoundShield::GuardTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kGuardTrackerName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* RoundShield::GuardTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kGuardTrackerName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java Hero.defenseVerb (:628-633), the RoundShield half:
//   buff(GuardTracker.class).hasBlocked = true;
//   BuffIndicator.refreshHero();
//   Sample.INSTANCE.play(Assets.Sounds.HIT_PARRY, 1, Random.Float(0.96f, 1.05f));
//   return Messages.get(GuardTracker.class, "guarded");
spd::String RoundShield::guardDefenseVerb(actors::buffs::Buff& guard) {
	GuardTracker* const tracker = static_cast<GuardTracker*>(&guard);
	tracker->hasBlocked = true;
	ui::BuffIndicator::refreshHero();
	watabou::noosa::Sample::instance().play(
		Assets::Sounds::HIT_PARRY, 1.0f,
		watabou::utils::Random::Float(0.96f, 1.05f));
	return messages::Messages::get(tracker->messageClass(), "guarded");
}

void RoundShield::dispelGuard(actors::buffs::Buff& guard) {
	GuardTracker* const tracker = static_cast<GuardTracker*>(&guard);
	if (tracker->hasBlocked) {
		tracker->detach();
	}
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.RoundShield",
	RoundShield);
const bool kGuardTrackerRegistered = SPD_REGISTER_CLASS(
	kGuardTrackerName, RoundShield::GuardTracker);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
