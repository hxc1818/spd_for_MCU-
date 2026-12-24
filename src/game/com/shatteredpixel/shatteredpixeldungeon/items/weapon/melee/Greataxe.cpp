// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Greataxe (SPN v4.0.3), implementation. Greataxe.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Greataxe.h"

#include <cstring>
#include <string>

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Greataxe";

// Java reads Dungeon.level.heroFOV[target] unchecked. Report the exception
// instead of reading out of bounds (the Sword.cpp helper).
bool heroFovAt(int32_t pos) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Greataxe::duelistAbility: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Greataxe.java:79)");
	}
	if (pos < 0 ||
	    static_cast<size_t>(pos) >= Dungeon::level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Greataxe::duelistAbility: heroFOV[%d] is out of range (length "
			"%d)",
			pos, static_cast<int>(Dungeon::level->heroFOV.size()));
	}
	return Dungeon::level->heroFOV[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java (:39-45). image_ and hitSound are unported asset ids (see the header).
Greataxe::Greataxe() {
	image_ = sprites::ItemSpriteSheet::GREATAXE;
	hitSoundPitch = 1.0f;
	tier = 5;
}

// Java (:47-51): 5*(tier+4) base, lvl*(tier+1) scaling.
int Greataxe::max(int32_t lvl) {
	return 5 * (tier + 4) + lvl * (tier + 1);
}

// Java (:53-60): 20 base strength req, up from 18.
int Greataxe::STRReq(int32_t lvl) {
	int req = STRReq(tier + 1, lvl);
	if (masteryPotionBonus) {
		req -= 2;
	}
	return req;
}

// Java (:62-65). The key resolves to meleeweapon.prompt through the chain.
spd::String Greataxe::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:67-115).
void Greataxe::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Greataxe::duelistAbility: hero is null (Java NPE'd at hero.HP, "
			"Greataxe.java:69)");
	}
	if (static_cast<float>(hero->HP) / static_cast<float>(hero->HT) >= 0.5f) {
		utils::GLog::w(
			messages::Messages::get(messageClass(), "ability_cant_use"));
		return;
	}

	// Java's `if (target == null) return;` has no C++ equivalent: target is a
	// plain int with no null value, so every call is a selected target.

	actors::Char* const enemy = actors::Actor::findChar(target);
	if (enemy == nullptr || enemy == hero || hero->isCharmedBy(*enemy) ||
	    !heroFovAt(target)) {
		utils::GLog::w(
			messages::Messages::get(messageClass(), "ability_no_target"));
		return;
	}

	// Java: hero.belongings.abilityWeapon = this; ... = null;
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Greataxe::duelistAbility: the weapon (%s) has no shared owner; "
			"Java's reference always existed, construct it with spd::makeRef",
			javaClassName());
	}
	hero->belongings.abilityWeapon = spd::Ref<items::KindOfWeapon>(
		shared_from_this(), static_cast<items::KindOfWeapon*>(this));
	if (!hero->canAttack(enemy)) {
		utils::GLog::w(
			messages::Messages::get(messageClass(), "ability_target_range"));
		hero->belongings.abilityWeapon = nullptr;
		return;
	}
	hero->belongings.abilityWeapon = nullptr;

	// Java's hero.sprite.attack(enemy.pos, Callback) callback body runs
	// inline (no sprite in the headless port; the Sword::cleaveAbility
	// precedent).
	beforeAbilityUsed(hero, enemy);
	ui::AttackIndicator::target(enemy);

	// +(15+(2*lvl)) damage, roughly +60% base damage, +55% scaling.
	const int dmgBoost = augment.damageFactor(15 + 2 * buffedLvl());

	if (hero->attack(enemy, 1.0f, static_cast<float>(dmgBoost),
	                 static_cast<float>(actors::Char::INFINITE_ACCURACY))) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::HIT_STRONG);
	}

	actors::buffs::Invisibility::dispel();
	if (!enemy->isAlive()) {
		hero->next();
		MeleeWeapon::onAbilityKill(hero, enemy);
	} else {
		hero->spendAndNext(hero->attackDelay());
	}
	afterAbilityUsed(hero);
}

// Java (:117-125).
spd::String Greataxe::abilityInfo() {
	const int dmgBoost = levelKnown ? 15 + 2 * buffedLvl() : 15;
	if (levelKnown) {
		return messages::Messages::get(
			messageClass(), "ability_desc",
			augment.damageFactor(min() + dmgBoost),
			augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                                min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:127-130).
spd::String Greataxe::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 15 + 2 * level;
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Greataxe::javaClassName() const {
	return kName;
}

const messages::MessageClass* Greataxe::staticMessageClass() {
	static const messages::MessageClass kGreataxeClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kGreataxeClass;
}

const messages::MessageClass* Greataxe::messageClass() const {
	return staticMessageClass();
}

bool Greataxe::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Greataxe",
	Greataxe);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
