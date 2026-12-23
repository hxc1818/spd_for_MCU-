// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.QuickRecipe.
// See QuickRecipe.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickRecipe.h"

#include <cstring>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/ArcaneResin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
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
		if (item_ != nullptr) {
			scenes::GameScene::show(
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
		if (item_ != nullptr) {
			scenes::GameScene::show(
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
	default:
		// TODO(Potion::SeedToPotion): Java adds
		//   new QuickRecipe(new Potion.SeedToPotion(),
		//       { new Plant.Seed.PlaceHolder().quantity(3) },
		//       new WndBag.Placeholder(ItemSpriteSheet.POTION_HOLDER));
		// Plant::Seed::PlaceHolder, WndBag::Placeholder and
		// ItemSpriteSheet::POTION_HOLDER exist; Potion::SeedToPotion is the
		// missing piece.
		return result;
	case 1:
		// TODO(Scroll::ScrollToStone): Java builds one row per scroll class
		// from Generator.Category.SCROLL. Scroll::PlaceHolder exists; the
		// nested ScrollToStone recipe is not ported.
		return result;
	case 2:
		// TODO(StewedMeat::oneMeat/twoMeat/threeMeat, MeatPie::Recipe,
		// Blandfruit::CookFruit): MysteryMeat::PlaceHolder and
		// Plant::Seed::PlaceHolder exist, but none of the recipe classes is
		// ported.
		return result;
	case 3:
		// TODO(ExoticPotion::PotionToExotic): ExoticPotion and its subclasses
		// are ported, but the nested PotionToExotic recipe is not.
		return result;
	case 4:
		// TODO(ExoticScroll::ScrollToExotic): ExoticScroll and its subclasses
		// are ported, but the nested ScrollToExotic recipe is not.
		return result;
	case 5:
		// TODO(Bomb::EnhanceBomb, Bomb::EnhanceBomb::validIngredients): Bomb
		// is ported, but its nested EnhanceBomb recipe is not.
		return result;
	case 6: {
		// TODO(LiquidMetal::Recipe): Java first adds
		//   new QuickRecipe(new LiquidMetal.Recipe(),
		//       { new MissileWeapon.PlaceHolder() }, new LiquidMetal());
		// MissileWeapon::PlaceHolder and LiquidMetal are ported; the nested
		// LiquidMetal::Recipe is not (LiquidMetal.h documents the omission).

		// The second row is fully ported: ArcaneResin.Recipe and
		// Wand.PlaceHolder exist.
		auto inputs = spd::listOf<spd::Ref<items::Item>>(
		    {spd::makeRef<items::wands::Wand::PlaceHolder>()});
		items::ArcaneResin::Recipe recipe;
		result.add(spd::makeRef<QuickRecipe>(recipe, inputs,
		                                    spd::makeRef<items::ArcaneResin>()));
		return result;
	}
	case 7:
		// TODO(UnstableBrew/CausticBrew/BlizzardBrew/ShockingBrew/InfernalBrew/
		// AquaBrew/ElixirOf*::Recipe): Potion::PlaceHolder and
		// Plant::Seed::PlaceHolder exist; none of the brew/elixir recipes is
		// ported.
		return result;
	case 8:
		// TODO(UnstableSpell/WildEnergy/TelekineticGrab/PhaseShift/Alchemize/
		// CurseInfusion/MagicalInfusion/Recycle/ReclaimTrap/SummonElemental/
		// BeaconOfReturning::Recipe): Scroll::PlaceHolder and
		// Runestone::PlaceHolder exist; none of the spell recipes is ported.
		return result;
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
