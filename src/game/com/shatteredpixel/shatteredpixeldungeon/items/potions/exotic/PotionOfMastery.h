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
//   * drink(Hero) (:57-68) up to the selector: identify() when unknown,
//     detach(backpack), identifiedByUse;
//   * the selector predicate itemSelectable(Item) (:82-86): a Weapon that is
//     not a SpiritBow and is not already mastery-buffed, or an Armor that is
//     not already mastery-buffed;
//   * the selector callback useOn(Hero, Item) (:90-133): set
//     masteryPotionBonus, updateQuickslot(), detach if the potion was not
//     detached by drink(), then Catalog/Talent (Catalog is unported and
//     skipped; Talent.onPotionUsed is real).
//
// NOT PORTED -- refused or skipped, never faked (see the .cpp):
//   * GameScene.selectItem(itemSelector) (:66) -- WndBag and the item selector
//     UI are unported, so drink() refuses there. useOn() is the callback body,
//     exposed so the ported behaviour stays reachable and testable;
//   * the null-item confirmation window (:92-115) -- WndOptions is unported;
//   * Sample, sprite.operate and GLog (:120-127) -- audio/VFX/UI only.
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

	// Java (:90-133): the item selector's onSelect(Item) callback body, minus
	// the null-item confirmation window (WndOptions is unported). Exposed
	// because GameScene.selectItem() cannot run headless.
	void useOn(actors::hero::Hero& hero, items::Item& item);

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:57-68). Refuses at the unported selector.
	//
	// SHADOW, not override: Potion::drink is non-virtual in the frozen base
	// (the same C++/Java difference ExoticPotion documents for isKnown()).
	// Calls written on PotionOfMastery dispatch here; a call through Potion*
	// binds Potion::drink.
	void drink(actors::hero::Hero* hero);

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
