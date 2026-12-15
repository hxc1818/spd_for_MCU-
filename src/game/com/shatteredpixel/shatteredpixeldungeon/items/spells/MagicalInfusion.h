// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// MagicalInfusion (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   MagicalInfusion.java (119 lines):
//
//   * the instance initializer (:37-44): unique and talentFactor = 2;
//   * usableOnItem() (:47-49): only upgradable items;
//   * onItemSelected() (:51-55): opens WndUpgrade -- the window is unported,
//     so it refuses loudly; the window's non-UI logic is reShowSelector(),
//     getSelector(), useAnimation() and upgradeItem() below;
//   * reShowSelector()/getSelector() (:57-66), useAnimation() (:68-78) and
//     upgradeItem() (:80-102);
//   * value()/energyVal() (:104-112).
//
// GETSELECTOR: Java returns WndBag.ItemSelector. WndBag is unported, so the
// port returns the spell itself: textPrompt()/itemSelectable()/onSelect() are
// the selector's logic (InventorySpell).
//
// NOT PORTED: GameScene.show(WndUpgrade), Sample audio, HeroSprite operate,
// Catalog, Badges, GLog, and the nested Recipe (Recipe is unported).
//
// BUNDLE: MagicalInfusion adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/InventorySpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

class MagicalInfusion : public InventorySpell {
public:
	// Java's instance initializer (:37-44).
	MagicalInfusion();
	~MagicalInfusion() override = default;

	// Java (:47-49). protected in Java; public here.
	bool usableOnItem(Item& item) override;

	// Java (:51-55). LOUD REFUSAL at the WndUpgrade window.
	void onItemSelected(Item& item) override;

	// Java (:57-60).
	void reShowSelector();
	// Java (:62-66), reduced (see the header note).
	MagicalInfusion& getSelector();

	// Java (:68-78).
	void useAnimation();

	// Java (:80-102). Returns the upgraded item (Java reassigns `item`; every
	// ported upgrade() override returns *this, so the reference is unchanged).
	Item& upgradeItem(Item& item);

	// Java (:104-107) / (:109-112).
	int value() override;
	int energyVal() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
