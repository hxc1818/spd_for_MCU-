// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.duelist.ElementalStrike (SPN v4.0.3), implementation. The header
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/ElementalStrike.h"

#include <cstdint>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace duelist {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike";
const char* const kDirectedPowerTracker = "com.shatteredpixel."
                                          "shatteredpixeldungeon.actors.hero."
                                          "abilities.duelist.ElementalStrike$"
                                          "DirectedPowerTracker";
const char* const kLuckyTracker = "com.shatteredpixel.shatteredpixeldungeon."
                                  "actors.hero.abilities.duelist."
                                  "ElementalStrike$ElementalStrikeLuckyTracker";
const char* const kFurrowCounter = "com.shatteredpixel.shatteredpixeldungeon."
                                   "actors.hero.abilities.duelist."
                                   "ElementalStrike$ElementalStrikeFurrowCounter";

// Java: `w instanceof MeleeWeapon` (ElementalStrike.java:659), decided through
// Item::isInstanceOf (-fno-rtti). Every concrete melee weapon chains up to it.
const char* const kMeleeWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";

}  // namespace

// ---------------------------------------------------------------------------
// ElementalStrike (:114-681)
// ---------------------------------------------------------------------------

// Java's instance initializer (:151-153).
ElementalStrike::ElementalStrike() {
	baseChargeUse = 25.0f;
}

// Java (:155-158).
spd::String ElementalStrike::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:160-163): the target cell is used as-is.
int32_t ElementalStrike::targetedPos(Char& user, int32_t dst) {
	(void)user;
	return dst;
}

// Java (:165-243). The FIRST armor statement comes right after the null
// check, so nothing beyond it is reachable in this build.
void ElementalStrike::activate(items::armor::ClassArmor& armor, Hero& hero,
                               int32_t target) {
	// int32_t target is Java's Integer; -1 is the port's null sentinel.
	if (target == -1) {
		return;
	}

	// Java (:171-172): armor.charge -= chargeUse(hero); Item.updateQuickslot();
	// LOUD STUB: ClassArmor is unported and is never dereferenced here.
	(void)armor;
	(void)hero;
	items::unportedMethod("ElementalStrike::activate", "ClassArmor");

	// Java (:174-242), unreachable after the refusal above (documented, not
	// dropped): the Ballistica aim at the target, the ConeAOE (distance
	// 4 + Elemental Reach points, angle 65 + 10*points), the equipped
	// MeleeWeapon enchantment lookup, the MagicMissile reset loop, then the
	// hero.sprite.attack callback -- enemy re-check (charmed/same alignment/
	// !canAttack), preAttackEffect, hero.attack at INFINITE_ACCURACY,
	// perCellEffect, perCharEffect, Invisibility.dispel and
	// hero.spendAndNext(hero.attackDelay()) -- plus the CHARGEUP sample and
	// hero.busy(). The sprite/callback machinery and MagicMissile are
	// unported; preAttackEffect/perCellEffect/perCharEffect are private
	// helpers of exactly this tail and are not ported.
}

// Java (:654-669): the description, the equipped enchantment's own elemental
// strike text when in a game scene, and the charge cost.
spd::String ElementalStrike::desc() {
	spd::String desc = messages::Messages::get(messageClass(), "desc");

	// Java: Game.scene() instanceof GameScene. -fno-rtti has no downcast;
	// GameScene::scene is the active GameScene instance (set in create(),
	// cleared in destroy()), so a non-null value is exactly that test.
	if (scenes::GameScene::scene != nullptr) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ElementalStrike::desc: Dungeon.hero is null (Java NPEs at "
				"Dungeon.hero.belongings, ElementalStrike.java:658)");
		}
		const spd::Ref<items::KindOfWeapon> w =
			Dungeon::hero->belongings.weapon();
		if (w != nullptr && w->isInstanceOf(kMeleeWeapon)) {
			items::weapon::melee::MeleeWeapon* const mw =
				static_cast<items::weapon::melee::MeleeWeapon*>(w.get());
			if (mw->enchantment != nullptr) {
				desc = desc + "\n\n" +
				       messages::Messages::get(
					           mw->enchantment->messageClass(),
					           "elestrike_desc");
			} else {
				desc = desc + "\n\n" +
				       messages::Messages::get(messageClass(),
				                               "generic_desc");
			}
		} else {
			desc = desc + "\n\n" +
			       messages::Messages::get(messageClass(), "generic_desc");
		}
	} else {
		desc = desc + "\n\n" +
		       messages::Messages::get(messageClass(), "generic_desc");
	}

	desc = desc + "\n\n" +
	       messages::Messages::get(
	           messageClass(), "cost",
	           static_cast<int32_t>(spd::Math::toInt(baseChargeUse)));
	return desc;
}

// Java (:676-679), declaration order.
std::vector<Talent> ElementalStrike::talents() {
	return {Talent::ELEMENTAL_REACH, Talent::STRIKING_FORCE,
	        Talent::DIRECTED_POWER, Talent::HEROIC_ENERGY};
}

const messages::MessageClass* ElementalStrike::messageClass() const {
	static const messages::MessageClass kChain{
		kName, ArmorAbility::messageClass()};
	return &kChain;
}

const char* ElementalStrike::javaClassName() const {
	return kName;
}

// ---------------------------------------------------------------------------
// ElementalStrike$DirectedPowerTracker (:294-296)
// ---------------------------------------------------------------------------

const char* DirectedPowerTracker::javaClassName() const {
	return kDirectedPowerTracker;
}

bool DirectedPowerTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kDirectedPowerTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* DirectedPowerTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kDirectedPowerTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// ElementalStrike$ElementalStrikeLuckyTracker (:298)
// ---------------------------------------------------------------------------

const char* ElementalStrikeLuckyTracker::javaClassName() const {
	return kLuckyTracker;
}

bool ElementalStrikeLuckyTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kLuckyTracker) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ElementalStrikeLuckyTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kLuckyTracker, buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// ElementalStrike$ElementalStrikeFurrowCounter (:302)
// ---------------------------------------------------------------------------

// Java's instance initializer: { revivePersists = true; }.
ElementalStrikeFurrowCounter::ElementalStrikeFurrowCounter() {
	revivePersists = true;
}

const char* ElementalStrikeFurrowCounter::javaClassName() const {
	return kFurrowCounter;
}

bool ElementalStrikeFurrowCounter::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kFurrowCounter) == 0 ||
	       buffs::CounterBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ElementalStrikeFurrowCounter::messageClass() const {
	static const messages::MessageClass kChain{
		kFurrowCounter, buffs::CounterBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Registry: the ability and its nested helpers, under their JVM binary names.
// ---------------------------------------------------------------------------

namespace {

const bool kRegisteredElementalStrike = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike",
	ElementalStrike);
const bool kRegisteredDirectedPowerTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike$DirectedPowerTracker",
	DirectedPowerTracker);
const bool kRegisteredLuckyTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike$ElementalStrikeLuckyTracker",
	ElementalStrikeLuckyTracker);
const bool kRegisteredFurrowCounter = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike$ElementalStrikeFurrowCounter",
	ElementalStrikeFurrowCounter);

}  // namespace

}  // namespace duelist
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
