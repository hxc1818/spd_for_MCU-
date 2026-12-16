// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.RadialMenu.
// See RadialMenu.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RadialMenu.h"

#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CircleArc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/watabou/input/ControllerHandler.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/ui/Cursor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::ColorBlock;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;

// Java: TextureCache.get( Assets.Interfaces.RADIAL_MENU ). When the HAL asset
// loader is absent the deterministic placeholder below keeps Java's four
// source regions outlined; the region rectangles (and therefore every Image
// frame) are exact either way.
const spd::Ref<Texture>& radialMenuAtlas() {
	static spd::Ref<Texture> atlas =
	    Texture::get(Assets::Interfaces::RADIAL_MENU);
	if (atlas != nullptr) return atlas;

	static spd::Ref<Texture> fallback;
	if (fallback == nullptr) {
		auto bitmap = spd::makeRef<Bitmap>(440, 220, 0xFF202020u);

		const int rects[4][4] = {
		    {0, 0, 200, 200},    // outer, large
		    {340, 0, 120, 120},  // inner, large
		    {200, 0, 140, 140},  // outer, small
		    {340, 120, 90, 90},  // inner, small
		};
		for (int i = 0; i < 4; i++) {
			const int x = rects[i][0];
			const int y = rects[i][1];
			const int w = rects[i][2];
			const int h = rects[i][3];
			bitmap->fillRect(x, y, w, h,
			                 static_cast<uint32_t>(0xFF303030u + (i * 0x101010u)));
			bitmap->fillRect(x, y, w, 1, 0xFF808080u);
			bitmap->fillRect(x, y + h - 1, w, 1, 0xFF808080u);
			bitmap->fillRect(x, y, 1, h, 0xFF808080u);
			bitmap->fillRect(x + w - 1, y, 1, h, 0xFF808080u);
		}
		fallback = spd::makeRef<Texture>(bitmap);
	}
	return fallback;
}

}  // namespace

// Java's anonymous Button in the constructor.
class RadialMenu::SelectorButton : public Button {
public:
	explicit SelectorButton(RadialMenu* owner) : owner_(owner) {}

protected:
	void onClick() override {
		Button::onClick();
		if (owner_ != nullptr && owner_->selectedIdx != -1) {
			const int idx = owner_->selectedIdx;
			owner_->hide();
			owner_->onSelect(idx, false);
		}
	}

	bool onLongClick() override {
		if (owner_ != nullptr && owner_->selectedIdx != -1) {
			const int idx = owner_->selectedIdx;
			owner_->hide();
			owner_->onSelect(idx, true);
		}
		return true;
	}

	void onRightClick() override {
		Button::onRightClick();
		if (owner_ != nullptr && owner_->selectedIdx != -1) {
			const int idx = owner_->selectedIdx;
			owner_->hide();
			owner_->onSelect(idx, true);
		}
	}

private:
	RadialMenu* owner_;
};

// Java: public RadialMenu( String title, String desc, String[] optionTexts,
//                          Image[] optionIcons ) (:50-147)
RadialMenu::RadialMenu(
    const std::string& title, const std::string& desc,
    const std::vector<std::string>& optionTexts,
    const std::vector<spd::Ref<watabou::noosa::Image>>& optionIcons)
    : Window(0, 0, Chrome::get(Chrome::Type::BLANK)) {
	remove(shadow);

	const int size = SPDSettings::interfaceSize() == 0 ? 140 : 200;
	resize(watabou::noosa::Game::width, watabou::noosa::Game::height);

	slots = static_cast<int>(optionTexts.size());
	// Java: center = new PointF(width/2, height/2) -- int division first.
	// PointF has a user-declared copy constructor, so assignment would trip
	// -Wdeprecated-copy; set() writes the fields instead (the Tooltip rule).
	center.set(static_cast<float>(width() / 2),
	           static_cast<float>(height() / 2));
	const int length = SPDSettings::interfaceSize() == 0 ? 57 : 80;

	selectionArc = spd::makeRef<effects::CircleArc>(120 / slots,
	                                               size / 2.0f - 1.0f);
	selectionArc->color(0xFFFFFF, false);
	selectionArc->alpha(0.6f);
	selectionArc->setSweep(1.0f / static_cast<float>(slots));
	selectionArc->point(center);
	selectionArc->visible = false;
	add(selectionArc);

	auto outerBG = getBGTexture(size, false);
	outerBG->x = (static_cast<float>(width()) - outerBG->width) / 2.0f;
	outerBG->y = (static_cast<float>(height()) - outerBG->height) / 2.0f;
	scenes::PixelScene::align(outerBG.get());
	add(outerBG);

	texts = optionTexts;
	icons = optionIcons;

	for (int i = 0; i < slots; i++) {
		if (i >= static_cast<int>(icons.size())) {
			// Java would throw ArrayIndexOutOfBoundsException here.
			spd::throwJavaException("ArrayIndexOutOfBoundsException",
			                        "RadialMenu: %d icons for %d options", i + 1,
			                        slots);
		}

		watabou::utils::PointF iconCenter;
		iconCenter.polar(watabou::utils::PointF::PI2 / static_cast<float>(slots) *
		                     static_cast<float>(i) -
		                 watabou::utils::PointF::PI / 2.0f,
		                 static_cast<float>(length));
		iconCenter.offset(center);
		icons[i]->x = iconCenter.x - icons[i]->widthScaled() / 2.0f;
		icons[i]->y = iconCenter.y - icons[i]->heightScaled() / 2.0f;
		scenes::PixelScene::align(icons[i].get());
		icons[i]->alpha(0.4f);
		add(icons[i]);

		auto sep = spd::makeRef<ColorBlock>(
		    static_cast<float>(size / 2 - 2), 1.0f, static_cast<int>(0xFF000000u));
		sep->x = center.x;
		sep->y = center.y;
		sep->angle =
		    (360.0f / static_cast<float>(slots) * static_cast<float>(i)) +
		    selectionArc->getSweep() * 180.0f - 90.0f;
		addToFront(sep);
	}

	auto innerBG = getBGTexture(size, true);
	innerBG->x = (static_cast<float>(width()) - innerBG->width) / 2.0f;
	innerBG->y = (static_cast<float>(height()) - innerBG->height) / 2.0f;
	scenes::PixelScene::align(innerBG.get());
	add(innerBG);

	// Java: descTxt = PixelScene.renderTextBlock(desc, 6). The port's
	// PixelScene returns BitmapText, so the RenderedTextBlock is built
	// directly (the same decision as Toast).
	descTxt = spd::makeRef<RenderedTextBlock>(desc, 6);
	descTxt->align(RenderedTextBlock::CENTER_ALIGN);
	descTxt->maxWidth(SPDSettings::interfaceSize() == 0 ? 80 : 100);
	descTxt->setPos(center.x - descTxt->width() / 2.0f,
	                center.y - descTxt->height() / 4.0f);
	add(descTxt);

	titleTxt = spd::makeRef<RenderedTextBlock>(title, 9);
	titleTxt->setPos(center.x - titleTxt->width() / 2.0f,
	                 descTxt->top() - titleTxt->height() - 6.0f);
	scenes::PixelScene::align(titleTxt.get());
	titleTxt->hardlight(TITLE_COLOR);
	add(titleTxt);

	watabou::noosa::ui::Cursor::captureCursor(true);

	auto selector = spd::makeRef<SelectorButton>(this);
	selector->init();
	selector->setRect(0.0f, 0.0f, static_cast<float>(width()),
	                  static_cast<float>(height()));
	add(selector);
}

// Java: public void onSelect( int idx, boolean alt ) {} (:149)
void RadialMenu::onSelect(int idx, bool alt) {
	(void)idx;
	(void)alt;
}

// Java: @Override public void destroy() (:151-155)
void RadialMenu::destroy() {
	Window::destroy();
	watabou::noosa::ui::Cursor::captureCursor(false);
}

// Java: @Override public synchronized void update() (:161-210)
void RadialMenu::update() {
	Window::update();

	watabou::utils::PointF movement =
	    watabou::noosa::ui::Cursor::getCursorDelta();
	// 40% deadzone for controller input here.
	if (std::abs(watabou::input::ControllerHandler::rightStickPosition.x) >=
	        0.4f ||
	    std::abs(watabou::input::ControllerHandler::rightStickPosition.y) >=
	        0.4f) {
		movement.x = watabou::input::ControllerHandler::rightStickPosition.x;
		movement.y = watabou::input::ControllerHandler::rightStickPosition.y;
		first = false;
	} else if (movement.length() != 0.0f && !first) {
		mousePos.offset(movement);
		if (mousePos.length() > scenes::PixelScene::defaultZoom * 20.0f) {
			mousePos.invScale(mousePos.length() /
			                  (scenes::PixelScene::defaultZoom * 20.0f));
		}
		movement.set(mousePos);
	}

	if (movement.length() != 0.0f) {
		if (first) {
			first = false;
			return;
		}

		targetAngle = watabou::utils::PointF::angle(movement.x, movement.y) /
		                  watabou::utils::PointF::G2R +
		              90.0f;
		if (targetAngle < 0.0f) targetAngle += 360.0f;

		selectionArc->visible = true;
		selectionArc->angle =
		    targetAngle + selectionArc->getSweep() * 180.0f;

		int newSelect = static_cast<int>(std::round(
		    targetAngle / (360.0f / static_cast<float>(slots))));
		if (newSelect >= slots) newSelect = 0;

		if (newSelect != selectedIdx) {
			selectedIdx = newSelect;
			for (int i = 0; i < slots; i++) {
				if (i == selectedIdx) {
					icons[i]->alpha(1.0f);
					titleTxt->text(texts[i]);
					titleTxt->setPos(
					    center.x - titleTxt->width() / 2.0f,
					    descTxt->top() - titleTxt->height() - 6.0f);
					scenes::PixelScene::align(titleTxt.get());
				} else {
					icons[i]->alpha(0.4f);
				}
			}
		}
	}
}

// Java: private static Image getBGTexture( int size, boolean inner )
// (:212-220)
spd::Ref<watabou::noosa::Image> RadialMenu::getBGTexture(int size, bool inner) {
	if (size >= 200) {
		if (!inner) {
			return spd::makeRef<Image>(radialMenuAtlas(), 0, 0, 200, 200);
		}
		return spd::makeRef<Image>(radialMenuAtlas(), 340, 0, 120, 120);
	}
	if (!inner) {
		return spd::makeRef<Image>(radialMenuAtlas(), 200, 0, 140, 140);
	}
	return spd::makeRef<Image>(radialMenuAtlas(), 340, 120, 90, 90);
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
