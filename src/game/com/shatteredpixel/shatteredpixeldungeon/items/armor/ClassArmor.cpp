// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// ClassArmor (SPN v4.0.3), implementation. ClassArmor.h owns the port's
// scope and lists every stub.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"

#include <cstdint>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClericArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/DuelistArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/HuntressArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/MageArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/RogueArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/WarriorArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.ClassArmor";
// Nested class: Java's binary name ('$') is canonical everywhere.
const char* const kChargerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.ClassArmor$Charger";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kTrinityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"Trinity";

// Java (:146-147) save keys, private in Java.
const char* const ARMOR_TIER = "armortier";
const char* const CHARGE = "charge";

// Java: target instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test (an instanceof stand-in).
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

}  // namespace

// Java (:56-69): the instance initializer and super(5).
ClassArmor::ClassArmor() : Armor(5) {
	levelKnown = true;
	cursedKnown = true;
	defaultAction_ = spd::String(AC_ABILITY);
	bones = false;
}

// Java (:71-76).
void ClassArmor::activate(actors::Char* ch) {
	Armor::activate(ch);
	if (ch == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ClassArmor::activate: ch is null (Java NPE'd at "
			"charger.attachTo(ch), ClassArmor.java:75)");
	}
	charger_ = spd::makeRef<Charger>();
	charger_->armor_ = this;
	charger_->attachTo(*ch);
}

// Java (:78-91).
bool ClassArmor::doUnequip(actors::hero::Hero* hero, bool collect,
                           bool single) {
	if (Armor::doUnequip(hero, collect, single)) {
		if (charger_ != nullptr) {
			charger_->detach();
			charger_ = nullptr;
		}
		return true;
	} else {
		return false;
	}
}

// Java (:93-96). ArmorAbility::targetedPos is itself a loud stub.
int32_t ClassArmor::targetingPos(actors::hero::Hero* user, int32_t dst) {
	if (user == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ClassArmor::targetingPos: user is null (Java NPE'd at "
			"user.armorAbility, ClassArmor.java:95)");
	}
	if (user->armorAbility == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ClassArmor::targetingPos: hero.armorAbility is null (Java NPE'd "
			"at ClassArmor.java:95)");
	}
	return user->armorAbility->targetedPos(*user, dst);
}

// Java (:98-144).
spd::Ref<ClassArmor> ClassArmor::upgrade(actors::hero::Hero& owner,
                                        Armor& armor) {
	spd::Ref<ClassArmor> classArmor;

	switch (owner.heroClass) {
	case actors::hero::HeroClass::WARRIOR:
		classArmor = spd::makeRef<WarriorArmor>();
		break;
	case actors::hero::HeroClass::ROGUE:
		classArmor = spd::makeRef<RogueArmor>();
		break;
	case actors::hero::HeroClass::MAGE:
		classArmor = spd::makeRef<MageArmor>();
		break;
	case actors::hero::HeroClass::HUNTRESS:
		classArmor = spd::makeRef<HuntressArmor>();
		break;
	case actors::hero::HeroClass::DUELIST:
		classArmor = spd::makeRef<DuelistArmor>();
		break;
	case actors::hero::HeroClass::CLERIC:
		classArmor = spd::makeRef<ClericArmor>();
		break;
	}

	if (classArmor == nullptr) {
		spd::throwJavaException(
			"IllegalArgumentException",
			"ClassArmor::upgrade: heroClass %d is not a HeroClass constant",
			static_cast<int>(owner.heroClass));
	}

	classArmor->level(armor.trueLevel());
	classArmor->tier = armor.tier;
	classArmor->augment = armor.augment;
	classArmor->inscribe(armor.glyph);
	if (armor.seal != nullptr) {
		classArmor->seal = armor.seal;
	}
	classArmor->glyphHardened = armor.glyphHardened;
	classArmor->cursed = armor.cursed;
	classArmor->curseInfusionBonus = armor.curseInfusionBonus;
	classArmor->masteryPotionBonus = armor.masteryPotionBonus;
	if (armor.levelKnown && armor.cursedKnown) {
		// Armor::identify(bool) hides Item's no-arg overload in C++, so the
		// call is qualified (Java keeps both overloads).
		classArmor->Item::identify();
	} else {
		classArmor->levelKnown = armor.levelKnown;
		classArmor->cursedKnown = true;
	}

	classArmor->charge = 50;

	return classArmor;
}

// Java (:149-154).
void ClassArmor::storeInBundle(spd::Bundle& bundle) const {
	Armor::storeInBundle(bundle);
	bundle.putInt(ARMOR_TIER, tier);
	bundle.putFloat(CHARGE, charge);
}

// Java (:156-161).
void ClassArmor::restoreFromBundle(spd::Bundle& bundle) {
	Armor::restoreFromBundle(bundle);
	tier = bundle.getInt(ARMOR_TIER);
	charge = bundle.getFloat(CHARGE);
}

// Java (:163-171).
spd::ArrayList<spd::String> ClassArmor::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Armor::actions(hero);
	if (isEquipped(hero)) {
		actions.add(spd::String(AC_ABILITY));
	}
	actions.add(spd::String(AC_TRANSFER));
	return actions;
}

// Java (:173-180).
spd::String ClassArmor::actionName(const spd::String& action,
                                   actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ClassArmor::actionName: hero is null (Java NPE'd at "
			"hero.armorAbility, ClassArmor.java:175)");
	}
	if (hero->armorAbility != nullptr && action.equals(AC_ABILITY)) {
		return messages::Messages::upperCase(hero->armorAbility->name());
	} else {
		return Armor::actionName(action, hero);
	}
}

// Java (:182-185).
spd::String ClassArmor::status() {
	return messages::Messages::format(
		"%.0f%%", spd::Math::floor(static_cast<double>(charge)));
}

// Java (:187-293). The gates are real; the windows and logs are UI-only.
void ClassArmor::execute(actors::hero::Hero* hero,
                         const spd::String& action) {
	Armor::execute(hero, action);

	if (action.equals(AC_ABILITY)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ClassArmor::execute: hero is null (Java NPE'd at "
				"hero.armorAbility, ClassArmor.java:194)");
		}
		if (hero->armorAbility == nullptr) {
			// Java: GameScene.show(new WndChooseAbility(null, this, hero));
			// WndChooseAbility is not ported. Headless there is no scene to
			// show it in; a real scene refuses.
			if (scenes::GameScene::scene != nullptr) {
				unportedMethod("ClassArmor::execute(AC_ABILITY)",
				               "WndChooseAbility");
			}
		} else if (!isEquipped(hero)) {
			usesTargeting = false;
			// GLog.w(Messages.get(this, "not_equipped")) -- no GLog in the
			// headless port.
		} else if (charge < hero->armorAbility->chargeUse(*hero)) {
			usesTargeting = false;
			// GLog.w(Messages.get(this, "low_charge")) -- no GLog.
		} else {
			usesTargeting = hero->armorAbility->useTargeting();
			hero->armorAbility->use(*this, *hero);
		}
	} else if (action.equals(AC_TRANSFER)) {
		// Java (:207-292): GameScene.show(new WndOptions(...) { onSelect ->
		// GameScene.selectItem(new WndBag.ItemSelector() { ... }) }).
		// The transfer body is real game logic, but it is reachable only
		// through the unported WndBag selector and its callback; the tail
		// also needs HeroSprite, GLog, Speck, Sample and Badges.
		if (scenes::GameScene::scene != nullptr) {
			unportedMethod(
				"ClassArmor::execute(AC_TRANSFER)",
				"WndBag.ItemSelector, HeroSprite, GLog, Speck, Sample and "
				"Badges");
		}
	}
}

// Java (:295-314).
spd::String ClassArmor::desc() {
	spd::String desc = Item::desc();

	if (Dungeon::hero != nullptr && Dungeon::hero->belongings.contains(this)) {
		const spd::Ref<actors::hero::abilities::ArmorAbility> ability =
			Dungeon::hero->armorAbility;
		if (ability != nullptr) {
			desc = desc + "\n\n" + ability->shortDesc();
			const float chargeUse = ability->chargeUse(*Dungeon::hero);
			// trinity has variable charge cost. ArmorAbility has no
			// isInstanceOf seam; Trinity has no subclasses in the Java tree,
			// so the exact-name compare is the same test.
			if (std::strcmp(ability->javaClassName(), kTrinityName) != 0) {
				desc = desc + " " +
				       messages::Messages::get(
					       messageClass(), "charge_use",
					       messages::Messages::decimalFormat("#.##",
					                                         chargeUse));
			}
		} else {
			desc = desc + "\n\n" + "_" +
			       messages::Messages::get(messageClass(), "no_ability") +
			       "_";
		}
	}

	return desc;
}

// Java (:316-319).
int ClassArmor::value() {
	return 0;
}

// ---------------------------------------------------------------------------
// Charger (:321-349).
// ---------------------------------------------------------------------------

// Java (:323-333).
bool ClassArmor::Charger::attachTo(actors::Char& targetChar) {
	if (actors::buffs::Buff::attachTo(targetChar)) {
		// if we're loading in and the hero has partially spent a turn, delay
		// for 1 turn
		if (isHero(&targetChar) && Dungeon::hero == nullptr &&
		    cooldown() == 0 && targetChar.cooldown() > 0) {
			spend(TICK);
		}
		return true;
	}
	return false;
}

// Java (:335-348).
bool ClassArmor::Charger::act() {
	if (armor_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"ClassArmor$Charger::act on a charger with no ClassArmor owner");
	}
	if (actors::buffs::Regeneration::regenOn()) {
		const float chargeGain = 100 / 500.0f;  // 500 turns to full charge
		// Java: chargeGain *= RingOfEnergy.rechargeSpeedMultiplier(target);
		// RingOfEnergy is a generated stub without its static helpers, so the
		// multiplier cannot be computed; the rest of the block (charge +=,
		// quickslot, clamp to 100) all depends on it, so the port stops here
		// rather than applying a wrong multiplier.
		(void)chargeGain;
		unportedMethod("ClassArmor$Charger::act",
		               "RingOfEnergy::rechargeSpeedMultiplier");
	}
	spend(TICK);
	return true;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ClassArmor::javaClassName() const {
	return kName;
}

const messages::MessageClass* ClassArmor::staticMessageClass() {
	static const messages::MessageClass kClassArmorClass{
		kName, Armor::staticMessageClass()};
	return &kClassArmorClass;
}

const messages::MessageClass* ClassArmor::messageClass() const {
	return staticMessageClass();
}

bool ClassArmor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::isInstanceOf(javaClassName);
}

const char* ClassArmor::Charger::javaClassName() const {
	return kChargerName;
}

bool ClassArmor::Charger::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kChargerName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ClassArmor::Charger::messageClass() const {
	static const messages::MessageClass kChain{
		kChargerName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ClassArmor stays unregistered: it is abstract in Java, so a save naming it
// is impossible and the generated registry's refusing stub is correct.
// Charger is a non-static member class (Java's registry skips it); like
// AlchemistsToolkit$kitEnergy it is registered here so a save that carries
// one can be restored.
namespace {

const bool kRegisteredCharger = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.ClassArmor$Charger",
	ClassArmor::Charger);

}  // namespace

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
