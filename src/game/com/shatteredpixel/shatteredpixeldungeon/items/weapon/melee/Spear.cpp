// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Spear (SPN v4.0.3), implementation. Spear.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Spear.h"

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Pushing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Spear";

// Java reads Dungeon.level.heroFOV[target] unchecked. Report the exception
// instead of reading out of bounds (the Sai.cpp helper).
bool heroFovAt(int32_t pos) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Spear::spikeAbility: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Spear.java:91)");
	}
	if (pos < 0 || static_cast<size_t>(pos) >= Dungeon::level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Spear::spikeAbility: heroFOV[%d] is out of range (length %d)",
			pos, static_cast<int>(Dungeon::level->heroFOV.size()));
	}
	return Dungeon::level->heroFOV[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java (:42-50). image_ and hitSound are unported asset ids (see Spear.h).
Spear::Spear() {
	image_ = sprites::ItemSpriteSheet::SPEAR;
	hitSoundPitch = 0.9f;
	tier = 2;
	DLY = 1.5f;  // 0.67x speed
	RCH = 2;     // extra reach
}

// Java (:52-56): 20 base, up from 15; +4 per level, up from +3.
int Spear::max(int32_t lvl) {
	return spd::Math::round(6.67f * (tier + 1)) +
	       lvl * spd::Math::round(1.33f * (tier + 1));
}

// Java (:58-61). The key resolves to meleeweapon.prompt through the chain.
spd::String Spear::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:63-68).
void Spear::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(9+2*lvl) damage, roughly +83% base damage, +80% scaling
	const int dmgBoost =
		augment.damageFactor(9 + spd::Math::round(2.0f * buffedLvl()));
	Spear::spikeAbility(hero, target, 1.0f, dmgBoost, *this);
}

// Java (:70-78).
spd::String Spear::abilityInfo() {
	const int dmgBoost =
		levelKnown ? 9 + spd::Math::round(2.0f * buffedLvl()) : 9;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(min() + dmgBoost),
		                               augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:80-83).
spd::String Spear::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 9 + spd::Math::round(2.0f * level);
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// Java (:85-129).
void Spear::spikeAbility(actors::hero::Hero* hero, int32_t target,
                         float dmgMulti, int dmgBoost, MeleeWeapon& wep) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Spear::spikeAbility: hero is null (Java NPE'd at "
			"hero.isCharmedBy, Spear.java:91)");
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
			"Spear::spikeAbility: the weapon (%s) has no shared owner; "
			"Java's reference always existed, construct it with spd::makeRef",
			wep.javaClassName());
	}
	hero->belongings.abilityWeapon = spd::Ref<items::KindOfWeapon>(
		wep.shared_from_this(), static_cast<items::KindOfWeapon*>(&wep));
	if (!hero->canAttack(enemy) ||
	    Dungeon::level->adjacent(hero->pos, enemy->pos)) {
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
	const int oldPos = enemy->pos;
	// do not push if enemy has moved, or another push is active (e.g. elastic)
	if (hero->attack(enemy, dmgMulti, static_cast<float>(dmgBoost),
	                 static_cast<float>(actors::Char::INFINITE_ACCURACY))) {
		if (enemy->isAlive() && enemy->pos == oldPos &&
		    !effects::Pushing::pushingExistsForChar(*enemy)) {
			// trace a ballistica to our target (which will also extend past
			// them)
			const mechanics::Ballistica first(
				hero->pos, enemy->pos, mechanics::Ballistica::STOP_TARGET);
			if (!first.collisionPos.has_value()) {
				spd::throwJavaException(
					"NullPointerException",
					"Spear::spikeAbility: Ballistica.collisionPos is null");
			}
			// trim it to just be the part that goes past them
			const mechanics::Ballistica trajectory(
				*first.collisionPos, first.path.get(first.path.size() - 1),
				mechanics::Ballistica::PROJECTILE);
			// knock them back along that ballistica
			wands::WandOfBlastWave::throwChar(*enemy, trajectory, 1, true, false,
			                           hero);
		} else if (!enemy->isAlive()) {
			MeleeWeapon::onAbilityKill(hero, enemy);
		}
		watabou::noosa::Sample::instance().play(
			Assets::Sounds::HIT_STRONG);
	}
	actors::buffs::Invisibility::dispel();
	hero->spendAndNext(hero->attackDelay());
	wep.afterAbilityUsed(hero);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Spear::javaClassName() const {
	return kName;
}

const messages::MessageClass* Spear::staticMessageClass() {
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
	static const messages::MessageClass kSpearClass{kName,
	                                                &kMeleeWeaponClass};
	return &kSpearClass;
}

const messages::MessageClass* Spear::messageClass() const {
	return staticMessageClass();
}

bool Spear::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Spear", Spear);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
