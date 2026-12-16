// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.changelist.ChangeInfo
// (SPN v4.0.3), implementation. ChangeInfo.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeInfo.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeButton.h"
#include "game/com/watabou/noosa/ColorBlock.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {
namespace changelist {

namespace {

using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;

// Java PixelScene.renderTextBlock( text, size ): build the block, then apply
// the scene's default zoom. PixelScene's own C++ overload returns BitmapText,
// so widgets that need the wrapping block (see RenderedTextBlock.h) mirror the
// Java body here.
spd::Ref<RenderedTextBlock> renderText(const std::string& str, int pxSize) {
	auto result = spd::makeRef<RenderedTextBlock>(str, pxSize);
	result->setPos(0, 0);
	result->zoom(PixelScene::defaultZoom);
	return result;
}

}  // namespace

// Java: public ChangeInfo( String title, boolean majorTitle, String text )
ChangeInfo::ChangeInfo(const std::string& titleText, bool majorTitle,
                       const std::string& textArg) {
	if (majorTitle) {
		title = renderText(titleText, 9);
		line = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF222222u));
		add(line);
	} else {
		title = renderText(titleText, 6);
		line = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF333333u));
		add(line);
	}
	major = majorTitle;

	add(title);

	if (!textArg.empty()) {
		text = renderText(textArg, 6);
		add(text);
	}
}

// Java: public void hardlight( int color )
void ChangeInfo::hardlight(int color) {
	title->hardlight(color);
	if (text != nullptr) {
		text->hardlight(color);
	}
}

// Java: public void addButton( ChangeButton button )
void ChangeInfo::addButton(const spd::Ref<ChangeButton>& button) {
	buttons.push_back(button);
	add(button);

	button->setSize(16, 16);
	layout();
}

// Java: public boolean onClick( float x, float y )
bool ChangeInfo::onClick(float x, float y) {
	for (const spd::Ref<ChangeButton>& button : buttons) {
		if (button->inside(x, y)) {
			button->onClick();
			return true;
		}
	}
	return false;
}

const std::string& ChangeInfo::titleText() const {
	static const std::string empty;
	return title != nullptr ? title->text() : empty;
}

// Java: @Override protected void layout()
void ChangeInfo::layout() {
	float posY = y_ + 3;
	if (major) posY += 2;

	title->setPos(x_ + (width_ - title->width()) / 2.0f, posY);
	PixelScene::align(title.get());
	posY += title->height() + 2;

	if (text != nullptr) {
		text->maxWidth(static_cast<int>(width()));
		text->setPos(x_, posY);
		posY += text->height();
	}

	float posX = x_;
	float tallest = 0;
	for (const spd::Ref<ChangeButton>& change : buttons) {
		if (posX + change->width() >= right()) {
			posX = x_;
			posY += tallest;
			tallest = 0;
		}

		// centres
		if (posX == x_) {
			float offset = width_;
			for (const spd::Ref<ChangeButton>& b : buttons) {
				offset -= b->width();
				if (offset <= 0) {
					offset += b->width();
					break;
				}
			}
			posX += offset / 2.0f;
		}

		change->setPos(posX, posY);
		posX += change->width();
		if (tallest < change->height()) {
			tallest = change->height();
		}
	}
	posY += tallest + 2;

	height_ = posY - y_;

	if (major) {
		line->size(width(), 1);
		line->x = x_;
		line->y = y_ + 2;
	} else if (x_ == 0) {
		line->size(1, height());
		line->x = width_;
		line->y = y_;
	} else {
		line->size(1, height());
		line->x = x_;
		line->y = y_;
	}
}

}  // namespace changelist
}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
