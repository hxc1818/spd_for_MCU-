// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Sai (SPN v4.0.3), implementation. Sai.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sai.h"

#include <cstddef>
#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sai";
const char* const kComboStrikeTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sai$ComboStrikeTracker";
// The duelist weapons ComboStrikeTracker::icon() recognises (Sai.java:146-151).
const char* const kGlovesName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Gloves";
const char* const kGauntletName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Gauntlet";
const char* const kCorruptionName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";
const char* const kComboName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Combo";

// Java's private save keys (:200-201). RECENT_HITS is a public member.
const char* const TIME = "combo_time";
const char* const INITIAL_TIME = "initial_time";

// Java array read Dungeon.level.heroFOV[target]: report the exception instead
// of reading out of bounds.
bool heroFovAt(int32_t pos) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Sai::comboStrikeAbility: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Sai.java:91)");
	}
	if (pos < 0 || static_cast<size_t>(pos) >= Dungeon::level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Sai::comboStrikeAbility: heroFOV[%d] is out of range (length %d)",
			pos, static_cast<int>(Dungeon::level->heroFOV.size()));
	}
	return Dungeon::level->heroFOV[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java (:44-51). image_ and hitSound are unported asset ids (see Sai.h).
Sai::Sai() {
	image_ = sprites::ItemSpriteSheet::SAI;
	hitSoundPitch = 1.3f;
	tier = 3;
	DLY = 0.5f;  // 2x speed
}

// Java (:53-57): 10 base, down from 20; +2 per level, down from +4.
int Sai::max(int32_t lvl) {
	return spd::Math::round(2.5f * (tier + 1)) +
	       lvl * spd::Math::round(0.5f * (tier + 1));
}

// Java (:59-62). The key resolves to meleeweapon.prompt through the chain.
spd::String Sai::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:64-69).
void Sai::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(4+lvl) damage, roughly +60% base damage, +67% scaling
	const int dmgBoost = augment.damageFactor(4 + buffedLvl());
	Sai::comboStrikeAbility(hero, target, 0.0f, dmgBoost, *this);
}

// Java (:71-79).
spd::String Sai::abilityInfo() {
	const int dmgBoost = levelKnown ? 4 + buffedLvl() : 4;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               augment.damageFactor(dmgBoost));
}

// Java (:81-83).
spd::String Sai::upgradeAbilityStat(int32_t level) {
	return spd::String("+" + std::to_string(augment.damageFactor(4 + level)));
}

// Java (:85-131). Java's `if (target == null) return;` has no C++ equivalent:
// the port's target is a plain int with no null value, so every call is a
// selected target. The sprite-attack callback body runs inline (no sprite in
// the headless port; the Combo::doAttack reduction).
void Sai::comboStrikeAbility(actors::hero::Hero* hero, int32_t target,
                             float multiPerHit, int boostPerHit,
                             MeleeWeapon& wep) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Sai::comboStrikeAbility: hero is null (Java NPE'd at "
			"hero.isCharmedBy, Sai.java:91)");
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
			"Sai::comboStrikeAbility: the weapon (%s) has no shared owner; "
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

	int32_t recentHits = 0;
	spd::Ref<actors::buffs::Buff> buff = hero->buff(kComboStrikeTrackerName);
	if (buff != nullptr) {
		recentHits = static_cast<ComboStrikeTracker*>(buff.get())->hits;
		buff->detach();
	}

	const bool hit = hero->attack(
		enemy, 1.0f + multiPerHit * static_cast<float>(recentHits),
		static_cast<float>(boostPerHit * recentHits),
		static_cast<float>(actors::Char::INFINITE_ACCURACY));
	if (hit && !enemy->isAlive()) {
		MeleeWeapon::onAbilityKill(hero, enemy);
	}

	actors::buffs::Invisibility::dispel();
	hero->spendAndNext(hero->attackDelay());
	if (recentHits >= 2 && hit) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::HIT_STRONG);
	}
	wep.afterAbilityUsed(hero);
}

// ---------------------------------------------------------------------------
// ComboStrikeTracker (:133-219).
// ---------------------------------------------------------------------------

// Java's instance initializer (:135-137).
Sai::ComboStrikeTracker::ComboStrikeTracker() {
	type = buffType::POSITIVE;
}

// Java (:144-156).
int32_t Sai::ComboStrikeTracker::icon() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Sai$ComboStrikeTracker::icon: Dungeon.hero is null (Java NPE'd "
			"at Dungeon.hero.belongings, Sai.java:146)");
	}
	const auto isDuelistWeapon = [](const spd::Ref<items::KindOfWeapon>& w) {
		return w != nullptr &&
		       (w->isInstanceOf(kGlovesName) || w->isInstanceOf(kName) ||
		        w->isInstanceOf(kGauntletName));
	};
	if (isDuelistWeapon(Dungeon::hero->belongings.weapon()) ||
	    isDuelistWeapon(Dungeon::hero->belongings.secondWep())) {
		return ui::BuffIndicator::DUEL_COMBO;
	}
	return ui::BuffIndicator::NONE;
}

// Java (:158-166).
bool Sai::ComboStrikeTracker::act() {
	comboTime -= TICK;
	spend(TICK);
	if (comboTime <= 0.0f) {
		detach();
	}
	return true;
}

// Java (:168-183).
void Sai::ComboStrikeTracker::addHit(actors::Char& enemy) {
	hits++;
	if (comboTime <= 5.0f) {
		comboTime = 5.0f;
		initialTime = 5.0f;
	}

	if (!enemy.isAlive() ||
	    (enemy.buff(kCorruptionName) != nullptr && enemy.HP == enemy.HT)) {
		comboTime = 15.0f;
		initialTime = 15.0f;
	}

	if (hits >= 2 && icon() != ui::BuffIndicator::NONE) {
		// Java: Messages.get(Combo.class, "combo", hits) -- the Combo chain
		// is Combo -> Buff -> Actor -> Object; Combo has no static MessageClass
		// accessor in the port, so the head is linked onto Buff's chain here
		// (Buff::messageClass() is a base call on this).
		const messages::MessageClass kCombo{
			kComboName, actors::buffs::Buff::messageClass()};
		utils::GLog::p(messages::Messages::get(&kCombo, "combo", hits));
	}
}

// Java (:185-192).
float Sai::ComboStrikeTracker::iconFadePercent() {
	return spd::Math::max(0.0f, (initialTime - comboTime) / initialTime);
}

spd::String Sai::ComboStrikeTracker::iconTextDisplay() {
	return spd::String(std::to_string(spd::Math::toInt(comboTime)));
}

// Java (:195-198).
spd::String Sai::ComboStrikeTracker::desc() {
	return messages::Messages::get(messageClass(), "desc", hits,
	                               dispTurns(comboTime));
}

// Java (:204-210).
void Sai::ComboStrikeTracker::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putFloat(TIME, comboTime);
	bundle.putFloat(INITIAL_TIME, initialTime);
	bundle.putInt(RECENT_HITS, hits);
}

// Java (:212-218). The float keys are read back with getInt -- Java's own
// truncating quirk, reproduced exactly.
void Sai::ComboStrikeTracker::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	comboTime = static_cast<float>(bundle.getInt(TIME));
	initialTime = static_cast<float>(bundle.getInt(INITIAL_TIME));
	hits = bundle.getInt(RECENT_HITS);
}

const char* Sai::ComboStrikeTracker::javaClassName() const {
	return kComboStrikeTrackerName;
}

bool Sai::ComboStrikeTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kComboStrikeTrackerName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Sai::ComboStrikeTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kComboStrikeTrackerName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Sai::javaClassName() const {
	return kName;
}

const messages::MessageClass* Sai::staticMessageClass() {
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
	static const messages::MessageClass kSaiClass{kName, &kMeleeWeaponClass};
	return &kSaiClass;
}

const messages::MessageClass* Sai::messageClass() const {
	return staticMessageClass();
}

bool Sai::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sai", Sai);

const bool kRegisteredComboStrikeTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sai$ComboStrikeTracker",
	Sai::ComboStrikeTracker);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
