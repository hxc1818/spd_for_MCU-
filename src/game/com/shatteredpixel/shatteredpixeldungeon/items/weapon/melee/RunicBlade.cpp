// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.RunicBlade (SPN v4.0.3), implementation. RunicBlade.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RunicBlade.h"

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.RunicBlade";
// Java's RunicBlade.RunicSlashTracker.class lookup name.
const char* const kRunicSlashTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"RunicBlade$RunicSlashTracker";

// Java array read Dungeon.level.heroFOV[target]: report the exception instead
// of reading out of bounds (the Sai.cpp helper).
bool heroFovAt(int32_t pos) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"RunicBlade::duelistAbility: Dungeon.level is null (Java NPE'd "
			"at Dungeon.level.heroFOV, RunicBlade.java:70)");
	}
	if (pos < 0 || static_cast<size_t>(pos) >= Dungeon::level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"RunicBlade::duelistAbility: heroFOV[%d] is out of range "
			"(length %d)",
			pos, static_cast<int>(Dungeon::level->heroFOV.size()));
	}
	return Dungeon::level->heroFOV[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java (:41-47). image_ and hitSound are unported asset ids (see
// RunicBlade.h).
RunicBlade::RunicBlade() {
	image_ = sprites::ItemSpriteSheet::RUNIC_BLADE;
	hitSoundPitch = 1.0f;
	tier = 4;
}

// Java (:52-56): essentially a tier 4 weapon with tier 3 base max damage and
// tier 5 scaling -- 20 base, +6 per level.
int RunicBlade::max(int32_t lvl) {
	return 5 * (tier) +
	       spd::Math::round(static_cast<float>(lvl * (tier + 2)));
}

// Java (:58-61). The key resolves to meleeweapon.prompt through the chain.
spd::String RunicBlade::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:63-104). Java's target is an Integer that is null when nothing was
// selected; the port's target is a plain int, so every call is a selected
// target. The sprite-attack callback body runs inline (no sprite dependency in
// the headless port; the Sai::comboStrikeAbility precedent).
void RunicBlade::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	actors::Char* const enemy = actors::Actor::findChar(target);
	if (enemy == nullptr || enemy == hero || hero->isCharmedBy(*enemy) ||
	    !heroFovAt(target)) {
		utils::GLog::w(
			messages::Messages::get(messageClass(), "ability_no_target"));
		return;
	}

	// we apply here because of projecting
	if (hero->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"RunicBlade::duelistAbility: the hero has no shared owner, so "
			"Buff::affect cannot take a Ref<Char>");
	}
	const spd::Ref<RunicSlashTracker> tracker =
		actors::buffs::Buff::affect<RunicSlashTracker>(
			hero->shared_from_this(), kRunicSlashTrackerName);
	tracker->boost = 3.0f + 0.50f * static_cast<float>(buffedLvl());

	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"RunicBlade::duelistAbility: the weapon has no shared owner; "
			"Java's reference always existed, construct it with spd::makeRef");
	}
	hero->belongings.abilityWeapon = spd::Ref<items::KindOfWeapon>(
		shared_from_this(), static_cast<items::KindOfWeapon*>(this));
	if (!hero->canAttack(enemy)) {
		utils::GLog::w(messages::Messages::get(messageClass(),
		                                      "ability_target_range"));
		tracker->detach();
		hero->belongings.abilityWeapon = nullptr;
		return;
	}
	hero->belongings.abilityWeapon = nullptr;

	beforeAbilityUsed(hero, enemy);
	ui::AttackIndicator::target(enemy);
	if (hero->attack(enemy, 1.0f, 0.0f,
	                 static_cast<float>(actors::Char::INFINITE_ACCURACY))) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::HIT_STRONG);
		if (!enemy->isAlive()) {
			MeleeWeapon::onAbilityKill(hero, enemy);
		}
	}
	tracker->detach();
	actors::buffs::Invisibility::dispel();
	hero->spendAndNext(hero->attackDelay());
	afterAbilityUsed(hero);
}

// Java (:106-113).
spd::String RunicBlade::abilityInfo() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               300 + 50 * buffedLvl());
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               300);
}

// Java (:115-118).
spd::String RunicBlade::upgradeAbilityStat(int32_t level) {
	return spd::String("+" + std::to_string(300 + 50 * level) + "%");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* RunicBlade::javaClassName() const {
	return kName;
}

const messages::MessageClass* RunicBlade::staticMessageClass() {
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
	static const messages::MessageClass kRunicBladeClass{
		kName, &kMeleeWeaponClass};
	return &kRunicBladeClass;
}

const messages::MessageClass* RunicBlade::messageClass() const {
	return staticMessageClass();
}

bool RunicBlade::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// RunicBlade$RunicSlashTracker (:121-125).
// ---------------------------------------------------------------------------

const char* RunicBlade::RunicSlashTracker::javaClassName() const {
	return kRunicSlashTrackerName;
}

bool RunicBlade::RunicSlashTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kRunicSlashTrackerName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* RunicBlade::RunicSlashTracker::messageClass()
	const {
	static const messages::MessageClass kChain{
		kRunicSlashTrackerName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.RunicBlade",
	RunicBlade);
const bool kRunicSlashTrackerRegistered = SPD_REGISTER_CLASS(
	kRunicSlashTrackerName, RunicBlade::RunicSlashTracker);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
