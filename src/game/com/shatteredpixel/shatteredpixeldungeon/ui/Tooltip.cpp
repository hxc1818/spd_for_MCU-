// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Tooltip.
// See Tooltip.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Tooltip.h"

#include <algorithm>
#include <limits>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::BitmapText;
using spd::game::com::watabou::utils::GameMath;

// BitmapText wraps in unscaled font pixels; Java's RenderedTextBlock wraps in
// world pixels. Convert, clamping instead of overflowing for huge widths.
int wrapWidthFor(int maxWidth, const BitmapText& textBlock) {
	if (maxWidth <= 0) return maxWidth;

	const float scaleX = textBlock.scale.x > 0.0f ? textBlock.scale.x : 1.0f;
	const float scaled = static_cast<float>(maxWidth) / scaleX;
	if (scaled >= static_cast<float>(std::numeric_limits<int>::max())) {
		return std::numeric_limits<int>::max();
	}
	return static_cast<int>(scaled);
}

}  // namespace

// Java: public Tooltip( Component parent, String msg, int maxWidth )
Tooltip::Tooltip(watabou::noosa::ui::Component* target, const std::string& msg,
                 int maxWidth)
    : parentComponent_(target) {
	// Java's super() already ran createChildren(); init() is the C++ stand-in.
	init();

	text->text(msg);
	text->maxWidth(wrapWidthFor(maxWidth, *text));
	layout();

	if (parentComponent_ != nullptr) {
		// RectF has a user-declared copy constructor, so assignment would
		// trip -Wdeprecated-copy; set() writes the four fields instead.
		parentDims_.set(parentComponent_->left(), parentComponent_->top(),
		                parentComponent_->right(), parentComponent_->bottom());
	}

	// Java (:58-69): a tooltip used again within .25s keeps fading in from
	// where the previous one was, otherwise the fade restarts.
	if (lastUsedTime == -1.0f ||
	    lastUsedTime > watabou::noosa::Game::timeTotal) {
		tooltipAlpha = -5.0f;
	} else {
		const float elapsed = watabou::noosa::Game::timeTotal - lastUsedTime;
		if (elapsed >= 0.25f || tooltipAlpha < 1.0f) {
			tooltipAlpha = -5.0f;
		}
	}
	lastUsedTime = watabou::noosa::Game::timeTotal;

	const float a = GameMath::gate(0.0f, tooltipAlpha, 1.0f);
	bg->alpha(a);
	text->alpha(a);
}

// Java: public static void resetLastUsedTime()
void Tooltip::resetLastUsedTime() {
	lastUsedTime = -1.0f;
	tooltipAlpha = -5.0f;
}

// Java: protected void createChildren()
void Tooltip::createChildren() {
	Component::createChildren();
	if (initialized_) return;
	initialized_ = true;

	bg = Chrome::get(Chrome::Type::TOAST_TR_HEAVY);
	add(bg);

	text = scenes::PixelScene::renderTextBlock("", 6);
	add(text);
}

// Java: public synchronized void update()
void Tooltip::update() {
	// Kill this tooltip if the target is removed, hidden, deactivated or
	// moved in any way (Java :86-95; Java would NPE on a null parent, the
	// port treats it as gone).
	if (parentComponent_ == nullptr ||
	    !parentComponent_->exists ||
	    !parentComponent_->isActive() ||
	    !parentComponent_->isVisible() ||
	    parentDims_.left != parentComponent_->left() ||
	    parentDims_.top != parentComponent_->top() ||
	    parentDims_.right != parentComponent_->right() ||
	    parentDims_.bottom != parentComponent_->bottom()) {
		killAndErase();
		return;
	}

	Component::update();

	tooltipAlpha = std::min(
	    1.0f, tooltipAlpha + 10.0f * watabou::noosa::Game::elapsed);
	lastUsedTime = watabou::noosa::Game::timeTotal;

	const float a = GameMath::gate(0.0f, tooltipAlpha, 1.0f);
	bg->alpha(a);
	text->alpha(a);
}

// Java: protected void layout()
void Tooltip::layout() {
	if (!bg || !text) return;

	text->x = x_ + static_cast<float>(bg->marginLeft());
	text->y = y_ + static_cast<float>(bg->marginTop());

	bg->x = x_;
	bg->y = y_;
	bg->size(text->widthScaled() + static_cast<float>(bg->marginHor()),
	         text->heightScaled() + static_cast<float>(bg->marginVer()));

	width_ = bg->width;
	height_ = bg->height;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
