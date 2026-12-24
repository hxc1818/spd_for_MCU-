// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// ArcaneResin (SPN v4.0.3), implementation. ArcaneResin.h owns the port's
// scope; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/ArcaneResin.h"

#include <cstring>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.ArcaneResin";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kMagicalHolsterName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster";

// Java's (Wand) cast: a ClassCastException in Java, a refusal here (a failed
// static_cast would be undefined behaviour).
wands::Wand& wandAt(const spd::Ref<Item>& item) {
	if (!item->isInstanceOf(kWandName)) {
		spd::throwJavaException(
			"ClassCastException",
			"ArcaneResin::Recipe: %s is not a Wand",
			item->javaClassName());
	}
	return *static_cast<wands::Wand*>(item.get());
}

}  // namespace

// Java's instance initialiser (:46-54). `image = ItemSpriteSheet.ARCANE_RESIN`
// is an unported asset id (the Dagger policy).
ArcaneResin::ArcaneResin() {
	image_ = sprites::ItemSpriteSheet::ARCANE_RESIN;
	stackable = true;
	defaultAction_ = spd::String(AC_APPLY);
	bones = true;
}

// Java (:58-63).
spd::ArrayList<spd::String> ArcaneResin::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_APPLY));
	return actions;
}

// Java (:65-76).
void ArcaneResin::execute(actors::hero::Hero* hero,
                          const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_APPLY)) {
		curUser = hero;
		// Java: GameScene.selectItem(itemSelector); (:73)
		selectItem();
	}
}

// Java's anonymous WndBag.ItemSelector (:93-148), kept as plain methods (the
// InventoryScroll pattern).

// Java (:95-98).
spd::String ArcaneResin::textPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:100-103): item instanceof Wand && item.isIdentified().
bool ArcaneResin::itemSelectable(Item& item) {
	return item.isInstanceOf(kWandName) && item.isIdentified();
}

// Java (:105-147).
void ArcaneResin::onSelect(Item* item) {
	if (item == nullptr || !item->isInstanceOf(kWandName)) {
		return;
	}
	wands::Wand& w = static_cast<wands::Wand&>(*item);

	if (w.level() >= 3) {
		utils::GLog::w(messages::Messages::get(messageClass(), "level_too_high"));
		return;
	}

	const int resinToUse = w.level() + 1;

	if (quantity() < resinToUse) {
		utils::GLog::w(messages::Messages::get(messageClass(), "not_enough"));
		return;
	}

	journal::Catalog::countUses(spd::findClass(kName), resinToUse);
	if (resinToUse < quantity()) {
		quantity(quantity() - resinToUse);
	} else {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ArcaneResin::onSelect: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.belongings, ArcaneResin.java:131)");
		}
		detachAll(&Dungeon::hero->belongings.backpack);
	}

	w.resinBonus++;
	w.curCharges++;
	w.updateLevel();
	Item::updateQuickslot();

	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ArcaneResin::onSelect: curUser is null (Java NPE'd at "
			"curUser.sprite, ArcaneResin.java:139)");
	}
	if (curUser->sprite != nullptr) {
		curUser->sprite->operate(curUser->pos);
		watabou::noosa::Sample::instance().play(Assets::Sounds::TELEPORT);
		watabou::noosa::particles::Emitter* const emitter =
			curUser->sprite->emitter();
		if (emitter != nullptr) {
			emitter->start(effects::Speck::factory(effects::Speck::UP), 0.2f, 3);
		}
	}
	curUser->spendAndNext(actors::Actor::TICK);
	utils::GLog::p(messages::Messages::get(messageClass(), "apply"));
}

// Java: GameScene.selectItem(itemSelector). The anonymous selector forwards
// to the methods above; with no active scene the call opens nothing, exactly
// like Java's guarded null scene.
void ArcaneResin::selectItem() {
	class Selector : public windows::WndBag::ItemSelector {
	public:
		explicit Selector(ArcaneResin& resin) : resin_(resin) {}

		std::string textPrompt() override { return resin_.textPrompt().str(); }

		const spd::Class* preferredBag() override {
			return spd::findClass(kMagicalHolsterName);
		}

		bool itemSelectable(spd::Ref<Item> item) override {
			if (item == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"ArcaneResin::Selector::itemSelectable: item is null "
					"(Java NPE'd in itemSelectable)");
			}
			return resin_.itemSelectable(*item);
		}

		void onSelect(spd::Ref<Item> item) override { resin_.onSelect(item.get()); }

	private:
		ArcaneResin& resin_;
	};

	scenes::GameScene::selectItem(spd::makeRef<Selector>(*this));
}

// Java (:78-81).
bool ArcaneResin::isUpgradable() {
	return false;
}

// Java (:83-86).
bool ArcaneResin::isIdentified() {
	return true;
}

// Java (:88-91).
int ArcaneResin::value() {
	return 30 * quantity();
}

// ---------------------------------------------------------------------------
// The nested Recipe (:150-198).
// ---------------------------------------------------------------------------

// Java (:153-158).
bool ArcaneResin::Recipe::testIngredients(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	return ingredients.size() == 1 &&
	       ingredients.get(0)->isInstanceOf(kWandName) &&
	       ingredients.get(0)->cursedKnown && !ingredients.get(0)->cursed;
}

// Java (:160-163).
int32_t ArcaneResin::Recipe::cost(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	(void)ingredients;
	return 5;
}

// Java (:165-176).
spd::Ref<Item> ArcaneResin::Recipe::brew(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	spd::Ref<Item> result = sampleOutput(ingredients);
	wands::Wand& w = wandAt(ingredients.get(0));

	if (!w.levelKnown) {
		if (result == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ArcaneResin::Recipe::brew: sampleOutput returned null "
				"(Java NPE'd at result.quantity, ArcaneResin.java:171)");
		}
		result->quantity(resinQuantity(w));
	}
	w.quantity(0);

	return result;
}

// Java (:178-187).
spd::Ref<Item> ArcaneResin::Recipe::sampleOutput(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	wands::Wand& w = wandAt(ingredients.get(0));

	const spd::Ref<ArcaneResin> resin = spd::makeRef<ArcaneResin>();
	if (w.levelKnown) {
		resin->quantity(resinQuantity(w));
	}
	return resin;
}

// Java (:189-197).
int32_t ArcaneResin::Recipe::resinQuantity(wands::Wand& w) {
	const int32_t level = w.level() - w.resinBonus;
	int32_t quantity = 2 * (level + 1);

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ArcaneResin::Recipe::resinQuantity: Dungeon.hero is null (Java "
			"NPE'd at Dungeon.hero.heroClass, ArcaneResin.java:193)");
	}
	if (Dungeon::hero->heroClass != actors::hero::HeroClass::MAGE &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::WAND_PRESERVATION)) {
		quantity += Dungeon::hero->pointsInTalent(
			actors::hero::Talent::WAND_PRESERVATION);
	}
	return quantity;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ArcaneResin::javaClassName() const {
	return kName;
}

const messages::MessageClass* ArcaneResin::staticMessageClass() {
	static const messages::MessageClass kArcaneResinClass{
		kName, Item::staticMessageClass()};
	return &kArcaneResinClass;
}

const messages::MessageClass* ArcaneResin::messageClass() const {
	return staticMessageClass();
}

bool ArcaneResin::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredArcaneResin = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.ArcaneResin",
	ArcaneResin);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
