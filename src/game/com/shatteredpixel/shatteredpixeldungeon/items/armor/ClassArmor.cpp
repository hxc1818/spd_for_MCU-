// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// ClassArmor (SPN v4.0.3), implementation. ClassArmor.h owns the port's
// scope and lists every stub.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClericArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/DuelistArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/HuntressArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/MageArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/RogueArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/WarriorArmor.h"
// Ring.h redeclares its nested RingBuff once (a pre-existing header warning
// this file cannot fix); silence it around the include so the file stays
// -Wall -Wextra clean under clang (the StoneOfIntuition pattern).
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wredeclared-class-member"
#endif
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfEnergy.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndChooseAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {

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
const char* const kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";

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

// Java (:187-293).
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
			scenes::GameScene::show(spd::makeRef<windows::WndChooseAbility>(
				nullptr, this, *hero));
		} else if (!isEquipped(hero)) {
			usesTargeting = false;
			// Java: GLog.w(Messages.get(this, "not_equipped"));
			utils::GLog::w(
				messages::Messages::get(messageClass(), "not_equipped"));
		} else if (charge < hero->armorAbility->chargeUse(*hero)) {
			usesTargeting = false;
			// Java: GLog.w(Messages.get(this, "low_charge"));
			utils::GLog::w(
				messages::Messages::get(messageClass(), "low_charge"));
		} else {
			usesTargeting = hero->armorAbility->useTargeting();
			hero->armorAbility->use(*this, *hero);
		}
	} else if (action.equals(AC_TRANSFER)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ClassArmor::execute(TRANSFER): hero is null (Java NPE'd at "
				"hero.belongings, ClassArmor.java:233)");
		}
		const spd::Ref<ClassArmor> self =
			std::static_pointer_cast<ClassArmor>(selfRef());

		// Java's outer WndOptions (:209-290); its onSelect opens the WndBag
		// selector.
		class TransferOptions : public windows::WndOptions {
		public:
			TransferOptions(spd::Ref<ClassArmor> armor,
			                actors::hero::Hero* hero)
			    : WndOptions(
			          spd::makeRef<sprites::ItemSprite>(
			              sprites::ItemSpriteSheet::CROWN),
			          messages::Messages::get(ClassArmor::staticMessageClass(),
			                                  "transfer_title")
			              .str(),
			          messages::Messages::get(ClassArmor::staticMessageClass(),
			                                  "transfer_desc")
			              .str(),
			          std::vector<std::string>{
			              messages::Messages::get(
			                  ClassArmor::staticMessageClass(),
			                  "transfer_prompt")
			                  .str(),
			              messages::Messages::get(
			                  ClassArmor::staticMessageClass(),
			                  "transfer_cancel")
			                  .str()}),
			      armor_(std::move(armor)),
			      hero_(hero) {}

		protected:
			void onSelect(int index) override {
				if (index != 0) {
					return;
				}

				// Java's WndBag.ItemSelector (:217-287).
				class ArmorSelector : public windows::WndBag::ItemSelector {
				public:
					ArmorSelector(spd::Ref<ClassArmor> armor,
					              actors::hero::Hero* hero)
					    : armor_(std::move(armor)), hero_(hero) {}

					std::string textPrompt() override {
						return messages::Messages::get(
							ClassArmor::staticMessageClass(),
							"transfer_prompt")
							.str();
					}

					bool itemSelectable(spd::Ref<Item> item) override {
						return item != nullptr &&
						       item->isInstanceOf(kArmorName);
					}

					void onSelect(spd::Ref<Item> item) override {
						if (item == nullptr || item.get() == armor_.get()) {
							return;
						}
						armor::Armor& armor =
							static_cast<armor::Armor&>(*item);
						armor.detach(&hero_->belongings.backpack);
						if (hero_->belongings.armor_.get() == &armor) {
							hero_->belongings.armor_ = nullptr;
							if (hero_->sprite != nullptr) {
								static_cast<actors::sprites::HeroSprite*>(
									hero_->sprite)
									->updateArmor();
							}
						}
						armor_->level(armor.trueLevel());
						armor_->tier = armor.tier;
						armor_->augment = armor.augment;
						armor_->cursed = armor.cursed;
						armor_->curseInfusionBonus =
							armor.curseInfusionBonus;
						armor_->masteryPotionBonus =
							armor.masteryPotionBonus;
						if (armor.checkSeal() != nullptr) {
							armor_->inscribe(armor.glyph);
							armor_->seal = armor.checkSeal();
						} else if (armor_->checkSeal() != nullptr) {
							// Automates detaching the seal manually and
							// re-affixing it to the new armor.
							if (armor_->seal->level() > 0) {
								const int newLevel =
									armor_->trueLevel() + 1;
								armor_->level(newLevel);
								Badges::validateItemLevelAquired(*armor_);
							}

							// If both armors have glyphs, assume the player
							// wants the glyph on the destination armor.
							if (armor.glyph == nullptr &&
							    armor_->seal->canTransferGlyph()) {
								// do nothing, keep our glyph
							} else {
								armor_->inscribe(armor.glyph);
								armor_->seal->setGlyph(nullptr);
							}
						} else {
							armor_->inscribe(armor.glyph);
						}

						if (armor.levelKnown && armor.cursedKnown) {
							// Armor::identify(bool) hides Item's no-arg
							// overload; the call is qualified.
							armor_->Item::identify();
						} else {
							armor_->levelKnown = armor.levelKnown;
							armor_->cursedKnown = true;
						}

						// Java (:279-284).
						utils::GLog::p(messages::Messages::get(
							ClassArmor::staticMessageClass(),
							"transfer_complete"));
						if (hero_->sprite != nullptr) {
							hero_->sprite->operate(hero_->pos);
							watabou::noosa::particles::Emitter* const
								emitter = hero_->sprite->emitter();
							if (emitter != nullptr) {
								emitter->burst(
									effects::Speck::factory(
										effects::Speck::CROWN),
									12);
							}
						}
						watabou::noosa::Sample::instance().play(
							Assets::Sounds::EVOKE);
						hero_->spend(actors::Actor::TICK);
						hero_->busy();
					}

				private:
					spd::Ref<ClassArmor> armor_;
					actors::hero::Hero* hero_;
				};

				scenes::GameScene::selectItem(
					spd::makeRef<ArmorSelector>(armor_, hero_));
			}

		private:
			spd::Ref<ClassArmor> armor_;
			actors::hero::Hero* hero_;
		};

		scenes::GameScene::show(spd::makeRef<TransferOptions>(self, hero));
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
		float chargeGain = 100 / 500.0f;  // 500 turns to full charge
		// Java: chargeGain *= RingOfEnergy.rechargeSpeedMultiplier(target);
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ClassArmor$Charger::act: target is null (Java NPE'd at "
				"RingOfEnergy.rechargeSpeedMultiplier, "
				"ClassArmor.java:339)");
		}
		chargeGain *= rings::RingOfEnergy::rechargeSpeedMultiplier(*target);
		armor_->charge += chargeGain;
		Item::updateQuickslot();
		if (armor_->charge > 100) {
			armor_->charge = 100;
		}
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
