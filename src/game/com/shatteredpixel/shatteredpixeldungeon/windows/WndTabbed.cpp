// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndTabbed.
// See WndTabbed.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTabbed.h"

#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

// Java's anonymous Signal.Listener<KeyEvent> in the WndTabbed constructor.
// Kept alive by tabListener_ because Signal listeners are spd::Ref-owned.
class WndTabbed::TabKeyListener
    : public watabou::input::KeyEvent::Listener {
public:
	explicit TabKeyListener(WndTabbed* owner) : owner_(owner) {}

	void invalidate() { owner_ = nullptr; }

	bool onSignal(
	    const spd::Ref<watabou::input::KeyEvent>& keyEvent) override {
		if (owner_ == nullptr || !keyEvent) return false;
		if (!keyEvent->pressed &&
		    watabou::input::KeyBindings::getActionForKey(*keyEvent) ==
		        SPDAction::CYCLE()) {
			int idx = owner_->indexOfSelected();
			idx++;
			if (idx >= static_cast<int>(owner_->tabs.size())) idx = 0;
			if (!owner_->tabs.empty()) {
				owner_->tabs[static_cast<size_t>(idx)]->onClick();
			}
			return true;
		}
		return false;
	}

private:
	WndTabbed* owner_;
};

WndTabbed::WndTabbed()
    : ui::Window(0, 0, Chrome::get(Chrome::Type::TAB_SET)) {
	tabListener_ = spd::makeRef<TabKeyListener>(this);
	watabou::input::KeyEvent::addKeyListener(tabListener_);
}

WndTabbed::~WndTabbed() {
	// The listener holds a raw WndTabbed pointer: never let it outlive us.
	if (tabListener_) {
		static_cast<TabKeyListener*>(tabListener_.get())->invalidate();
		watabou::input::KeyEvent::removeKeyListener(tabListener_);
		tabListener_ = nullptr;
	}
}

void WndTabbed::destroy() {
	if (tabListener_) {
		static_cast<TabKeyListener*>(tabListener_.get())->invalidate();
		watabou::input::KeyEvent::removeKeyListener(tabListener_);
		tabListener_ = nullptr;
	}
	ui::Window::destroy();
}

void WndTabbed::resize(int w, int h) {
	// Java (WndTabbed.java:103-138): windowCamera_ height includes
	// tabHeight() so tabs below the chrome pass Camera::hitTest() instead of
	// falling through to the WindowBlocker and closing the window.
	width_ = w;
	height_ = h;

	chrome->size(static_cast<float>(w + chrome->marginHor()),
	             static_cast<float>(h + chrome->marginVer()));

	const float zoom = scenes::PixelScene::uiCamera
	                       ? scenes::PixelScene::uiCamera->zoom
	                       : scenes::PixelScene::defaultZoom;
	windowCamera_->zoom = zoom;
	windowCamera_->resize(static_cast<int>(chrome->width),
	                      chrome->marginTop() + height_ + tabHeight());
	windowCamera_->scroll.set(chrome->x, chrome->y);

	const int screenW = watabou::noosa::Game::width;
	const int screenH = watabou::noosa::Game::height;
	const int diffX = static_cast<int>(
	    static_cast<float>(screenW) - windowCamera_->screenWidthF());
	const int diffY = static_cast<int>(
	    static_cast<float>(screenH) - windowCamera_->screenHeightF());

	windowCamera_->x = static_cast<int>(
	    static_cast<float>(diffX / 2) +
	    static_cast<float>(xOffset_) * zoom);
	windowCamera_->y = static_cast<int>(
	    static_cast<float>(diffY / 2) +
	    static_cast<float>(yOffset_) * zoom);

	shadow->boxRect(static_cast<float>(windowCamera_->x) / zoom,
	                static_cast<float>(windowCamera_->y) / zoom,
	                chrome->width, chrome->height);

	const int blockerW = scenes::PixelScene::uiCamera
	                         ? scenes::PixelScene::uiCamera->width
	                         : screenW;
	const int blockerH = scenes::PixelScene::uiCamera
	                         ? scenes::PixelScene::uiCamera->height
	                         : screenH;
	blocker->x = 0.0f;
	blocker->y = 0.0f;
	blocker->width = static_cast<float>(blockerW);
	blocker->height = static_cast<float>(blockerH);
	blocker->camera_ = scenes::PixelScene::uiCamera
	                       ? scenes::PixelScene::uiCamera.get()
	                       : watabou::noosa::Camera::main.get();

	// Keep the tabs alive while they are detached from the group.
	std::vector<spd::Ref<Tab>> tabsCopy(this->tabs);
	for (const spd::Ref<Tab>& tab : tabsCopy) {
		remove(tab);
	}
	this->tabs.clear();

	for (const spd::Ref<Tab>& tab : tabsCopy) {
		add(tab);
	}
}

spd::Ref<WndTabbed::Tab> WndTabbed::add(spd::Ref<Tab> tab) {
	if (!tab) return tab;

	// C++ two-phase construction: Java's constructor already ran
	// createChildren(), so finish construction the first time a tab is added.
	tab->init();

	tab->setPos(tabs.empty() ? -static_cast<float>(chrome->marginLeft()) + 1.0f
	                         : tabs.back()->right(),
	            static_cast<float>(height_));
	tab->select(tab->selected);
	watabou::noosa::Group::add(tab);

	tabs.push_back(tab);
	return tab;
}

void WndTabbed::select(int index) {
	if (index < 0 || index >= static_cast<int>(tabs.size())) {
		// Java would throw IndexOutOfBoundsException; an empty tab list is
		// the only reachable case in this build.
		return;
	}
	select(tabs[static_cast<size_t>(index)].get());
}

void WndTabbed::select(Tab* tab) {
	if (tab != selected) {
		for (const spd::Ref<Tab>& t : tabs) {
			if (t.get() == selected) {
				t->select(false);
			} else if (t.get() == tab) {
				t->select(true);
			}
		}
		selected = tab;
	}
}

void WndTabbed::layoutTabs() {
	if (tabs.empty()) return;

	// Java: subtract two as that horizontal space is transparent at the bottom.
	const int fullWidth = width_ + chrome->marginHor() - 2;
	const float numTabs = static_cast<float>(tabs.size());
	const float tabWidth =
	    (static_cast<float>(fullWidth) - (numTabs - 1.0f)) / numTabs;

	float pos = -static_cast<float>(chrome->marginLeft()) + 1.0f;
	for (const spd::Ref<Tab>& tab : tabs) {
		tab->setSize(tabWidth, static_cast<float>(tabHeight()));
		tab->setPos(pos, static_cast<float>(height_));
		pos = tab->right() + 1.0f;
		scenes::PixelScene::align(tab.get());
	}
}

int WndTabbed::tabHeight() {
	return 25;
}

void WndTabbed::onClick(Tab* tab) {
	select(tab);
}

int WndTabbed::indexOfSelected() const {
	for (size_t i = 0; i < tabs.size(); ++i) {
		if (tabs[i].get() == selected) return static_cast<int>(i);
	}
	return -1;
}

// ---------------------------------------------------------------- Tab

WndTabbed::Tab::Tab(WndTabbed* owner) : owner_(owner) {}

void WndTabbed::Tab::createChildren() {
	if (tabInitialized_) return;
	tabInitialized_ = true;
	ui::Button::createChildren();
}

void WndTabbed::Tab::layout() {
	ui::Button::layout();
	if (bg) {
		bg->x = x_;
		bg->y = y_;
		bg->size(width_, height_);
	}
}

void WndTabbed::Tab::select(bool value) {
	selected = value;

	if (bg) {
		remove(bg);
	}
	bg = Chrome::get(selected ? Chrome::Type::TAB_SELECTED
	                          : Chrome::Type::TAB_UNSELECTED);
	addToBack(bg);

	layout();
}

void WndTabbed::Tab::onClick() {
	if (!selected) {
		// Java: Sample.INSTANCE.play(Assets.Sounds.CLICK, 0.7f, 0.7f, 1.2f).
		// The port's Sample has one volume (not left/right), so 0.7 is the
		// volume and 1.2 the pitch.
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK, 0.7f,
		                                       1.2f);
		if (owner_ != nullptr) owner_->onClick(this);
	}
}

std::string WndTabbed::Tab::hoverText() {
	return std::string();
}

// ---------------------------------------------------------- LabeledTab

WndTabbed::LabeledTab::LabeledTab(WndTabbed* owner, const std::string& label)
    : Tab(owner), labelText_(label) {}

void WndTabbed::LabeledTab::createChildren() {
	Tab::createChildren();
	if (labelInitialized_) return;
	labelInitialized_ = true;

	btLabel_ = scenes::PixelScene::renderTextBlock(labelText_, 9);
	add(btLabel_);
}

void WndTabbed::LabeledTab::layout() {
	Tab::layout();
	if (!btLabel_) return;

	btLabel_->x = x_ + (width_ - btLabel_->widthScaled()) / 2.0f;
	btLabel_->y = y_ + (height_ - btLabel_->heightScaled()) / 2.0f -
	              (selected ? 1.0f : 3.0f);
	scenes::PixelScene::align(btLabel_.get());
}

void WndTabbed::LabeledTab::select(bool value) {
	Tab::select(value);
	if (btLabel_) btLabel_->alpha(selected ? 1.0f : 0.6f);
}

// ------------------------------------------------------------- IconTab

WndTabbed::IconTab::IconTab(WndTabbed* owner, spd::Ref<watabou::noosa::Image> icon)
    : Tab(owner),
      sourceIcon_(std::move(icon)),
      defaultFrame_(sourceIcon_ ? sourceIcon_->frame()
                                : watabou::utils::RectF()) {}

void WndTabbed::IconTab::createChildren() {
	Tab::createChildren();
	if (iconInitialized_) return;
	iconInitialized_ = true;

	icon = spd::makeRef<watabou::noosa::Image>();
	if (sourceIcon_) icon->copy(*sourceIcon_);
	add(icon);
}

void WndTabbed::IconTab::layout() {
	Tab::layout();
	if (!icon) return;

	icon->frame(defaultFrame_);
	icon->x = x_ + (width_ - icon->width) / 2.0f;
	icon->y = y_ + (height_ - icon->height) / 2.0f - 1.0f;
	if (!selected) {
		icon->y -= 2.0f;
		// If some of the icon is going into the window, cut it off.
		if (icon->y < y_ + static_cast<float>(CUT)) {
			watabou::utils::RectF frame = icon->frame();
			const int textureHeight =
			    icon->texture ? icon->texture->height() : 1;
			frame.top += (y_ + static_cast<float>(CUT) - icon->y) /
			             static_cast<float>(textureHeight);
			icon->frame(frame);
			icon->y = y_ + static_cast<float>(CUT);
		}
	}
	scenes::PixelScene::align(icon.get());
}

void WndTabbed::IconTab::select(bool value) {
	Tab::select(value);
	if (icon) icon->alpha(selected ? 1.0f : 0.6f);
}

namespace {

const bool kRegisteredWndTabbed =
	SPD_REGISTER_WINDOW(WndTabbed::JAVA_NAME, WndTabbed);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
