// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Sword (SPN v4.0.3), implementation. Sword.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sword.h"

#include <algorithm>
#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/AttackIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"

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

// Java reads Dungeon.level.heroFOV[target] unchecked. Report the exception
// instead of reading out of bounds (the Sai.cpp helper).
bool heroFovAt(int32_t pos) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Sword::cleaveAbility: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Sword.java:92)");
	}
	if (pos < 0 || static_cast<size_t>(pos) >= Dungeon::level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Sword::cleaveAbility: heroFOV[%d] is out of range (length %d)",
			pos, static_cast<int>(Dungeon::level->heroFOV.size()));
	}
	return Dungeon::level->heroFOV[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java (:42-48). image_ and hitSound are unported asset ids (see Sword.h).
Sword::Sword() {
	image_ = sprites::ItemSpriteSheet::SWORD;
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

// Java (:135-149): public static class CleaveTracker extends FlavourBuff.
// Defined here, before cleaveAbility(), so Buff::prolong<CleaveTracker> sees
// the complete type (the Sickle::HarvestBleedTracker precedent); the method
// bodies keep their Java position below.
class Sword::CleaveTracker : public actors::buffs::FlavourBuff {
public:
	CleaveTracker();

	int32_t icon() override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:86-133).
void Sword::cleaveAbility(actors::hero::Hero* hero, int32_t target,
                          float dmgMulti, int dmgBoost, MeleeWeapon& wep) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Sword::cleaveAbility: hero is null (Java NPE'd at "
			"hero.isCharmedBy, Sword.java:92)");
	}
	// Java's `if (target == null) return;` has no C++ equivalent: target is a
	// plain int with no null value, so every call is a selected target.

	actors::Char* const enemy = actors::Actor::findChar(target);
	if (enemy == nullptr || enemy == hero || hero->isCharmedBy(*enemy) ||
	    !heroFovAt(target)) {
		utils::GLog::w(
			messages::Messages::get(wep.messageClass(), "ability_no_target"));
		return;
	}

	// Java: hero.belongings.abilityWeapon = wep; ... = null;
	if (wep.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Sword::cleaveAbility: the weapon (%s) has no shared owner; "
			"Java's reference always existed, construct it with spd::makeRef",
			wep.javaClassName());
	}
	hero->belongings.abilityWeapon = spd::Ref<items::KindOfWeapon>(
		wep.shared_from_this(), static_cast<items::KindOfWeapon*>(&wep));
	if (!hero->canAttack(enemy)) {
		utils::GLog::w(messages::Messages::get(wep.messageClass(),
		                                      "ability_target_range"));
		hero->belongings.abilityWeapon = nullptr;
		return;
	}
	hero->belongings.abilityWeapon = nullptr;

	// Java's hero.sprite.attack(enemy.pos, Callback) callback body runs
	// inline (no sprite in the headless port; the Sickle::harvestAbility
	// precedent).
	wep.beforeAbilityUsed(hero, enemy);
	ui::AttackIndicator::target(enemy);
	if (hero->attack(enemy, dmgMulti, static_cast<float>(dmgBoost),
	                 static_cast<float>(actors::Char::INFINITE_ACCURACY))) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::HIT_STRONG);
	}

	actors::buffs::Invisibility::dispel();

	if (!enemy->isAlive()) {
		hero->next();
		MeleeWeapon::onAbilityKill(hero, enemy);
		if (hero->buff(kCleaveTrackerName) != nullptr) {
			hero->buff(kCleaveTrackerName)->detach();
		} else {
			// 1 less as attack was instant
			actors::buffs::Buff::prolong<CleaveTracker>(
				hero->shared_from_this(), kCleaveTrackerName, 4.0f);
		}
	} else {
		hero->spendAndNext(hero->attackDelay());
		if (hero->buff(kCleaveTrackerName) != nullptr) {
			hero->buff(kCleaveTrackerName)->detach();
		}
	}
	wep.afterAbilityUsed(hero);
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
// Sword$CleaveTracker (:135-149) method bodies. The class definition sits
// above, before cleaveAbility(), so Buff::prolong sees the complete type.
// ---------------------------------------------------------------------------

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
