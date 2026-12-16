// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Sword (SPN v4.0.3), implementation. Sword.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sword.h"

#include <algorithm>
#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sword";

// The JVM binary name Java's Sword.CleaveTracker.class lookup resolves to;
// Char::buff's exact-class name test and the nested class's own identity use
// the same spelling.
const char* const kCleaveTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sword$CleaveTracker";

}  // namespace

// Java (:42-48). image_ and hitSound are unported asset ids (see Sword.h).
Sword::Sword() {
	hitSoundPitch = 1.0f;
	tier = 3;
}

// Java (:50-57).
int Sword::baseChargeUse(actors::hero::Hero* hero, actors::Char* target) {
	(void)target;
	if (hero != nullptr && hero->buff(kCleaveTrackerName) != nullptr) {
		return 0;
	}
	return 1;
}

// Java (:59-62). The key resolves to meleeweapon.prompt through the chain.
spd::String Sword::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:64-69).
void Sword::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(5+lvl) damage, roughly +45% base dmg, +40% scaling
	const int dmgBoost = augment.damageFactor(5 + buffedLvl());
	Sword::cleaveAbility(hero, target, 1.0f, dmgBoost, *this);
}

// Java (:71-79).
spd::String Sword::abilityInfo() {
	const int dmgBoost = levelKnown ? 5 + buffedLvl() : 5;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(min() + dmgBoost),
		                               augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:81-84).
spd::String Sword::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 5 + level;
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// Java (:86-133).
void Sword::cleaveAbility(actors::hero::Hero* hero, int32_t target,
                          float dmgMulti, int dmgBoost, MeleeWeapon& wep) {
	(void)hero;
	(void)target;
	(void)dmgMulti;
	(void)dmgBoost;
	(void)wep;
	unportedMethod("Sword::cleaveAbility",
	               "Hero, Actor, Dungeon, GLog, AttackIndicator, Callback, "
	               "Sample, Invisibility, CleaveTracker and MeleeWeapon::"
	               "beforeAbilityUsed/afterAbilityUsed/onAbilityKill");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Sword::javaClassName() const {
	return kName;
}

const messages::MessageClass* Sword::staticMessageClass() {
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
	static const messages::MessageClass kSwordClass{kName,
	                                                &kMeleeWeaponClass};
	return &kSwordClass;
}

const messages::MessageClass* Sword::messageClass() const {
	return staticMessageClass();
}

bool Sword::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Sword$CleaveTracker (:135-149).
// ---------------------------------------------------------------------------

class Sword::CleaveTracker : public actors::buffs::FlavourBuff {
public:
	CleaveTracker();

	int32_t icon() override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

Sword::CleaveTracker::CleaveTracker() {
	type = buffType::POSITIVE;

}

// Java: @Override public int icon() -- BuffIndicator.DUEL_CLEAVE.
int32_t Sword::CleaveTracker::icon() {
	return ui::BuffIndicator::DUEL_CLEAVE;
}

// Java: @Override public float iconFadePercent().
float Sword::CleaveTracker::iconFadePercent() {
	return std::max(0.0f, (5.0f - visualcooldown()) / 5.0f);
}

const char* Sword::CleaveTracker::javaClassName() const {
	return kCleaveTrackerName;
}

bool Sword::CleaveTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kCleaveTrackerName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Sword::CleaveTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kCleaveTrackerName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sword", Sword);
const bool kCleaveTrackerRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sword$CleaveTracker",
	Sword::CleaveTracker);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
