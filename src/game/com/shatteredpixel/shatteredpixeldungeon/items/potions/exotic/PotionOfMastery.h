// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfMastery (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   exotic/PotionOfMastery.java (117 lines)
//
// PORTED:
//   * the instance initializer's data (:44-50): unique = true and
//     talentFactor = 2f (the icon is an unported asset id);
//   * drink(Hero) (:57-68) and the item selector: identify() when unknown,
//     detach(backpack), identifiedByUse, then GameScene.selectItem();
//   * the selector predicate itemSelectable(Item) (:82-86): a Weapon that is
//     not a SpiritBow and is not already mastery-buffed, or an Armor that is
//     not already mastery-buffed;
//   * the selector callback onSelect(Item) (:90-133): the null-item
//     confirmation window (WndOptions is ported), and for a chosen item
//     useOn(): set masteryPotionBonus, updateQuickslot(), detach if the potion
//     was not detached by drink(), then Catalog/Talent (Catalog is unported
//     and skipped; Talent.onPotionUsed is real).
//
// NOT PORTED -- skipped, never faked (see the .cpp):
//   * Sample, sprite.operate and GLog (:117-118, :110-113) -- audio/VFX/UI
//     only.
//   * ItemSprite's icon asset ids in the selector windows.
//
// BUNDLE: PotionOfMastery adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

class PotionOfMastery : public ExoticPotion {
public:
	const char* javaClassName() const override;

	// Java (:44-50): unique = true, talentFactor = 2f.
	PotionOfMastery();
	~PotionOfMastery() override = default;

	// Java (:82-86): the item selector's itemSelectable(Item) predicate.
	bool itemSelectable(const items::Item& item) const;

	// Java (:91-93): the item selector's textPrompt().
	spd::String textPrompt();

	// Java (:90-133): the item selector's onSelect(Item). `item` may be null
	// (WndBag passes null when the window is cancelled), like Java.
	void onSelect(actors::hero::Hero& hero, items::Item* item);

	// Java WndOptions.onSelect (:92-115): index 0 spends the turn and clears
	// identifiedByUse, index 1 reopens the item selector.
	void onCancelSelected(actors::hero::Hero& hero, int32_t index);

	// Java (:90-133): the item selector's onSelect(Item) callback body for a
	// non-null item, minus the null-item confirmation window. Exposed because
	// GameScene.selectItem() cannot run headless.
	void useOn(actors::hero::Hero& hero, items::Item& item);

	// Java: GameScene.selectItem(itemSelector) (:67). Opens the real WndBag
	// flow; with no active scene it opens nothing, like GameScene.
	void selectItem(actors::hero::Hero& hero);

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:57-68). Opens the real item selector.
	//
	// Override of Potion::drink (virtual since Wave 56 lane A), so a call
	// through Potion* dispatches here exactly like Java.
	void drink(actors::hero::Hero* hero) override;

	// Java: protected static boolean identifiedByUse = false; (:52).
	static bool identifiedByUse;
};

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
