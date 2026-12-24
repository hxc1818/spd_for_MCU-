// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Sickle (SPN v4.0.3), implementation. Sickle.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sickle.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/AttackIndicator.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sickle";
// Java's Sickle.HarvestBleedTracker.class lookup name.
const char* const kHarvestBleedTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sickle$HarvestBleedTracker";

// Java array read Dungeon.level.heroFOV[target]: report the exception instead
// of reading out of bounds (the Sai.cpp helper).
bool heroFovAt(int32_t pos) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Sickle::harvestAbility: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Sickle.java:90)");
	}
	if (pos < 0 || static_cast<size_t>(pos) >= Dungeon::level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Sickle::harvestAbility: heroFOV[%d] is out of range (length %d)",
			pos, static_cast<int>(Dungeon::level->heroFOV.size()));
	}
	return Dungeon::level->heroFOV[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java (:41-48). image_ and hitSound are unported asset ids (see Sickle.h).
Sickle::Sickle() {
	image_ = sprites::ItemSpriteSheet::SICKLE;
	hitSoundPitch = 1.0f;
	tier = 2;
	ACC = 0.68f;  // 32% penalty to accuracy
}

// Java (:50-54): 20 base, up from 15; scaling unchanged.
int Sickle::max(int32_t lvl) {
	return spd::Math::round(6.67f * (tier + 1)) + lvl * (tier + 1);
}

// Java (:56-59). The key resolves to meleeweapon.prompt through the chain.
spd::String Sickle::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:61-66).
void Sickle::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// replaces damage with 15+2.5*lvl bleed, roughly 138% avg base dmg,
	// 125% avg scaling
	const int bleedAmt =
		augment.damageFactor(spd::Math::round(15.0f + 2.5f * buffedLvl()));
	Sickle::harvestAbility(hero, target, 0.0f, bleedAmt, *this);
}

// Java (:68-76).
spd::String Sickle::abilityInfo() {
	const int bleedAmt =
		levelKnown ? spd::Math::round(15.0f + 2.5f * buffedLvl()) : 15;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(bleedAmt));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               bleedAmt);
}

// Java (:78-81).
spd::String Sickle::upgradeAbilityStat(int32_t level) {
	return spd::String(std::to_string(
		augment.damageFactor(spd::Math::round(15.0f + 2.5f * level))));
}

// ---------------------------------------------------------------------------
// Sickle$HarvestBleedTracker (:125). Defined before harvestAbility() so the
// Buff::affect instantiation below sees the complete class.
// ---------------------------------------------------------------------------

class Sickle::HarvestBleedTracker : public actors::buffs::FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:83-123). Java's `if (target == null) return;` has no C++ equivalent:
// the port's target is a plain int with no null value, so every call is a
// selected target. The sprite-attack callback body runs inline (no sprite in
// the headless port; the Sai::comboStrikeAbility precedent).
void Sickle::harvestAbility(actors::hero::Hero* hero, int32_t target,
                            float bleedMulti, int bleedBoost,
                            MeleeWeapon& wep) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Sickle::harvestAbility: hero is null (Java NPE'd at "
			"hero.isCharmedBy, Sickle.java:90)");
	}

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
			"Sickle::harvestAbility: the weapon (%s) has no shared owner; "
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

	wep.beforeAbilityUsed(hero, enemy);
	ui::AttackIndicator::target(enemy);

	if (hero->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Sickle::harvestAbility: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			hero->javaClassName());
	}
	actors::buffs::Buff::affect<HarvestBleedTracker>(
		hero->shared_from_this(), kHarvestBleedTrackerName, 0.0f);
	if (hero->attack(enemy, bleedMulti, static_cast<float>(bleedBoost),
	                 static_cast<float>(actors::Char::INFINITE_ACCURACY))) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::HIT_STRONG);
	}

	actors::buffs::Invisibility::dispel();
	hero->spendAndNext(hero->attackDelay());
	if (!enemy->isAlive()) {
		MeleeWeapon::onAbilityKill(hero, enemy);
	}
	wep.afterAbilityUsed(hero);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Sickle::javaClassName() const {
	return kName;
}

const messages::MessageClass* Sickle::staticMessageClass() {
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
	static const messages::MessageClass kSickleClass{kName,
	                                                 &kMeleeWeaponClass};
	return &kSickleClass;
}

const messages::MessageClass* Sickle::messageClass() const {
	return staticMessageClass();
}

bool Sickle::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Sickle$HarvestBleedTracker (:125).
// ---------------------------------------------------------------------------

const char* Sickle::HarvestBleedTracker::javaClassName() const {
	return kHarvestBleedTrackerName;
}

bool Sickle::HarvestBleedTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kHarvestBleedTrackerName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Sickle::HarvestBleedTracker::messageClass()
	const {
	static const messages::MessageClass kChain{
		kHarvestBleedTrackerName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sickle",
	Sickle);
const bool kHarvestBleedTrackerRegistered = SPD_REGISTER_CLASS(
	kHarvestBleedTrackerName, Sickle::HarvestBleedTracker);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
