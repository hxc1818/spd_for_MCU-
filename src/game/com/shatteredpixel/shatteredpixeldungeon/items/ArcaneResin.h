// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// ArcaneResin (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   ArcaneResin.java (200 lines):
//
//   * the instance initialiser (:46-54): stackable, defaultAction = APPLY,
//     bones = true. `image = ItemSpriteSheet.ARCANE_RESIN` is an unported
//     asset id, so image_ keeps Item's default (the Dagger policy);
//   * actions() (:58-63) and execute(APPLY)'s structure (:65-76);
//   * isUpgradable()/isIdentified() (:78-86) and value() (:88-91), 30 each;
//   * the nested Recipe (:150-198) -- one wand in, resin out -- as far as the
//     ported Wand/Hero/Talent classes carry it: testIngredients(), cost() = 5,
//     brew(), sampleOutput() and resinQuantity() are the real Java
//     arithmetic, including the Mage/Wand Preservation talent bonus.
//
// THE SELECTOR: execute(APPLY) calls GameScene.selectItem(itemSelector)
// (:73), exactly Java. The anonymous WndBag.ItemSelector (:93-148) is kept as
// plain methods (textPrompt/itemSelectable/onSelect) and selectItem() builds
// the adapter that forwards them to the real WndBag::ItemSelector, the
// InventoryScroll pattern. The item's own onSelect() is public so a test can
// drive it without the window.
//
// The nested Recipe is not Bundlable (Java declares no such thing), so it is
// not registered.
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Recipe.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace wands {
class Wand;
}  // namespace wands

class ArcaneResin : public Item {
public:
	const char* javaClassName() const override;

	// Java (:56).
	static constexpr const char* AC_APPLY = "APPLY";

	// Java's instance initialiser (:46-54).
	ArcaneResin();
	~ArcaneResin() override = default;

	// Java (:58-63).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:65-76).
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::execute;

	// Java's anonymous WndBag.ItemSelector (:93-148), kept as plain methods
	// (the InventoryScroll pattern). onSelect( null ) is Java's cancelled
	// selection and does nothing here.
	spd::String textPrompt();
	bool itemSelectable(Item& item);
	void onSelect(Item* item);

	// Java: GameScene.selectItem(itemSelector). Opens the real WndBag flow
	// (a no-op with no active scene, like Java's null-scene guard).
	void selectItem();

	// Java (:78-81).
	bool isUpgradable() override;

	// Java (:83-86).
	bool isIdentified() override;

	// Java (:88-91).
	int value() override;

	// Java (:150-198): public static class Recipe extends items.Recipe.
	// Declared inside and defined after ArcaneResin's closing brace: the
	// methods construct an ArcaneResin, which is incomplete inside its own
	// definition.
	class Recipe;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:150-198). A recipe, not an item: nothing to register.
class ArcaneResin::Recipe : public items::Recipe {
public:
	// Java (:153-158).
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override;

	// Java (:160-163).
	int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override;

	// Java (:165-176).
	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override;

	// Java (:178-187).
	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override;

private:
	// Java (:189-197).
	int32_t resinQuantity(wands::Wand& w);
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
