// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// HornOfPlenty (SPN v4.0.3), implementation. HornOfPlenty.h owns the port's
// scope, its refusals and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HornOfPlenty.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/SpellSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Blandfruit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/generated_food.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HornOfPlenty";
const char* const kHornRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"HornOfPlenty$hornRecharge";

// Java class identities the ported bodies query. Every one of these classes
// now has a C++ port (MagicImmune, Hunger, Food, Pasty, PhantomMeat, MeatPie,
// Blandfruit); the dotted names are still the -fno-rtti form of `instanceof` /
// `getClass() ==` used throughout the tree (Item::isInstanceOf, Char::buff).
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
const char* const kFood =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Food";
const char* const kPasty =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty";
const char* const kPhantomMeat =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.PhantomMeat";
const char* const kMeatPie =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MeatPie";
const char* const kBlandfruit =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Blandfruit";

// Java (:253): private static final String STORED = "stored";
const char* const STORED = "stored";

// Linker anchors keeping the Hunger and PhantomMeat TUs (and their registry
// entries) in a static archive: both are referenced only through
// template + dotted string here. The volatile reads in execute()/doEatEffect()
// and gainFoodValue() keep the thunks.
spd::Ref<actors::buffs::Hunger> (*volatile const kLinkHunger)() = []() {
	return spd::makeRef<actors::buffs::Hunger>();
};
spd::Ref<food::PhantomMeat> (*volatile const kLinkPhantomMeat)() = []() {
	return spd::makeRef<food::PhantomMeat>();
};

// Java's (int) cast on a float truncates toward zero; static_cast is the same.
int32_t truncate(float value) {
	return static_cast<int32_t>(value);
}

// Java's static WndBag.ItemSelector (:313-347) as an object: the WndBag window
// is ported (Wave 62), so the horn's plain decision members are forwarded
// through the real interface instead of being kept window-less.
class HornItemSelector : public windows::WndBag::ItemSelector {
public:
	explicit HornItemSelector(HornOfPlenty& horn) : horn_(horn) {}

	std::string textPrompt() override { return horn_.textPrompt().c_str(); }

	// Java: public Class<?extends Bag> preferredBag() {
	//           return Belongings.Backpack.class; }
	const spd::Class* preferredBag() override {
		return spd::findClass(
			"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
			"Belongings$Backpack");
	}

	bool itemSelectable(spd::Ref<items::Item> item) override {
		return item != nullptr && horn_.itemSelectable(*item);
	}

	void onSelect(spd::Ref<items::Item> item) override {
		horn_.onSelectFood(item.get());
	}

private:
	HornOfPlenty& horn_;
};

}  // namespace

// Java (:57-67).
HornOfPlenty::HornOfPlenty() {
	image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN1;
	exp = 0;
	levelCap = 10;

	charge_ = 0;
	partialCharge = 0.0f;
	chargeCap = 5 + level() / 2;

	defaultAction_ = spd::String(AC_SNACK);
}

// ---------------------------------------------------------------------------
// Actions (:75-124).
// ---------------------------------------------------------------------------

// Java (:75-87).
spd::ArrayList<spd::String> HornOfPlenty::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HornOfPlenty::actions: hero is null (Java NPE'd at hero.buff, "
			"HornOfPlenty.java:78)");
	}

	// Java: if (hero.buff(MagicImmune.class) != null) return actions;
	// MagicImmune is registered; the dotted-name query is the port's exact
	// -fno-rtti class identity.
	if (hero->buff(kMagicImmune) != nullptr) return actions;

	if (isEquipped(hero) && charge_ > 0) {
		actions.add(spd::String(AC_SNACK));
		actions.add(spd::String(AC_EAT));
	}
	if (isEquipped(hero) && level() < levelCap && !cursed) {
		actions.add(spd::String(AC_STORE));
	}
	return actions;
}

// Java (:89-124). super.execute is EquipableItem's (Artifact and KindofMisc do
// not override it).
void HornOfPlenty::execute(actors::hero::Hero* hero,
                          const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HornOfPlenty::execute: hero is null (Java NPE'd at hero.buff, "
			"HornOfPlenty.java:94)");
	}
	if (hero->buff(kMagicImmune) != nullptr) return;

	if (action.equals(AC_EAT) || action.equals(AC_SNACK)) {
		if (!isEquipped(hero)) {
			utils::GLog::i(messages::Messages::get(
				Artifact::staticMessageClass(), "need_to_equip"));
		} else if (charge_ == 0) {
			utils::GLog::i(
				messages::Messages::get(messageClass(), "no_food"));
		} else {
			// consume as much food as it takes to be full, to a minimum of 1
			int32_t satietyPerCharge =
				truncate(actors::buffs::Hunger::STARVING / 5.0f);
			if (Dungeon::isChallenged(Challenges::NO_FOOD)) {
				satietyPerCharge /= 3;
			}

			(void)kLinkHunger;
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"HornOfPlenty::execute: Dungeon.hero is null (Java NPE'd "
					"at Dungeon.hero, HornOfPlenty.java:107)");
			}
			const spd::Ref<actors::buffs::Hunger> hunger =
				actors::buffs::Buff::affect<actors::buffs::Hunger>(
					Dungeon::hero, kHunger);
			int32_t chargesToUse =
				spd::Math::max(1, hunger->hunger() / satietyPerCharge);
			if (chargesToUse > charge_) chargesToUse = charge_;

			// always use 1 charge if snacking
			if (action.equals(AC_SNACK)) {
				chargesToUse = 1;
			}

			doEatEffect(hero, chargesToUse);
		}
	} else if (action.equals(AC_STORE)) {
		// Java: GameScene.selectItem(itemSelector);
		scenes::GameScene::selectItem(spd::makeRef<HornItemSelector>(*this));
	}
}

// Java (:126-166).
void HornOfPlenty::doEatEffect(actors::hero::Hero* hero,
                               int32_t chargesToUse) {
	int32_t satietyPerCharge =
		truncate(actors::buffs::Hunger::STARVING / 5.0f);
	if (Dungeon::isChallenged(Challenges::NO_FOOD)) {
		satietyPerCharge /= 3;
	}

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HornOfPlenty::doEatEffect: hero is null (Java NPE'd at hero, "
			"HornOfPlenty.java:132)");
	}

	(void)kLinkHunger;
	actors::buffs::Buff::affect<actors::buffs::Hunger>(
		hero->shared_from_this(), kHunger)
		->satisfy(static_cast<float>(satietyPerCharge * chargesToUse));

	Statistics::foodEaten++;

	charge_ -= chargesToUse;
	actors::hero::talent::onArtifactUsed();

	if (hero->sprite != nullptr) {
		// Java: hero.sprite.operate(hero.pos); -- the headless sprite is null,
		// and CharSprite::operate is ported (Wave 39).
		hero->sprite->operate(hero->pos);
	}
	hero->busy();
	// Java: SpellSprite.show(hero, SpellSprite.FOOD);
	effects::SpellSprite::show(*hero, effects::SpellSprite::FOOD);
	// Java: Sample.INSTANCE.play(Assets.Sounds.EAT);
	watabou::noosa::Sample::instance().play(Assets::Sounds::EAT);
	// Java: GLog.i(Messages.get(this, "eat"));
	utils::GLog::i(messages::Messages::get(messageClass(), "eat"));

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HornOfPlenty::doEatEffect: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.hasTalent, HornOfPlenty.java:145)");
	}
	if (Dungeon::hero->hasTalent(actors::hero::Talent::IRON_STOMACH) ||
	    Dungeon::hero->hasTalent(actors::hero::Talent::ENERGIZING_MEAL) ||
	    Dungeon::hero->hasTalent(actors::hero::Talent::MYSTICAL_MEAL) ||
	    Dungeon::hero->hasTalent(actors::hero::Talent::INVIGORATING_MEAL) ||
	    Dungeon::hero->hasTalent(actors::hero::Talent::FOCUSED_MEAL) ||
	    Dungeon::hero->hasTalent(actors::hero::Talent::ENLIGHTENING_MEAL)) {
		hero->spend(food::Food::TIME_TO_EAT - 2);
	} else {
		hero->spend(food::Food::TIME_TO_EAT);
	}

	actors::hero::talent::onFoodEaten(
		*hero, static_cast<float>(satietyPerCharge * chargesToUse), *this);

	// Java: Badges.validateFoodEaten();
	Badges::validateFoodEaten();

	if (charge_ >= 8) image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN4;
	else if (charge_ >= 5) image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN3;
	else if (charge_ >= 2) image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN2;
	else image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN1;

	Item::updateQuickslot();
}

// ---------------------------------------------------------------------------
// Charge (:168-194).
// ---------------------------------------------------------------------------

// Java (:168-171). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> HornOfPlenty::passiveBuff() {
	const spd::Ref<hornRecharge> buff = spd::makeRef<hornRecharge>();
	buff->horn_ = this;
	return buff;
}

// Java (:173-194).
void HornOfPlenty::charge(actors::hero::Hero* target, float amount) {
	if (charge_ >= chargeCap || cursed) return;

	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HornOfPlenty::charge: target is null (Java NPE'd at target.buff, "
			"HornOfPlenty.java:175)");
	}
	if (target->buff(kMagicImmune) != nullptr) return;

	partialCharge += 0.25f * amount;
	while (partialCharge >= 1.0f) {
		partialCharge -= 1.0f;
		charge_++;

		if (charge_ == chargeCap) {
			// Java: GLog.p(Messages.get(HornOfPlenty.class, "full"));
			utils::GLog::p(
				messages::Messages::get(staticMessageClass(), "full"));
			partialCharge = 0.0f;
		}

		if (charge_ >= 8) image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN4;
		else if (charge_ >= 5) image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN3;
		else if (charge_ >= 2) image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN2;
		else image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN1;

		Item::updateQuickslot();
	}
}

// ---------------------------------------------------------------------------
// Description and level (:196-224).
// ---------------------------------------------------------------------------

// Java (:196-210).
spd::String HornOfPlenty::desc() {
	spd::String result = Item::desc();

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HornOfPlenty::desc: Dungeon.hero is null (Java NPE'd at "
			"isEquipped(Dungeon.hero), HornOfPlenty.java:200)");
	}

	if (isEquipped(Dungeon::hero.get())) {
		if (!cursed) {
			if (level() < levelCap) {
				result = result + "\n\n" +
				         messages::Messages::get(messageClass(), "desc_hint");
			}
		} else {
			result = result + "\n\n" +
			         messages::Messages::get(messageClass(), "desc_cursed");
		}
	}

	return result;
}

// Java (:212-217).
Item& HornOfPlenty::level(int32_t value) {
	Item::level(value);
	chargeCap = 5 + level() / 2;
	return *this;
}

// Java (:219-224).
Item& HornOfPlenty::upgrade() {
	Item::upgrade();
	chargeCap = 5 + level() / 2;
	return *this;
}

// ---------------------------------------------------------------------------
// Storing food (:226-251).
// ---------------------------------------------------------------------------

// Java (:226-251).
void HornOfPlenty::gainFoodValue(food::Food& food) {
	if (level() >= 10) return;

	(void)kLinkPhantomMeat;
	// Java: storedFoodEnergy += food.energy; -- int += float narrows back.
	storedFoodEnergy =
		truncate(static_cast<float>(storedFoodEnergy) + food.energy);
	// Pasties and phantom meat are worth two upgrades instead of 1.5, meat
	// pies are worth 4 instead of 3!
	if (food.isInstanceOf(kPasty) || food.isInstanceOf(kPhantomMeat)) {
		storedFoodEnergy = truncate(static_cast<float>(storedFoodEnergy) +
		                            actors::buffs::Hunger::HUNGRY / 2.0f);
	} else if (food.isInstanceOf(kMeatPie)) {
		storedFoodEnergy = truncate(static_cast<float>(storedFoodEnergy) +
		                            actors::buffs::Hunger::HUNGRY);
	}
	if (storedFoodEnergy >= actors::buffs::Hunger::HUNGRY) {
		int32_t upgrades = storedFoodEnergy /
		                   static_cast<int32_t>(actors::buffs::Hunger::HUNGRY);
		upgrades = spd::Math::min(upgrades, 10 - level());
		Item::upgrade(upgrades);
		// Java: Catalog.countUse(HornOfPlenty.class);
		const spd::Class* const cls = spd::findClass(javaClassName());
		if (cls != nullptr) {
			journal::Catalog::countUse(cls);
		}
		// The compound assignment narrows the float product back to int.
		storedFoodEnergy = truncate(
			static_cast<float>(storedFoodEnergy) -
			static_cast<float>(upgrades) * actors::buffs::Hunger::HUNGRY);
		if (level() == 10) {
			storedFoodEnergy = 0;
			// Java: GLog.p(Messages.get(this, "maxlevel"));
			utils::GLog::p(
				messages::Messages::get(messageClass(), "maxlevel"));
		} else {
			// Java: GLog.p(Messages.get(this, "levelup"));
			utils::GLog::p(
				messages::Messages::get(messageClass(), "levelup"));
		}
	} else {
		// Java: GLog.i(Messages.get(this, "feed"));
		utils::GLog::i(messages::Messages::get(messageClass(), "feed"));
	}
}

// Java (:313-318): the selector prompt.
spd::String HornOfPlenty::textPrompt() {
	return messages::Messages::get(staticMessageClass(), "prompt");
}

// Java (:325-328): item instanceof Food.
bool HornOfPlenty::itemSelectable(const Item& item) {
	return item.isInstanceOf(kFood);
}

// Java (:330-347), Java's onSelect(Item) body.
void HornOfPlenty::onSelectFood(Item* item) {
	if (item == nullptr || !item->isInstanceOf(kFood)) return;

	// Java: if (item instanceof Blandfruit
	//           && ((Blandfruit)item).potionAttrib == null)
	//           GLog.w(Messages.get(HornOfPlenty.class, "reject"));
	//       else { ... feed ... }
	// Blandfruit is ported (its potionAttrib is a Ref<Potion>, null when raw),
	// and the exact-name query proves the dynamic type for the cast.
	if (item->isInstanceOf(kBlandfruit) &&
	    static_cast<food::Blandfruit*>(item)->potionAttrib == nullptr) {
		utils::GLog::w(messages::Messages::get(messageClass(), "reject"));
		return;
	}

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HornOfPlenty::onSelectFood: Dungeon.hero is null (Java "
			"NPE'd at Dungeon.hero, HornOfPlenty.java:336)");
	}
	actors::hero::Hero& hero = *Dungeon::hero;
	if (hero.sprite != nullptr) {
		// Java: hero.sprite.operate(hero.pos);
		hero.sprite->operate(hero.pos);
	}
	hero.busy();
	hero.spend(food::Food::TIME_TO_EAT);

	gainFoodValue(*static_cast<food::Food*>(item));
	item->detach(&hero.belongings.backpack);
}

// ---------------------------------------------------------------------------
// Save (:253-270).
// ---------------------------------------------------------------------------

// Java (:255-259).
void HornOfPlenty::storeInBundle(spd::Bundle& bundle) const {
	Artifact::storeInBundle(bundle);
	bundle.putInt(STORED, storedFoodEnergy);
}

// Java (:261-270).
void HornOfPlenty::restoreFromBundle(spd::Bundle& bundle) {
	Artifact::restoreFromBundle(bundle);

	storedFoodEnergy = bundle.getInt(STORED);

	if (charge_ >= 8) image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN4;
	else if (charge_ >= 5) image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN3;
	else if (charge_ >= 2) image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN2;
}

// ---------------------------------------------------------------------------
// hornRecharge (:272-311).
// ---------------------------------------------------------------------------

// Java (:274-309).
void HornOfPlenty::hornRecharge::gainCharge(float levelPortion) {
	if (horn_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"hornRecharge::gainCharge on a buff with no HornOfPlenty owner");
	}

	// Java checks `cursed` first, so a cursed horn never dereferences target.
	if (horn_->cursed) return;

	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"hornRecharge::gainCharge: target is null (Java NPE'd at "
			"target.buff, HornOfPlenty.java:275)");
	}
	if (target->buff(kMagicImmune) != nullptr) return;

	if (horn_->charge_ < horn_->chargeCap) {
		// generates 0.25x max hunger value every hero level, +0.125x max value
		// per horn level, to a max of 1.5x max hunger value per hero level.
		// This means that a standard ration will be recovered in ~5.333 hero
		// levels.
		float chargeGain = actors::buffs::Hunger::STARVING * levelPortion *
		                   (0.25f + (0.125f * horn_->level()));
		chargeGain *= Artifact::rechargeSpeedMultiplier(*target);

		// each charge is equal to 1/5 the max hunger value
		chargeGain /= actors::buffs::Hunger::STARVING / 5;
		horn_->partialCharge += chargeGain;

		// charge is in increments of 1/5 max hunger value.
		while (horn_->partialCharge >= 1.0f) {
			horn_->charge_++;
			horn_->partialCharge -= 1.0f;

			if (horn_->charge_ >= 8) horn_->image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN4;
			else if (horn_->charge_ >= 5) horn_->image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN3;
			else if (horn_->charge_ >= 2) horn_->image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN2;
			else horn_->image_ = sprites::ItemSpriteSheet::ARTIFACT_HORN1;

			Item::updateQuickslot();

			if (horn_->charge_ == horn_->chargeCap) {
				// Java: GLog.p(Messages.get(HornOfPlenty.class, "full"));
				utils::GLog::p(
					messages::Messages::get(HornOfPlenty::staticMessageClass(),
					                        "full"));
				horn_->partialCharge = 0.0f;
			}
		}
	} else {
		horn_->partialCharge = 0.0f;
	}
}

const char* HornOfPlenty::hornRecharge::javaClassName() const {
	return kHornRechargeName;
}

bool HornOfPlenty::hornRecharge::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kHornRechargeName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* HornOfPlenty::hornRecharge::messageClass() const {
	static const messages::MessageClass kChain{
		kHornRechargeName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* HornOfPlenty::javaClassName() const {
	return kName;
}

const messages::MessageClass* HornOfPlenty::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* HornOfPlenty::messageClass() const {
	return staticMessageClass();
}

bool HornOfPlenty::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for each name when a
// registration exists (tools/gen_class_registry.py). hornRecharge is a
// non-static member class in Java, but the wave-29 policy registers every
// concrete Bundlable, so it is registered too (a registry-built instance has
// horn_ == nullptr and refuses loudly in gainCharge()).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HornOfPlenty",
	HornOfPlenty);
const bool kRegisteredHornRecharge = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"HornOfPlenty$hornRecharge",
	HornOfPlenty::hornRecharge);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
