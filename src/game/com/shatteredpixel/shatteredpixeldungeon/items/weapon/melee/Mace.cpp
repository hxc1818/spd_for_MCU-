// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Mace (SPN v4.0.3), implementation. Mace.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Mace.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Daze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Mace";
const char* const kDazeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Daze";

// Java reads Dungeon.level.heroFOV[target] unchecked. Report the exception
// instead of reading out of bounds (the Sai.cpp helper).
bool heroFovAt(int32_t pos) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Mace::heavyBlowAbility: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Mace.java:92)");
	}
	if (pos < 0 || static_cast<size_t>(pos) >= Dungeon::level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Mace::heavyBlowAbility: heroFOV[%d] is out of range (length %d)",
			pos, static_cast<int>(Dungeon::level->heroFOV.size()));
	}
	return Dungeon::level->heroFOV[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java (:42-49). image_ and hitSound are unported asset ids (see Mace.h).
Mace::Mace() {
	image_ = sprites::ItemSpriteSheet::MACE;
	hitSoundPitch = 1.0f;
	tier = 3;
	ACC = 1.28f;  // 28% boost to accuracy
}

// Java (:51-55): 16 base, down from 20; scaling unchanged.
int Mace::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:57-60). The key resolves to meleeweapon.prompt through the chain.
spd::String Mace::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:62-67).
void Mace::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(5+1.5*lvl) damage, roughly +55% base dmg, +60% scaling
	const int dmgBoost =
		augment.damageFactor(5 + spd::Math::round(1.5f * buffedLvl()));
	Mace::heavyBlowAbility(hero, target, 1.0f, dmgBoost, *this);
}

// Java (:69-77).
spd::String Mace::abilityInfo() {
	const int dmgBoost =
		levelKnown ? 5 + spd::Math::round(1.5f * buffedLvl()) : 5;
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(min() + dmgBoost),
		                               augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:79-82).
spd::String Mace::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 5 + spd::Math::round(1.5f * level);
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// Java (:84-129).
void Mace::heavyBlowAbility(actors::hero::Hero* hero, int32_t target,
                            float dmgMulti, int dmgBoost,
                            MeleeWeapon& wep) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Mace::heavyBlowAbility: hero is null (Java NPE'd at "
			"hero.isCharmedBy, Mace.java:92)");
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
			"Mace::heavyBlowAbility: the weapon (%s) has no shared owner; "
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

	// no bonus damage if attack isn't a surprise
	actors::mobs::Mob* const mob = enemy->asMob();
	if (mob != nullptr && !mob->surprisedBy(hero)) {
		dmgMulti = spd::Math::min(1.0f, dmgMulti);
		dmgBoost = 0;
	}

	// Java's hero.sprite.attack(enemy.pos, Callback) callback body runs
	// inline (no sprite in the headless port; the Sickle::harvestAbility
	// precedent).
	wep.beforeAbilityUsed(hero, enemy);
	ui::AttackIndicator::target(enemy);

	if (hero->attack(enemy, dmgMulti, static_cast<float>(dmgBoost),
	                 static_cast<float>(actors::Char::INFINITE_ACCURACY))) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::HIT_STRONG);
		if (enemy->isAlive()) {
			if (enemy->weak_from_this().expired()) {
				spd::throwJavaException(
					"IllegalStateException",
					"Mace::heavyBlowAbility: %s has no shared owner, so "
					"Buff::affect cannot take a Ref<Char>",
					enemy->javaClassName());
			}
			actors::buffs::Buff::affect<actors::buffs::Daze>(
				enemy->shared_from_this(), kDazeName,
				actors::buffs::Daze::DURATION);
		} else {
			MeleeWeapon::onAbilityKill(hero, enemy);
		}
	}
	actors::buffs::Invisibility::dispel();
	hero->spendAndNext(hero->attackDelay());
	wep.afterAbilityUsed(hero);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Mace::javaClassName() const {
	return kName;
}

const messages::MessageClass* Mace::staticMessageClass() {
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
	static const messages::MessageClass kMaceClass{kName, &kMeleeWeaponClass};
	return &kMaceClass;
}

const messages::MessageClass* Mace::messageClass() const {
	return staticMessageClass();
}

bool Mace::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Mace", Mace);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
