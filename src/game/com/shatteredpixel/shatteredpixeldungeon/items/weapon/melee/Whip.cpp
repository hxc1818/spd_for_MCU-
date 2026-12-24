// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Whip (SPN v4.0.3), implementation. Whip.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Whip.h"

#include <cstring>
#include <string>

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Whip";

// Java reads Dungeon.level.heroFOV[pos] unchecked. Report the exception
// instead of reading out of bounds (the Sword.cpp helper).
bool heroFovAt(int32_t pos) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Whip::duelistAbility: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Whip.java:64)");
	}
	if (pos < 0 || static_cast<size_t>(pos) >= Dungeon::level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Whip::duelistAbility: heroFOV[%d] is out of range (length %d)",
			pos, static_cast<int>(Dungeon::level->heroFOV.size()));
	}
	return Dungeon::level->heroFOV[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java (:39-46). image_ and hitSound are unported asset ids (see Whip.h).
Whip::Whip() {
	image_ = sprites::ItemSpriteSheet::WHIP;
	hitSoundPitch = 1.1f;
	tier = 3;
	RCH = 3;  // lots of extra reach
}

// Java (:48-52): 15 base, down from 20; +3 per level, down from +4.
int Whip::max(int32_t lvl) {
	return 5 * (tier) + lvl * (tier);
}

// Java (:54-97).
void Whip::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)target;  // Java's target parameter is unused in the body.
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Whip::duelistAbility: hero is null (Java NPE'd at "
			"hero.belongings, Whip.java:60)");
	}

	spd::ArrayList<actors::Char*> targets;
	actors::Char* closest = nullptr;

	// Java: hero.belongings.abilityWeapon = this; ... = null;
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Whip::duelistAbility: the weapon (%s) has no shared owner; "
			"Java's reference always existed, construct it with spd::makeRef",
			javaClassName());
	}
	hero->belongings.abilityWeapon = spd::Ref<items::KindOfWeapon>(
		shared_from_this(), static_cast<items::KindOfWeapon*>(this));
	for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
		actors::Char* const ch = a->asChar();
		if (ch != nullptr && ch->alignment == actors::Char::Alignment::ENEMY &&
		    !hero->isCharmedBy(*ch) && heroFovAt(ch->pos) &&
		    hero->canAttack(ch)) {
			targets.add(ch);
			if (closest == nullptr ||
			    Dungeon::level->trueDistance(hero->pos, closest->pos) >
			        Dungeon::level->trueDistance(hero->pos, ch->pos)) {
				closest = ch;
			}
		}
	}
	hero->belongings.abilityWeapon = nullptr;

	if (targets.isEmpty()) {
		utils::GLog::w(
			messages::Messages::get(messageClass(), "ability_no_target"));
		return;
	}

	throwSound();
	actors::Char* const finalClosest = closest;

	// Java's hero.sprite.attack(hero.pos, Callback) callback body runs inline
	// (no sprite in the headless port; the Sword::cleaveAbility precedent).
	beforeAbilityUsed(hero, finalClosest);
	for (actors::Char* const ch : targets) {
		// Ability does no extra damage.
		hero->attack(ch, 1.0f, 0.0f,
		             static_cast<float>(actors::Char::INFINITE_ACCURACY));
		if (!ch->isAlive()) {
			MeleeWeapon::onAbilityKill(hero, ch);
		}
	}
	actors::buffs::Invisibility::dispel();
	hero->spendAndNext(hero->attackDelay());
	afterAbilityUsed(hero);
}

// Java (:99-106).
spd::String Whip::abilityInfo() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "ability_desc",
		                               augment.damageFactor(min()),
		                               augment.damageFactor(max()));
	}
	return messages::Messages::get(messageClass(), "typical_ability_desc",
	                               min(0), max(0));
}

// Java (:108-110).
spd::String Whip::upgradeAbilityStat(int32_t level) {
	return spd::String(
		std::to_string(augment.damageFactor(min(level))) + "-" +
		std::to_string(augment.damageFactor(max(level))));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Whip::javaClassName() const {
	return kName;
}

const messages::MessageClass* Whip::staticMessageClass() {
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
	static const messages::MessageClass kWhipClass{kName,
	                                               &kMeleeWeaponClass};
	return &kWhipClass;
}

const messages::MessageClass* Whip::messageClass() const {
	return staticMessageClass();
}

bool Whip::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Whip", Whip);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
