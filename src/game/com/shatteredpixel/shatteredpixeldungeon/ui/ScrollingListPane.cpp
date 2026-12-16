// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.ScrollingListPane.
// See ScrollingListPane.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollingListPane.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: public ScrollingListPane() { super( new Component() ); }
ScrollingListPane::ScrollingListPane()
    : ScrollPane(spd::makeRef<watabou::noosa::ui::Component>()) {}

spd::Ref<ScrollingListPane> ScrollingListPane::create() {
	auto pane = spd::makeRef<ScrollingListPane>();
	pane->init();
	return pane;
}

// Java: @Override public void onClick( float x, float y ) (:42-49)
void ScrollingListPane::onClick(float x, float y) {
	for (const spd::Ref<ListItem>& item : clickable) {
		if (item && item->onClick(x, y)) break;
	}
}

// Java: public void addItem( Image icon, String iconText, String text )
void ScrollingListPane::addItem(spd::Ref<watabou::noosa::Image> icon,
                               const std::string& iconText,
                               const std::string& text) {
	addItem(ListItem::create(std::move(icon), iconText, text));
}

// Java: public void addItem( ListItem item ) (:55-59)
void ScrollingListPane::addItem(spd::Ref<ListItem> item) {
	content_->add(item);
	items.push_back(item);
	clickable.push_back(item);
	layout();
}

// Java: public void addTitle( String text ) (:61-66)
void ScrollingListPane::addTitle(const std::string& text) {
	spd::Ref<ListTitle> title = ListTitle::create(text);
	content_->add(title);
	items.push_back(title);
	layout();
}

// Java: @Override public synchronized void clear() (:68-72)
void ScrollingListPane::clear() {
	content_->clear();
	items.clear();
	clickable.clear();
}

// Java: @Override protected void layout() (:74-85)
void ScrollingListPane::layout() {
	ScrollPane::layout();

	float pos = 0;
	for (const spd::Ref<watabou::noosa::ui::Component>& item : items) {
		item->setRect(0, pos, width_, static_cast<float>(ITEM_HEIGHT));
		pos += item->height();
	}

	content_->setSize(width_, pos);
}

// ---------------------------------------------------------------- ListItem --

// Java: public ListItem( Image icon, String iconText, String text ) (:98-115)
ScrollingListPane::ListItem::ListItem(
    spd::Ref<watabou::noosa::Image> icon, const std::string& iconText,
    const std::string& text)
    : sourceIcon_(std::move(icon)),
      iconText_(iconText),
      labelText_(text),
      hasIconText_(!iconText.empty()) {}

spd::Ref<ScrollingListPane::ListItem> ScrollingListPane::ListItem::create(
    spd::Ref<watabou::noosa::Image> icon, const std::string& iconText,
    const std::string& text) {
	auto item = spd::makeRef<ListItem>(std::move(icon), iconText, text);
	item->init();
	return item;
}

// Java: @Override protected void createChildren() (:130-144)
void ScrollingListPane::ListItem::createChildren() {
	watabou::noosa::ui::Component::createChildren();
	if (listItemInitialized_) return;
	listItemInitialized_ = true;

	icon = spd::makeRef<watabou::noosa::Image>();
	add(icon);

	iconLabel = spd::makeRef<watabou::noosa::BitmapText>();
	add(iconLabel);

	label = spd::makeRef<RenderedTextBlock>(7);
	add(label);

	line = spd::makeRef<watabou::noosa::ColorBlock>(
	    1, 1, static_cast<int>(0xFF222222u));
	add(line);

	// The tail of Java's constructor.
	if (sourceIcon_ != nullptr) {
		icon->copy(*sourceIcon_);
	} else {
		remove(label);
		label = spd::makeRef<RenderedTextBlock>(9);
		add(label);
	}

	label->text(labelText_);

	if (hasIconText_) {
		iconLabel->text(iconText_);
		iconLabel->measure();
	}
}

// Java: @Override protected void layout() (:146-164)
void ScrollingListPane::ListItem::layout() {
	watabou::noosa::ui::Component::layout();

	icon->y = y_ + 1 + (height_ - 1 - icon->heightScaled()) / 2.0f;
	icon->x = x_ + (16 - icon->widthScaled()) / 2.0f;
	scenes::PixelScene::align(icon.get());

	iconLabel->x = icon->x + (icon->width - iconLabel->widthScaled()) / 2.0f;
	iconLabel->y =
	    icon->y + (icon->height - iconLabel->heightScaled()) / 2.0f + 0.5f;
	scenes::PixelScene::align(iconLabel.get());

	line->size(width_, 1);
	line->x = x_;
	line->y = y_;

	label->maxWidth(static_cast<int>(width_ - 16 - 1));
	label->setPos(x_ + 17, y_ + (height_ - label->height()) / 2.0f);
	scenes::PixelScene::align(label.get());
}

// Java: public boolean onClick( float x, float y ) (:117-119)
bool ScrollingListPane::ListItem::onClick(float, float) {
	return false;
}

// Java: public void hardlight( int color ) (:121-124)
void ScrollingListPane::ListItem::hardlight(int color) {
	iconLabel->hardlight(color);
	label->hardlight(color);
}

// Java: public void hardlightIcon( int color ) (:126-128)
void ScrollingListPane::ListItem::hardlightIcon(int color) {
	icon->hardlight(color);
}

// --------------------------------------------------------------- ListTitle --

// Java: public ListTitle( String title ) (:172-175)
ScrollingListPane::ListTitle::ListTitle(const std::string& title)
    : title_(title) {}

spd::Ref<ScrollingListPane::ListTitle> ScrollingListPane::ListTitle::create(
    const std::string& title) {
	auto item = spd::makeRef<ListTitle>(title);
	item->init();
	return item;
}

// Java: @Override protected void createChildren() (:177-186)
void ScrollingListPane::ListTitle::createChildren() {
	watabou::noosa::ui::Component::createChildren();
	if (listTitleInitialized_) return;
	listTitleInitialized_ = true;

	label = spd::makeRef<RenderedTextBlock>(9);
	label->hardlight(Window::TITLE_COLOR);
	add(label);

	line = spd::makeRef<watabou::noosa::ColorBlock>(
	    1, 1, static_cast<int>(0xFF222222u));
	add(line);

	// The tail of Java's constructor.
	label->text(title_);
}

// Java: @Override protected void layout() (:188-199)
void ScrollingListPane::ListTitle::layout() {
	watabou::noosa::ui::Component::layout();

	line->size(width_, 1);
	line->x = x_;
	line->y = y_;

	label->maxWidth(static_cast<int>(width_ - 1));
	label->setPos((width_ - label->width()) / 2.0f,
	              y_ + (height_ - label->height()) / 2.0f);
	scenes::PixelScene::align(label.get());
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
