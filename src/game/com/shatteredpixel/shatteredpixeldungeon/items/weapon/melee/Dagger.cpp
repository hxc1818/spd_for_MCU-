// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Dagger (SPN v4.0.3), implementation. Dagger.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/BArray.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kInvisibilityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility";

namespace watabouUtils = spd::game::com::watabou::utils;

bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

// Java reads Dungeon.level.heroFOV[target] and PathFinder.distance[target]
// unchecked. Report the exception instead of reading out of bounds.
bool heroFovAt(int32_t pos) {
	if (pos < 0 ||
	    static_cast<size_t>(pos) >= Dungeon::level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Dagger::sneakAbility: heroFOV[%d] is out of range (length %d)",
			pos, static_cast<int>(Dungeon::level->heroFOV.size()));
	}
	return Dungeon::level->heroFOV[static_cast<size_t>(pos)] != 0;
}

int32_t distanceAt(int32_t pos) {
	if (pos < 0 || static_cast<size_t>(pos) >= watabouUtils::PathFinder::distance.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Dagger::sneakAbility: PathFinder.distance[%d] is out of range "
			"(length %d)",
			pos, static_cast<int>(watabouUtils::PathFinder::distance.size()));
	}
	return watabouUtils::PathFinder::distance[static_cast<size_t>(pos)];
}

}  // namespace

// Java (:45-53). image_ and hitSound are unported asset ids (see Dagger.h).
Dagger::Dagger() {
	image_ = sprites::ItemSpriteSheet::DAGGER;
	hitSoundPitch = 1.1f;
	tier = 1;
	bones = false;
}

// Java (:55-59): 4*(tier+1) base, lvl*(tier+1) scaling.
int Dagger::max(int32_t lvl) {
	return 4 * (tier + 1) + lvl * (tier + 1);
}

// Java (:61-80).
int Dagger::damageRoll(actors::Char* owner) {
	if (isHero(owner)) {
		// Hero has no subclasses in the Java tree, so the exact-name test is
		// the instanceof above and the downcast is sound.
		actors::hero::Hero* const hero =
			static_cast<actors::hero::Hero*>(owner);
		actors::Char* const enemy = hero->attackTarget();
		actors::mobs::Mob* const mob =
			enemy != nullptr ? enemy->asMob() : nullptr;
		if (mob != nullptr && mob->surprisedBy(hero)) {
			// deals 75% toward max to max on surprise, instead of min to max.
			const int diff = max() - min();
			int damage = augment.damageFactor(
				actors::hero::Hero::heroDamageIntRange(
					min() + spd::Math::round(diff * 0.75f), max()));
			const int exStr = hero->STR() - STRReq();
			if (exStr > 0) {
				damage += actors::hero::Hero::heroDamageIntRange(0, exStr);
			}
			return damage;
		}
	}
	return MeleeWeapon::damageRoll(owner);
}

// Java (:82-85). The key resolves to meleeweapon.prompt through the chain.
spd::String Dagger::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:87-89).
bool Dagger::useTargeting() {
	return false;
}

// Java (:91-94).
void Dagger::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	sneakAbility(hero, target, 5, 2 + buffedLvl(), *this);
}

// Java (:96-103).
spd::String Dagger::abilityInfo() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               2 + buffedLvl());
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc", 2);
}

// Java (:105-108).
spd::String Dagger::upgradeAbilityStat(int32_t level) {
	return spd::String(std::to_string(2 + level));
}

// Java (:110-143).
void Dagger::sneakAbility(actors::hero::Hero* hero, int32_t target,
                          int32_t maxDist, int32_t invisTurns,
                          MeleeWeapon& wep) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Dagger::sneakAbility: hero is null (Java NPE'd at hero.rooted, "
			"Dagger.java:119)");
	}
	if (Dungeon::hero == nullptr || Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Dagger::sneakAbility: Dungeon.hero/level is null (Java NPE'd at "
			"Dungeon.hero.pos, Dagger.java:117)");
	}
	// Java's `if (target == null) return;` has no C++ equivalent: target is a
	// plain int with no null value, so every call is a selected target.

	watabouUtils::PathFinder::buildDistanceMap(
		Dungeon::hero->pos,
		watabouUtils::BArray::or_(Dungeon::level->passable, Dungeon::level->avoid),
		maxDist);
	if (distanceAt(target) == INT32_MAX || !heroFovAt(target) ||
	    hero->rooted) {
		utils::GLog::w(
			messages::Messages::get(wep.messageClass(), "ability_target_range"));
		if (Dungeon::hero->rooted) {
			scenes::PixelScene::shake(1.0f, 1.0f);
		}
		return;
	}

	if (actors::Actor::findChar(target) != nullptr) {
		utils::GLog::w(
			messages::Messages::get(wep.messageClass(), "ability_occupied"));
		return;
	}

	wep.beforeAbilityUsed(hero, nullptr);
	// Java: Buff.prolong(hero, Invisibility.class, invisTurns-1); -- 1 fewer
	// turns as the ability is instant.
	if (hero->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Dagger::sneakAbility: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char>",
			hero->javaClassName());
	}
	actors::buffs::Buff::prolong<actors::buffs::Invisibility>(
		hero->shared_from_this(), kInvisibilityName,
		static_cast<float>(invisTurns - 1));

	// Java: Dungeon.hero.sprite.turnTo(...) / .place(...). The headless port
	// can have no sprite (Char.h), so the visual-only half is skipped then.
	if (Dungeon::hero->sprite != nullptr) {
		Dungeon::hero->sprite->turnTo(Dungeon::hero->pos, target);
	}
	Dungeon::hero->pos = target;
	Dungeon::level->occupyCell(*Dungeon::hero);
	Dungeon::observe();
	scenes::GameScene::updateFog();
	Dungeon::hero->checkVisibleMobs();

	if (Dungeon::hero->sprite != nullptr) {
		Dungeon::hero->sprite->place(Dungeon::hero->pos);
	}
	// CellEmitter::get is null without an active GameScene (Java's
	// emitter() would NPE there); the headless port skips the burst.
	watabou::noosa::particles::Emitter* const emitter =
		effects::CellEmitter::get(Dungeon::hero->pos);
	if (emitter != nullptr) {
		emitter->burst(effects::Speck::factory(effects::Speck::WOOL), 6);
	}
	watabou::noosa::Sample::instance().play(Assets::Sounds::PUFF);

	hero->next();
	wep.afterAbilityUsed(hero);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Dagger::javaClassName() const {
	return kName;
}

const messages::MessageClass* Dagger::staticMessageClass() {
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
	static const messages::MessageClass kDaggerClass{kName, &kMeleeWeaponClass};
	return &kDaggerClass;
}

const messages::MessageClass* Dagger::messageClass() const {
	return staticMessageClass();
}

bool Dagger::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger",
	Dagger);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
