// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.QuickRecipe.
// See QuickRecipe.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickRecipe.h"

#include <cstring>
#include <string>
#include <utility>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/ArcaneResin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Blandfruit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/MysteryMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/Runestone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AlchemyScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"
#include "game/com/watabou/noosa/Audio.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/PointerArea.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// JVM binary names for the `instanceof` checks (no RTTI in the port).
constexpr const char* kPotion =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
constexpr const char* kScroll =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";

// Java: Dungeon.hero.belongings.getAllSimilar( Item similar )
// (Belongings.java:315-329). The ported Belongings only has getSimilar()
// (the first match), so the list-returning body is inlined here: the
// iterator, the identity check, isSimilar() and the lost-inventory filter are
// all ported.
spd::ArrayList<spd::Ref<items::Item>> getAllSimilar(
    actors::hero::Belongings& belongings,
    const spd::Ref<items::Item>& similar) {
	spd::ArrayList<spd::Ref<items::Item>> result;

	const bool lostInvent = belongings.lostInventory();

	auto iter = belongings.iterator();
	while (iter.hasNext()) {
		spd::Ref<items::Item> item = iter.next();
		if (item != similar && similar->isSimilar(*item)) {
			if (!lostInvent || item->keptThroughLostInventory()) {
				result.add(item);
			}
		}
	}

	return result;
}

spd::Ref<items::Item> newItem(const char* javaName) {
	if (javaName == nullptr) return nullptr;
	spd::Bundlable* const raw = spd::newInstance(javaName);
	if (raw == nullptr) return nullptr;
	return spd::Ref<items::Item>(static_cast<items::Item*>(raw));
}

void addSimple(spd::ArrayList<spd::Ref<QuickRecipe>>& result,
               const char* outputCls, int32_t outQty = -1) {
	items::Recipe::SimpleRecipe* const sr =
	    items::Recipe::findSimpleRecipe(outputCls, outQty);
	if (sr != nullptr) {
		result.add(spd::makeRef<QuickRecipe>(*sr));
	}
}

class CookedBlandfruitPlaceholder : public items::food::Blandfruit {
public:
	spd::String name() override {
		return messages::Messages::get(
		    items::food::Blandfruit::staticMessageClass(), "cooked");
	}

	spd::String info() override { return spd::String(""); }
};

}  // namespace

// Java's anonymous ItemSlot over every ingredient (:110-130).
class QuickRecipe::InputSlot : public ItemSlot {
public:
	explicit InputSlot(spd::Ref<items::Item> item)
	    : ItemSlot(std::move(item)) {}

	// Port-only: ItemSlot's `sprite` is protected, so the owner asks through
	// the subclass.
	void setSpriteAlpha(float value) {
		if (sprite) sprite->alpha(value);
	}

protected:
	// Java's instance initialiser: hotArea.blockLevel = NEVER_BLOCK. Runs
	// after Button::createChildren() has built the hot area.
	void createChildren() override {
		ItemSlot::createChildren();
		if (hotArea) {
			hotArea->blockLevel = watabou::noosa::PointerArea::NEVER_BLOCK;
		}
	}

	void onPointerDown() override {
		if (sprite) sprite->brightness(1.5f);
		// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
	}

	void onPointerUp() override {
		if (sprite) sprite->resetColor();
	}

	void onClick() override {
		if (item_ != nullptr && watabou::noosa::Game::scene() != nullptr) {
			watabou::noosa::Game::scene()->addToFront(
			    spd::makeRef<windows::WndInfoItem>(item_));
		}
	}
};

// Java's anonymous ItemSlot over the output (:171-188).
class QuickRecipe::OutputSlot : public ItemSlot {
public:
	explicit OutputSlot(spd::Ref<items::Item> item)
	    : ItemSlot(std::move(item)) {}

	void setSpriteAlpha(float value) {
		if (sprite) sprite->alpha(value);
	}

protected:
	void onPointerDown() override {
		if (sprite) sprite->brightness(1.5f);
		// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
	}

	void onPointerUp() override {
		if (sprite) sprite->resetColor();
	}

	void onClick() override {
		if (item_ != nullptr && watabou::noosa::Game::scene() != nullptr) {
			watabou::noosa::Game::scene()->addToFront(
			    spd::makeRef<windows::WndInfoItem>(item_));
		}
	}
};

// Java: public class arrow extends IconButton (:229-287). A Java inner class
// carries its outer instance implicitly; C++ needs it explicitly (owner_).
class QuickRecipe::arrow : public IconButton {
public:
	explicit arrow(QuickRecipe* owner) : owner_(owner) {}

	arrow(QuickRecipe* owner, spd::Ref<watabou::noosa::Image> icon)
	    : IconButton(std::move(icon)), owner_(owner) {}

	arrow(QuickRecipe* owner, spd::Ref<watabou::noosa::Image> icon, int count)
	    : IconButton(std::move(icon)), owner_(owner), neverBlock_(true) {
		// Java: text = new BitmapText(Integer.toString(count),
		//                            PixelScene.pixelFont); text.measure();
		text = spd::makeRef<watabou::noosa::BitmapText>(std::to_string(count));
		text->measure();
	}

	// Java: @Override protected void layout()
	void layout() override {
		IconButton::layout();

		if (text) {
			text->x = x_;
			text->y = y_;
			scenes::PixelScene::align(text.get());
		}
	}

	// Java: @Override protected void onPointerUp()
	void onPointerUp() override {
		if (icon_) icon_->brightness(1.0f);
	}

	// Java: @Override protected void onClick()
	void onClick() override {
		IconButton::onClick();

		// Find the window this is inside of and close it (Java :270-279).
		watabou::noosa::Group* group = parent;
		while (group != nullptr) {
			if (Window::isWindow(group)) {
				static_cast<Window*>(group)->hide();
				break;
			}
			group = group->parent;
		}

		// Java: ((AlchemyScene)ShatteredPixelDungeon.scene()).populate(
		//           ingredients, Dungeon.hero.belongings);
		// AlchemyScene::instance is the no-RTTI scene identity (AlchemyScene.h).
		// The arrow is only enabled inside that scene (see the constructor), so
		// a null instance means the window was built outside it.
		if (scenes::AlchemyScene::instance != nullptr &&
		    Dungeon::hero != nullptr) {
			scenes::AlchemyScene::instance->populate(
			    owner_->ingredients, Dungeon::hero->belongings);
		}
	}

	// Java: public void hardlightText( int color )
	void hardlightText(int color) {
		if (text) text->hardlight(color);
	}

protected:
	// Java's (icon, count) constructor sets hotArea.blockLevel after super();
	// the port applies it once init() builds the hot area.
	void createChildren() override {
		IconButton::createChildren();
		if (neverBlock_ && hotArea) {
			hotArea->blockLevel = watabou::noosa::PointerArea::NEVER_BLOCK;
		}
		if (text && indexOf(text.get()) < 0) {
			add(text);
		}
	}

private:
	QuickRecipe* owner_;
	// Java: BitmapText text;
	spd::Ref<watabou::noosa::BitmapText> text;
	// Port-only: Java sets NEVER_BLOCK only in the (icon, count) constructor.
	bool neverBlock_ = false;
};

// Java: public QuickRecipe( Recipe.SimpleRecipe r ) (:97-99)
QuickRecipe::QuickRecipe(items::Recipe::SimpleRecipe& r)
    // Java evaluates getIngredients() before sampleOutput(null). C++ does not
    // order delegating-constructor arguments; SimpleRecipe::sampleOutput
    // ignores its argument, so the result is the same. An empty list stands in
    // for Java's null.
    : QuickRecipe(r, r.getIngredients(),
                  r.sampleOutput(spd::ArrayList<spd::Ref<items::Item>>())) {}

// Java: public QuickRecipe( Recipe r, ArrayList<Item> inputs,
//                           final Item output ) (:101-196)
QuickRecipe::QuickRecipe(items::Recipe& r,
                         const spd::ArrayList<spd::Ref<items::Item>>& inputsArg,
                         spd::Ref<items::Item> outputArg)
    : ingredients(inputsArg) {
	const int cost = r.cost(inputsArg);
	bool hasInputs = true;

	for (const spd::Ref<items::Item>& in : inputsArg) {
		anonymize(in);

		auto curr = spd::makeRef<InputSlot>(in);
		curr->init();

		int quantity = 0;
		if (Dungeon::hero != nullptr) {
			spd::ArrayList<spd::Ref<items::Item>> similar =
			    getAllSimilar(Dungeon::hero->belongings, in);
			for (const spd::Ref<items::Item>& sim : similar) {
				// If we are looking for a specific item, it must be IDed.
				if (std::strcmp(sim->javaClassName(),
				                in->javaClassName()) != 0 ||
				    sim->isIdentified()) {
					quantity += sim->quantity();
				}
			}
			if (quantity < in->quantity()) {
				curr->setSpriteAlpha(0.3f);
				hasInputs = false;
			}
		} else {
			hasInputs = false;
		}

		curr->showExtraInfo(false);
		add(curr);
		inputs.add(curr);
	}

	if (cost > 0) {
		arrow_ = spd::makeRef<arrow>(this, ui::get(Icons::ARROW), cost);
		arrow_->hardlightText(0x44CCFF);
	} else {
		arrow_ = spd::makeRef<arrow>(this, ui::get(Icons::ARROW));
	}
	arrow_->init();

	if (hasInputs) {
		arrow_->icon()->tint(1.0f, 1.0f, 0.0f, 1.0f);
		// Java: if (!(ShatteredPixelDungeon.scene() instanceof AlchemyScene))
		//           arrow.enable(false);
		if (scenes::AlchemyScene::instance == nullptr) {
			arrow_->enable(false);
		}
	} else {
		arrow_->icon()->color(0.0f, 0.0f, 0.0f);
		arrow_->enable(false);
	}
	add(arrow_);

	anonymize(outputArg);
	output = spd::makeRef<OutputSlot>(outputArg);
	output->init();
	if (Dungeon::hero != nullptr && !hasInputs) {
		static_cast<OutputSlot*>(output.get())->setSpriteAlpha(0.3f);
	}
	output->showExtraInfo(false);
	add(output);

	layout();
}

// Java: @Override protected void layout() (:198-218)
void QuickRecipe::layout() {
	height_ = 16.0f;
	width_ = 0.0f;

	const float padding = inputs.size() == 1 ? 8.0f : 0.0f;

	for (const spd::Ref<ItemSlot>& item : inputs) {
		item->setRect(x_ + width_ + padding, y_, 16.0f, 16.0f);
		width_ += 16.0f + padding;
	}

	arrow_->setRect(x_ + width_, y_, 14.0f, 16.0f);
	width_ += 14.0f;

	output->setRect(x_ + width_, y_, 16.0f, 16.0f);
	width_ += 16.0f;

	width_ += padding;
}

// Java: private void anonymize( Item item ) (:220-227)
void QuickRecipe::anonymize(const spd::Ref<items::Item>& item) {
	if (item == nullptr) return;
	if (item->isInstanceOf(kPotion)) {
		static_cast<items::potions::Potion*>(item.get())->anonymize();
	} else if (item->isInstanceOf(kScroll)) {
		static_cast<items::scrolls::Scroll*>(item.get())->anonymize();
	}
}

// Java: public static ArrayList<QuickRecipe> getRecipes( int pageIdx )
// (:289-413)
spd::ArrayList<spd::Ref<QuickRecipe>> QuickRecipe::getRecipes(int pageIdx) {
	spd::ArrayList<spd::Ref<QuickRecipe>> result;

	switch (pageIdx) {
	case 0:
	default: {
		auto seed = spd::makeRef<plants::Plant::Seed::PlaceHolder>();
		seed->quantity(3);
		auto in = spd::listOf<spd::Ref<items::Item>>({seed});
		items::Recipe* r = items::Recipe::seedToPotionRecipe();
		result.add(spd::makeRef<QuickRecipe>(*r, in, r->sampleOutput(in)));
		return result;
	}
	case 1: {
		items::Recipe* r = items::Recipe::scrollToStoneRecipe();
		for (const char* cls :
		     items::Generator::info(items::Generator::Category::SCROLL)
		         .classes) {
			spd::Ref<items::Item> item = newItem(cls);
			if (item == nullptr) continue;
			auto scroll =
			    std::static_pointer_cast<items::scrolls::Scroll>(item);
			if (!scroll->isKnown()) scroll->anonymize();
			auto in = spd::listOf<spd::Ref<items::Item>>({scroll});
			result.add(spd::makeRef<QuickRecipe>(*r, in, r->sampleOutput(in)));
		}
		return result;
	}
	case 2: {
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.food."
		          "StewedMeat",
		          1);
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.food."
		          "StewedMeat",
		          2);
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.food."
		          "StewedMeat",
		          3);
		result.add(nullptr);
		auto meatPieIn = spd::listOf<spd::Ref<items::Item>>(
		    {newItem("com.shatteredpixel.shatteredpixeldungeon.items.food."
		             "Pasty"),
		     newItem("com.shatteredpixel.shatteredpixeldungeon.items.food."
		             "Food"),
		     spd::makeRef<items::food::MysteryMeat::PlaceHolder>()});
		result.add(spd::makeRef<QuickRecipe>(
		    *items::Recipe::meatPieRecipe(), meatPieIn,
		    newItem("com.shatteredpixel.shatteredpixeldungeon.items.food."
		            "MeatPie")));
		result.add(nullptr);
		auto cookIn = spd::listOf<spd::Ref<items::Item>>(
		    {spd::makeRef<items::food::Blandfruit>(),
		     spd::makeRef<plants::Plant::Seed::PlaceHolder>()});
		result.add(spd::makeRef<QuickRecipe>(
		    *items::Recipe::cookFruitRecipe(), cookIn,
		    spd::makeRef<CookedBlandfruitPlaceholder>()));
		return result;
	}
	case 3: {
		items::Recipe* r = items::Recipe::potionToExoticRecipe();
		for (const char* cls :
		     items::Generator::info(items::Generator::Category::POTION)
		         .classes) {
			spd::Ref<items::Item> pot = newItem(cls);
			if (pot == nullptr) continue;
			auto in = spd::listOf<spd::Ref<items::Item>>({pot});
			result.add(spd::makeRef<QuickRecipe>(*r, in, r->sampleOutput(in)));
		}
		return result;
	}
	case 4: {
		items::Recipe* r = items::Recipe::scrollToExoticRecipe();
		for (const char* cls :
		     items::Generator::info(items::Generator::Category::SCROLL)
		         .classes) {
			spd::Ref<items::Item> scroll = newItem(cls);
			if (scroll == nullptr) continue;
			auto in = spd::listOf<spd::Ref<items::Item>>({scroll});
			result.add(spd::makeRef<QuickRecipe>(*r, in, r->sampleOutput(in)));
		}
		return result;
	}
	case 5: {
		items::Recipe* r = items::Recipe::enhanceBombRecipe();
		int i = 0;
		for (const char* cls : items::Recipe::enhanceBombIngredients()) {
			if (i == 2) {
				result.add(nullptr);
				i = 0;
			}
			spd::Ref<items::Item> ing = newItem(cls);
			if (ing == nullptr) continue;
			auto in = spd::listOf<spd::Ref<items::Item>>(
			    {newItem("com.shatteredpixel.shatteredpixeldungeon.items.bombs."
			             "Bomb"),
			     ing});
			result.add(spd::makeRef<QuickRecipe>(*r, in, r->sampleOutput(in)));
			i++;
		}
		return result;
	}
	case 6: {
		auto metalIn = spd::listOf<spd::Ref<items::Item>>(
		    {spd::makeRef<items::weapon::missiles::MissileWeapon::PlaceHolder>()});
		result.add(spd::makeRef<QuickRecipe>(
		    *items::Recipe::liquidMetalRecipe(), metalIn,
		    newItem("com.shatteredpixel.shatteredpixeldungeon.items."
		            "LiquidMetal")));

		auto inputs = spd::listOf<spd::Ref<items::Item>>(
		    {spd::makeRef<items::wands::Wand::PlaceHolder>()});
		items::ArcaneResin::Recipe recipe;
		result.add(spd::makeRef<QuickRecipe>(
		    recipe, inputs, spd::makeRef<items::ArcaneResin>()));
		return result;
	}
	case 7: {
		auto brewIn = spd::listOf<spd::Ref<items::Item>>(
		    {spd::makeRef<items::potions::Potion::PlaceHolder>(),
		     spd::makeRef<plants::Plant::Seed::PlaceHolder>()});
		result.add(spd::makeRef<QuickRecipe>(
		    *items::Recipe::unstableBrewRecipe(), brewIn,
		    newItem("com.shatteredpixel.shatteredpixeldungeon.items.potions."
		            "brews.UnstableBrew")));
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "brews.CausticBrew");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "brews.BlizzardBrew");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "brews.ShockingBrew");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "brews.InfernalBrew");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "brews.AquaBrew");
		result.add(nullptr);
		result.add(nullptr);
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "elixirs.ElixirOfHoneyedHealing");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "elixirs.ElixirOfAquaticRejuvenation");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "elixirs.ElixirOfArcaneArmor");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "elixirs.ElixirOfIcyTouch");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "elixirs.ElixirOfToxicEssence");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "elixirs.ElixirOfDragonsBlood");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "elixirs.ElixirOfFeatherFall");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		          "elixirs.ElixirOfMight");
		return result;
	}
	case 8: {
		auto spellIn = spd::listOf<spd::Ref<items::Item>>(
		    {spd::makeRef<items::scrolls::Scroll::PlaceHolder>(),
		     spd::makeRef<items::stones::Runestone::PlaceHolder>()});
		result.add(spd::makeRef<QuickRecipe>(
		    *items::Recipe::unstableSpellRecipe(), spellIn,
		    newItem("com.shatteredpixel.shatteredpixeldungeon.items.spells."
		            "UnstableSpell")));
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.spells."
		          "WildEnergy");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.spells."
		          "TelekineticGrab");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.spells."
		          "PhaseShift");
		if (!scenes::PixelScene::landscape()) result.add(nullptr);
		result.add(nullptr);
		auto alchOut = newItem(
		    "com.shatteredpixel.shatteredpixeldungeon.items.spells.Alchemize");
		if (alchOut != nullptr) alchOut->quantity(8);
		auto alchIn = spd::listOf<spd::Ref<items::Item>>(
		    {spd::makeRef<plants::Plant::Seed::PlaceHolder>(),
		     spd::makeRef<items::stones::Runestone::PlaceHolder>()});
		result.add(spd::makeRef<QuickRecipe>(
		    *items::Recipe::alchemizeRecipe(), alchIn, alchOut));
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.spells."
		          "CurseInfusion");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.spells."
		          "MagicalInfusion");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.spells."
		          "Recycle");
		if (!scenes::PixelScene::landscape()) result.add(nullptr);
		result.add(nullptr);
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.spells."
		          "ReclaimTrap");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.spells."
		          "SummonElemental");
		addSimple(result,
		          "com.shatteredpixel.shatteredpixeldungeon.items.spells."
		          "BeaconOfReturning");
		return result;
	}
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
