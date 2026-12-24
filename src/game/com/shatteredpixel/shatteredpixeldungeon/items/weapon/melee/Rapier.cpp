// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Rapier (SPN v4.0.3), implementation. Rapier.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Rapier.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Door.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/AttackIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PathFinder.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Rapier";
// MeleeWeapon$Charger (the Duelist's weapon-charge buff).
const char* const kChargerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"MeleeWeapon$Charger";

// Java reads Dungeon.level.heroFOV[pos] unchecked. Report the exception
// instead of reading out of bounds (the Sword.cpp helper).
bool heroFovAt(int32_t pos) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Rapier::lungeAbility: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Rapier.java:99)");
	}
	if (pos < 0 || static_cast<size_t>(pos) >= Dungeon::level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Rapier::lungeAbility: heroFOV[%d] is out of range (length %d)",
			pos, static_cast<int>(Dungeon::level->heroFOV.size()));
	}
	return Dungeon::level->heroFOV[static_cast<size_t>(pos)] != 0;
}

// The shared reference Java passed around freely. Char is Ref-owned; an
// unmanaged char refuses loudly rather than fabricate a dangling reference.
spd::Ref<actors::Char> refOf(actors::Char& c) {
	if (c.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Rapier::lungeAbility: an unmanaged Char (%s) cannot be passed "
			"where Java passed the hero reference; construct it with "
			"spd::makeRef",
			c.javaClassName());
	}
	return c.shared_from_this();
}

}  // namespace

// Java (:44-52). image_ and hitSound are unported asset ids (see Rapier.h).
Rapier::Rapier() {
	image_ = sprites::ItemSpriteSheet::RAPIER;
	hitSoundPitch = 1.3f;
	tier = 1;
	DLY = 1.0f;  // Java never assigns DLY: it stays Weapon's default of 1.
	bones = false;
}

// Java (:54-58): 4*(tier+1) base, lvl*(tier+1) scaling.
int Rapier::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:60-63).
int Rapier::defenseFactor(actors::Char* owner) {
	(void)owner;
	return 1;
}

// Java (:65-68). The key resolves to meleeweapon.prompt through the chain.
spd::String Rapier::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:70-75).
void Rapier::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	// +(5+1.5*lvl) damage, roughly +111% base damage, +100% scaling.
	const int dmgBoost =
		augment.damageFactor(5 + spd::Math::round(1.5f * buffedLvl()));
	lungeAbility(hero, target, 1.0f, dmgBoost, *this);
}

// Java (:77-85).
spd::String Rapier::abilityInfo() {
	const int dmgBoost =
		levelKnown ? 5 + spd::Math::round(1.5f * buffedLvl()) : 5;
	if (levelKnown) {
		return messages::Messages::get(
			messageClass(), "ability_desc",
			augment.damageFactor(min() + dmgBoost),
			augment.damageFactor(max() + dmgBoost));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                                min(0) + dmgBoost, max(0) + dmgBoost);
}

// Java (:87-90).
spd::String Rapier::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 5 + spd::Math::round(1.5f * level);
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// Java (:92-177).
void Rapier::lungeAbility(actors::hero::Hero* hero, int32_t target,
                          float dmgMulti, int32_t dmgBoost,
                          MeleeWeapon& wep) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Rapier::lungeAbility: hero is null (Java NPE'd at "
			"hero.isCharmedBy, Rapier.java:100)");
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Rapier::lungeAbility: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Rapier.java:99)");
	}
	levels::Level& level = *Dungeon::level;

	// Java's `target == null` check: the port's int has no null value, every
	// call is a selected target.

	actors::Char* const enemy = actors::Actor::findChar(target);
	// Duelist can lunge out of her FOV, but this wastes the ability instead
	// of cancelling if there is no target.
	if (heroFovAt(target)) {
		if (enemy == nullptr || enemy == hero || hero->isCharmedBy(*enemy)) {
			utils::GLog::w(
				messages::Messages::get(wep.messageClass(),
				                        "ability_no_target"));
			return;
		}
	}

	if (hero->rooted || level.distance(hero->pos, target) < 2 ||
	    level.distance(hero->pos, target) - 1 > wep.reachFactor(hero)) {
		utils::GLog::w(
			messages::Messages::get(wep.messageClass(),
			                        "ability_target_range"));
		if (hero->rooted) {
			scenes::PixelScene::shake(1.0f, 1.0f);
		}
		return;
	}

	int lungeCell = -1;
	for (const int32_t i : com::watabou::utils::PathFinder::NEIGHBOURS8) {
		if (level.distance(hero->pos + i, target) <= wep.reachFactor(hero) &&
		    actors::Actor::findChar(hero->pos + i) == nullptr &&
		    (level.passable[static_cast<size_t>(hero->pos + i)] ||
		     (level.avoid[static_cast<size_t>(hero->pos + i)] &&
		      hero->flying))) {
			if (lungeCell == -1 ||
			    level.trueDistance(hero->pos + i, target) <
			        level.trueDistance(lungeCell, target)) {
				lungeCell = hero->pos + i;
			}
		}
	}

	if (lungeCell == -1) {
		utils::GLog::w(
			messages::Messages::get(wep.messageClass(),
			                        "ability_target_range"));
		return;
	}

	const int dest = lungeCell;

	hero->busy();
	watabou::noosa::Sample::instance().play(Assets::Sounds::MISS);
	// Java's hero.sprite.jump(hero.pos, dest, 0, 0.1f, Callback) callback
	// body runs inline (no sprite in the headless port; the
	// Sword::cleaveAbility precedent).
	if (level.map[static_cast<size_t>(hero->pos)] ==
	    levels::Terrain::OPEN_DOOR) {
		levels::features::Door::leave(hero->pos);
	}
	hero->pos = dest;
	level.occupyCell(*hero);
	Dungeon::observe();

	// Set this early so we can check canAttack.
	if (wep.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Rapier::lungeAbility: the weapon (%s) has no shared owner; "
			"Java's reference always existed, construct it with spd::makeRef",
			wep.javaClassName());
	}
	hero->belongings.abilityWeapon = spd::Ref<items::KindOfWeapon>(
		wep.shared_from_this(), static_cast<items::KindOfWeapon*>(&wep));

	if (enemy != nullptr && hero->canAttack(enemy)) {
		// Java's hero.sprite.attack(enemy.pos, Callback) callback body runs
		// inline.
		wep.beforeAbilityUsed(hero, enemy);
		ui::AttackIndicator::target(enemy);
		if (hero->attack(enemy, dmgMulti, static_cast<float>(dmgBoost),
		                 static_cast<float>(actors::Char::INFINITE_ACCURACY))) {
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::HIT_STRONG);
			if (!enemy->isAlive()) {
				wep.onAbilityKill(hero, enemy);
			}
		}
		actors::buffs::Invisibility::dispel();
		hero->spendAndNext(hero->attackDelay());
		wep.afterAbilityUsed(hero);
	} else {
		// Spends charge but otherwise does not count as an ability use.
		const spd::Ref<MeleeWeapon::Charger> charger =
			actors::buffs::Buff::affect<MeleeWeapon::Charger>(
				refOf(*hero), kChargerName);
		charger->partialCharge -= 1.0f;
		while (charger->partialCharge < 0 && charger->charges > 0) {
			charger->charges--;
			charger->partialCharge++;
		}
		hero->belongings.abilityWeapon = nullptr;
		updateQuickslot();
		utils::GLog::w(messages::Messages::get(
			Rapier::staticMessageClass(), "ability_no_target"));
		hero->spendAndNext(1.0f / hero->speed());
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Rapier::javaClassName() const {
	return kName;
}

const messages::MessageClass* Rapier::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		&kItemClass};
	static const messages::MessageClass kKindOfWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon",
		&kEquipableItemClass};
	static const messages::MessageClass kWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon",
		&kKindOfWeaponClass};
	static const messages::MessageClass kMeleeWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		"MeleeWeapon",
		&kWeaponClass};
	static const messages::MessageClass kRapierClass{
		kName, &kMeleeWeaponClass};
	return &kRapierClass;
}

const messages::MessageClass* Rapier::messageClass() const {
	return staticMessageClass();
}

bool Rapier::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Rapier",
	Rapier);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
