// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoItem (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndInfoItem.java
//
// WHAT THIS IS: the item/heap description window. It shows an IconTitle with
// the item sprite and title (coloured by upgrade state) and the wrapped info
// text; in landscape the column widens in 20 px steps while the text is taller
// than 100 px. Only one instance can appear at a time; constructing a new one
// hides the old one (Java's static INSTANCE).
//
// PORT NOTES
//   * Java's `this instanceof WndUseItem` cannot be a virtual call in C++:
//     layoutFields() runs from the base constructor, where the dynamic type is
//     still WndInfoItem. WndUseItem passes useItemLayout=true to the protected
//     constructor instead, so it reserves 16 px for its journal button.
//   * INSTANCE is a non-owning raw pointer here. Java's static field keeps the
//     window alive; in C++ the scene owns it, so the pointer is cleared by
//     hide() and by the destructor (never left dangling).
//   * RenderedTextBlock is constructed directly rather than through
//     PixelScene::renderTextBlock (whose C++ seam returns BitmapText).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndInfoItem : public ui::Window {
public:
	// Java: public WndInfoItem( Heap heap )
	explicit WndInfoItem(items::Heap& heap);
	// Java: public WndInfoItem( Item item )
	explicit WndInfoItem(spd::Ref<items::Item> item);

	~WndInfoItem() override;

	// Java: @Override public void hide()
	void hide() override;

protected:
	// Port-only: the WndUseItem constructor passes true so layoutFields()
	// reserves the journal button's 16 px (Java's `this instanceof WndUseItem`).
	WndInfoItem(spd::Ref<items::Item> item, bool useItemLayout);

	// Java: private static final float GAP = 2;
	static constexpr float GAP = 2.0f;
	// Java: private static final int WIDTH_MIN = 120; WIDTH_MAX = 220;
	static constexpr int WIDTH_MIN = 120;
	static constexpr int WIDTH_MAX = 220;

	// Java: private void layoutFields(IconTitle title, RenderedTextBlock info)
	void layoutFields(spd::Ref<IconTitle> title,
	                  spd::Ref<ui::RenderedTextBlock> info);

private:
	void fillFields(items::Heap& heap);
	void fillFields(spd::Ref<items::Item> item);

	// Port-only: true when the window is (or is constructed as) WndUseItem.
	bool useItemLayout_ = false;

	// Java: private static WndInfoItem INSTANCE;
	static WndInfoItem* INSTANCE;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
