// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndUpgrade (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndUpgrade.java
//
// WHAT THIS IS: the upgrade/imbue confirmation window -- a title, a
// description, side-by-side sprites of the item at its current level and at
// +1, then one stat row per relevant property (damage, blocking, weight,
// durability, wand charges, ring stats, ...) with the current and next values,
// warning messages for identification/curse/enchantment loss, and
// Upgrade/Cancel buttons.
//
// PORT NOTES / SEAMS
//   * The title is WndTitledMessage's TextTitleBar: Java builds an
//     IconTitle(new ItemSprite(upgrader), title), but this window draws the
//     title text without the upgrader sprite.
//   * RenderedTextBlock is replaced by BitmapText.
//   * Reflection.newInstance(wandClass) has no direct C++ form. The staff's
//     wandClass() returns a MessageClass; the port resolves that binary name
//     through the save registry and falls back to the staff itself when the
//     wand is not registered.
//   * Languages is not ported: the Chinese '~' replacement checks the language
//     code ("zh"/"zh-hant") through Messages::languageCode().
//   * getItemSelector() returns ScrollOfUpgrade::getSelector(force) directly.
//     MagicalInfusion::getSelector() returns the spell itself in this tree
//     (InventorySpell carries the selector logic), so a small ItemSelector
//     adapter forwards to its textPrompt()/itemSelectable()/onSelect().
//   * Cancel/Back re-show the upgrader's item selector, exactly like Java.
//     The port copies the upgrader and `force` before hide(), because hide()
//     may destroy this window (Java's GC keeps the objects alive).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndUpgrade : public ui::Window {
public:
	WndUpgrade(spd::Ref<items::Item> upgrader,
	           spd::Ref<items::Item> toUpgrade, bool force);

	void update() override;
	void onBackPressed() override;

	spd::Ref<WndBag::ItemSelector> getItemSelector();

private:
	// Java: private static final int WIDTH = 120; GAP = 2; ITEMSLOT_SIZE = 18;
	static constexpr int WIDTH = 120;
	static constexpr int GAP = 2;
	static constexpr int ITEMSLOT_SIZE = 18;

	static constexpr float COL_1 = WIDTH / 4.0f;
	static constexpr float COL_2 = 5.0f * WIDTH / 8.0f;
	static constexpr float COL_3 = 7.0f * WIDTH / 8.0f;

	float fillFields(const std::string& title, const std::string& msg1,
	                 const std::string& msg2, float bottom);
	float addMessage(const std::string& text, int color, float bottom);

	spd::Ref<items::Item> upgrader_;
	bool force_ = false;

	spd::Ref<ui::RedButton> btnUpgrade;
	spd::Ref<ui::RedButton> btnCancel;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
