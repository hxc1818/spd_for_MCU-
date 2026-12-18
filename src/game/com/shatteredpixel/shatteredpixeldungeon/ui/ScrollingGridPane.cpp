// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.ScrollingGridPane.
// See ScrollingGridPane.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollingGridPane.h"

#include <algorithm>

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: public ScrollingGridPane() { super( new Component() ); }
ScrollingGridPane::ScrollingGridPane()
    : ScrollPane(spd::makeRef<watabou::noosa::ui::Component>()) {}

spd::Ref<ScrollingGridPane> ScrollingGridPane::create() {
	auto pane = spd::makeRef<ScrollingGridPane>();
	pane->init();
	return pane;
}

// Java: @Override public void onClick( float x, float y ) (:45-52)
void ScrollingGridPane::onClick(float x, float y) {
	for (const Entry& entry : entries) {
		if (!entry.isHeader && entry.gridItem &&
		    entry.gridItem->onClick(x, y)) {
			break;
		}
	}
}

// Java: public void addItem( ScrollingGridPane.GridItem item ) (:54-57)
void ScrollingGridPane::addItem(spd::Ref<GridItem> item) {
	content_->add(item);
	Entry entry;
	entry.item = item;
	entry.gridItem = item;
	entries.push_back(entry);
}

// Java: public void addHeader( String text ) (:59-61)
void ScrollingGridPane::addHeader(const std::string& text) {
	addHeader(text, 7, false);
}

// Java: public void addHeader( String text, int size, boolean center ) (:63-67)
void ScrollingGridPane::addHeader(const std::string& text, int size,
                                  bool center) {
	spd::Ref<GridHeader> header = GridHeader::create(text, size, center);
	content_->add(header);
	Entry entry;
	entry.item = header;
	entry.header = header;
	entry.isHeader = true;
	entries.push_back(entry);
}

// Java: @Override public synchronized void clear() (:69-74)
void ScrollingGridPane::clear() {
	content_->clear();
	entries.clear();
	separators.clear();
}

// Java: @Override protected void layout() (:76-166)
void ScrollingGridPane::layout() {
	float left = 0;
	float top = 0;

	int sepsUsed = 0;

	// Helps lay out multiple grid groups on one line.
	bool freshRow = true;          // previous group is still on its first row
	bool lastWasSmallheader = false;  // last element was a header on its own
	float widthThisGroup = 0;       // width of the current group (min 3 items)

	for (std::size_t i = 0; i < entries.size(); i++) {
		const Entry& entry = entries[i];
		if (entry.isHeader) {
			GridHeader& item = *entry.header;
			// Two smaller headers can end up next to each other when a group
			// has no items, so treat it as if it had grid items.
			if (left > 0 || lastWasSmallheader) {
				// Multiple headers share a row if their groups are small,
				// with a minimum space of three items.
				const float spacing =
				    std::max(0.0f, static_cast<float>(MIN_GROUP_SIZE) -
				                       widthThisGroup);
				const float spaceLeft = width_ - (left + spacing);
				int spaceReq = 0;
				for (std::size_t j = i + 1; j < entries.size(); j++) {
					if (!entries[j].isHeader) {
						spaceReq += ITEM_SIZE + 1;
					} else {
						break;
					}
				}
				spaceReq = std::max(spaceReq, MIN_GROUP_SIZE);
				if (!item.center && freshRow && spaceLeft >= spaceReq) {
					left = left + spacing;
					top -= item.height() + 1;
					spd::Ref<watabou::noosa::ColorBlock> sep;
					if (separators.size() >
					    static_cast<std::size_t>(sepsUsed)) {
						sep = separators[static_cast<std::size_t>(sepsUsed++)];
					} else {
						sep = spd::makeRef<watabou::noosa::ColorBlock>(
						    1, 1, static_cast<int>(0xFF222222u));
						separators.push_back(sep);
						content_->add(sep);
						sepsUsed++;
					}
					sep->size(1, item.height() + 1 + ITEM_SIZE);
					sep->x = left - 1;
					sep->y = top;
				} else {
					left = 0;
					top += ITEM_SIZE + 2;
					freshRow = true;
				}
			}
			item.setRect(left, top, width_, item.height());
			top += item.height() + 1;
			widthThisGroup = 0;

			lastWasSmallheader = !item.center;
		}
		if (!entry.isHeader) {
			GridItem& item = *entry.gridItem;
			if (left + ITEM_SIZE > width_) {
				left = 0;
				widthThisGroup = 0;
				top += ITEM_SIZE + 1;
				freshRow = false;
			}
			item.setRect(left, top, ITEM_SIZE, ITEM_SIZE);
			left += ITEM_SIZE + 1;
			widthThisGroup += ITEM_SIZE + 1;
			lastWasSmallheader = false;
		}
	}
	if (left > 0) {
		left = 0;
		top += ITEM_SIZE + 1;
	}

	while (separators.size() > static_cast<std::size_t>(sepsUsed)) {
		spd::Ref<watabou::noosa::ColorBlock> sep =
		    separators[static_cast<std::size_t>(sepsUsed)];
		content_->remove(sep);
		separators.erase(separators.begin() + sepsUsed);
	}

	content_->setSize(width_, top);
	ScrollPane::layout();
}

// --------------------------------------------------------------- GridItem --

// Java: public GridItem( Image icon ) (:176-186)
ScrollingGridPane::GridItem::GridItem(spd::Ref<watabou::noosa::Image> icon,
                                     bool itemSprite)
    : sourceIcon_(std::move(icon)), sourceIsItemSprite_(itemSprite) {}

spd::Ref<ScrollingGridPane::GridItem> ScrollingGridPane::GridItem::create(
    spd::Ref<watabou::noosa::Image> icon) {
	auto item = spd::makeRef<GridItem>(std::move(icon), false);
	item->init();
	return item;
}

// Port-only: the `icon instanceof ItemSprite` branch of Java's constructor.
spd::Ref<ScrollingGridPane::GridItem> ScrollingGridPane::GridItem::create(
    spd::Ref<sprites::ItemSprite> icon) {
	auto item = spd::makeRef<GridItem>(std::move(icon), true);
	item->init();
	return item;
}

// Java: public void addSecondIcon( Visual icon ) (:188-192)
void ScrollingGridPane::GridItem::addSecondIcon(
    spd::Ref<watabou::noosa::Visual> icon) {
	secondIcon = std::move(icon);
	add(secondIcon);
	layout();
}

// Java: public void hardLightBG( float r, float g, float b ) (:194-196)
void ScrollingGridPane::GridItem::hardLightBG(float r, float g, float b) {
	if (bg) bg->hardlight(r, g, b);
}

// Java: public boolean onClick( float x, float y ) (:198-200)
bool ScrollingGridPane::GridItem::onClick(float, float) {
	return false;
}

// Java: @Override protected void createChildren() (:202-206)
void ScrollingGridPane::GridItem::createChildren() {
	watabou::noosa::ui::Component::createChildren();
	if (gridItemInitialized_) return;
	gridItemInitialized_ = true;

	bg = spd::makeRef<watabou::noosa::ColorBlock>(
	    1, 1, static_cast<int>(0x9953564Du));
	add(bg);

	// The rest of Java's constructor.
	if (sourceIsItemSprite_) {
		auto typedIcon = spd::makeRef<sprites::ItemSprite>();
		// Java: this.icon.copy(icon) dispatches to ItemSprite.copy, which
		// carries the glow across via `other instanceof ItemSprite`. C++ has
		// no RTTI, so the bool records Java's instanceof result at the call
		// site (the typed create() overload, or a caller that already knows
		// its icon is an ItemSprite) and the downcast below is checked by
		// construction.
		if (sourceIcon_) {
			typedIcon->copy(static_cast<sprites::ItemSprite&>(*sourceIcon_));
		}
		icon = typedIcon;
	} else {
		icon = spd::makeRef<watabou::noosa::Image>();
		if (sourceIcon_) icon->copy(*sourceIcon_);
	}
	add(icon);
}

// Java: @Override protected void layout() (:208-224)
void ScrollingGridPane::GridItem::layout() {
	watabou::noosa::ui::Component::layout();

	if (bg) {
		bg->x = x_;
		bg->y = y_;
		bg->size(width_, height_);
	}

	if (icon) {
		icon->y = y_ + (height_ - icon->heightScaled()) / 2.0f;
		icon->x = x_ + (width_ - icon->widthScaled()) / 2.0f;
		scenes::PixelScene::align(icon.get());
	}

	if (secondIcon) {
		secondIcon->x = x_ + width_ - secondIcon->widthScaled();
		secondIcon->y = y_;
	}
}

// ------------------------------------------------------------- GridHeader --

// Java: public GridHeader( String text, int size, boolean center ) (:237-244)
ScrollingGridPane::GridHeader::GridHeader(const std::string& text, int size,
                                         bool center)
    : center(center), label_(text), size_(size) {}

// Java: public GridHeader( String text ) (:233-235)
spd::Ref<ScrollingGridPane::GridHeader> ScrollingGridPane::GridHeader::create(
    const std::string& text) {
	return create(text, 7, false);
}

spd::Ref<ScrollingGridPane::GridHeader> ScrollingGridPane::GridHeader::create(
    const std::string& text, int size, bool center) {
	auto header = spd::makeRef<GridHeader>(text, size, center);
	header->init();
	return header;
}

// Java: @Override protected void createChildren() (:246-249)
void ScrollingGridPane::GridHeader::createChildren() {
	watabou::noosa::ui::Component::createChildren();
	if (gridHeaderInitialized_) return;
	gridHeaderInitialized_ = true;

	text = spd::makeRef<RenderedTextBlock>(size_);
	add(text);

	// The tail of Java's constructor.
	text->text(label_);
	// Java overrides height(); the port keeps height_ in sync instead.
	height_ = text->height() + (center ? 3.0f : 2.0f);
}

// Java: @Override protected void layout() (:251-263)
void ScrollingGridPane::GridHeader::layout() {
	watabou::noosa::ui::Component::layout();

	if (center) {
		text->align(RenderedTextBlock::CENTER_ALIGN);
		text->maxWidth(static_cast<int>(width_));
		text->setPos(x_ + (width_ - text->width()) / 2.0f, y_ + 1);
	} else {
		text->maxWidth(static_cast<int>(width_));
		text->setPos(x_, y_ + 1);
	}

	height_ = text->height() + (center ? 3.0f : 2.0f);
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
