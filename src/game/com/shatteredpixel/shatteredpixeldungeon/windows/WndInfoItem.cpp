// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoItem.
// See WndInfoItem.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"

#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

// Java: private static WndInfoItem INSTANCE;
WndInfoItem* WndInfoItem::INSTANCE = nullptr;

// Java: public WndInfoItem( Heap heap )
WndInfoItem::WndInfoItem(items::Heap& heap) : Window() {
	if (INSTANCE != nullptr) {
		INSTANCE->hide();
	}
	INSTANCE = this;

	// Java: if (heap.type == Heap.Type.HEAP) fillFields( heap.peek() );
	//       else fillFields( heap );
	if (heap.type == items::Heap::Type::HEAP) {
		fillFields(heap.peek());
	} else {
		fillFields(heap);
	}
}

// Java: public WndInfoItem( Item item )
WndInfoItem::WndInfoItem(spd::Ref<items::Item> item)
    : WndInfoItem(std::move(item), false) {}

// Port-only: WndUseItem passes true (Java's `this instanceof WndUseItem`).
WndInfoItem::WndInfoItem(spd::Ref<items::Item> item, bool useItemLayout)
    : Window() {
	useItemLayout_ = useItemLayout;
	if (INSTANCE != nullptr) {
		INSTANCE->hide();
	}
	INSTANCE = this;

	fillFields(std::move(item));
}

WndInfoItem::~WndInfoItem() {
	if (INSTANCE == this) {
		INSTANCE = nullptr;
	}
}

// Java: @Override public void hide()
void WndInfoItem::hide() {
	Window::hide();
	if (INSTANCE == this) {
		INSTANCE = nullptr;
	}
}

// Java: private void fillFields( Heap heap )
void WndInfoItem::fillFields(items::Heap& heap) {
	// Java: IconTitle titlebar = new IconTitle( heap );
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>(heap);
	// Java: titlebar.color( TITLE_COLOR );
	titlebar->color(TITLE_COLOR);

	// Java: RenderedTextBlock txtInfo =
	//           PixelScene.renderTextBlock( heap.info(), 6 );
	spd::Ref<ui::RenderedTextBlock> txtInfo =
	    spd::makeRef<ui::RenderedTextBlock>(heap.info().str(), 6);

	layoutFields(titlebar, txtInfo);
}

// Java: private void fillFields( Item item )
void WndInfoItem::fillFields(spd::Ref<items::Item> item) {
	// Java: int color = TITLE_COLOR;
	//       if (item.levelKnown && item.level() > 0) color = ItemSlot.UPGRADED;
	//       else if (item.levelKnown && item.level() < 0) color = ItemSlot.DEGRADED;
	int color = TITLE_COLOR;
	if (item->levelKnown && item->level() > 0) {
		color = ui::ItemSlot::UPGRADED;
	} else if (item->levelKnown && item->level() < 0) {
		color = ui::ItemSlot::DEGRADED;
	}

	// Java: IconTitle titlebar = new IconTitle( item );
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>(item);
	// Java: titlebar.color( color );
	titlebar->color(color);

	// Java: RenderedTextBlock txtInfo =
	//           PixelScene.renderTextBlock( item.info(), 6 );
	spd::Ref<ui::RenderedTextBlock> txtInfo =
	    spd::makeRef<ui::RenderedTextBlock>(item->info().str(), 6);

	layoutFields(titlebar, txtInfo);
}

// Java: private void layoutFields(IconTitle title, RenderedTextBlock info)
void WndInfoItem::layoutFields(spd::Ref<IconTitle> title,
                              spd::Ref<ui::RenderedTextBlock> info) {
	// Java: int width = WIDTH_MIN;
	int width = WIDTH_MIN;

	// Java: info.maxWidth(width);
	info->maxWidth(width);

	// Java: while (PixelScene.landscape()
	//               && info.height() > 100
	//               && width < WIDTH_MAX) {
	//           width += 20;
	//           info.maxWidth(width);
	//       }
	while (scenes::PixelScene::landscape() && info->height() > 100.0f &&
	       width < WIDTH_MAX) {
		width += 20;
		info->maxWidth(width);
	}

	// Java: if (this instanceof WndUseItem) title.setRect( 0, 0, width-16, 0 );
	//       else title.setRect( 0, 0, width, 0 );
	if (useItemLayout_) {
		title->setRect(0.0f, 0.0f, static_cast<float>(width - 16), 0.0f);
	} else {
		title->setRect(0.0f, 0.0f, static_cast<float>(width), 0.0f);
	}
	add(title);

	// Java: info.setPos(title.left(), title.bottom() + GAP);
	info->setPos(title->left(), title->bottom() + GAP);
	add(info);

	// Java: resize( width, (int)(info.bottom() + 2) );
	resize(width, static_cast<int>(info->bottom() + 2.0f));
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
