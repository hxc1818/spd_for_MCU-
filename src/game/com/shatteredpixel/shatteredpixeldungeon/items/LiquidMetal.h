// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// LiquidMetal (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   LiquidMetal.java (245 lines):
//
//   * the instance initialiser (:50-58): stackable, defaultAction = APPLY,
//     bones = true. `image = ItemSpriteSheet.LIQUID_METAL` is an unported
//     asset id, so image_ keeps Item's default (the Dagger policy);
//   * actions() (:62-67) and execute(APPLY)'s structure (:69-80);
//   * onThrow() (:82-98): the well/pit branch runs Item::onThrow; the other
//     branch presses the cell (Level::pressCell is ported). The shatter log,
//     sound and splash are skipped (GLog/Sample/Splash are unported);
//   * isUpgradable()/isIdentified() (:100-108) and value() (:110-113), one
//     per unit.
//
// THE SELECTOR: execute(APPLY) calls GameScene.selectItem(itemSelector)
// (:77), exactly Java. The anonymous WndBag.ItemSelector (:115-189) is kept as
// plain methods (textPrompt/itemSelectable/onSelect) and selectItem() builds
// the adapter that forwards them to the real WndBag::ItemSelector, the
// InventoryScroll pattern.
//
// PORT NOTE: onThrow()'s shatter branch now runs Java's GLog/Sample/Splash
// calls (all three are ported).
//
// NOT PORTED: the nested Recipe (:191-243). MissileWeapon$UpgradedSetTracker
// is ported now (MissileWeapon.h), but Recipe itself (the base class and the
// alchemy table sampleOutput() shares) is still unported, and this class's
// implementation lives in LiquidMetal.cpp. The class is omitted rather than
// half-ported; a caller cannot silently get a wrong result. The tracker put
// its brew() does is available for the future port.
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class LiquidMetal : public Item {
public:
	const char* javaClassName() const override;

	// Java (:60).
	static constexpr const char* AC_APPLY = "APPLY";

	// Java's instance initialiser (:50-58).
	LiquidMetal();
	~LiquidMetal() override = default;

	// Java (:62-67).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:69-80).
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Item::execute;

	// Java's anonymous WndBag.ItemSelector (:115-189), kept as plain methods
	// (the InventoryScroll pattern). onSelect( null ) does nothing.
	spd::String textPrompt();
	bool itemSelectable(Item& item);
	void onSelect(Item* item);

	// Java: GameScene.selectItem(itemSelector).
	void selectItem();

	// Java (:82-98). Public here although Java declares it protected: Item's
	// override is public in the port (the Potion/Bomb convention).
	void onThrow(int32_t cell) override;

	// Java (:100-103).
	bool isUpgradable() override;

	// Java (:105-108).
	bool isIdentified() override;

	// Java (:110-113).
	int value() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
