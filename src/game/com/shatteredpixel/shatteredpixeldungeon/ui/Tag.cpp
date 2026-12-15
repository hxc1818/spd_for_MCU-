// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Tag
// (SPN v4.0.3). See Tag.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Tag.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

Tag::Tag(int color) {
	setColorChannels(color);
}

spd::Ref<Tag> Tag::create(int color) {
	auto tag = spd::makeRef<Tag>(color);
	tag->init();
	return tag;
}

void Tag::setColorChannels(int color) {
	// Java: (color >> 16) / 255f -- arithmetic shift, no & 0xFF on red.
	r = static_cast<float>(color >> 16) / 255.0f;
	g = static_cast<float>((color >> 8) & 0xFF) / 255.0f;
	b = static_cast<float>(color & 0xFF) / 255.0f;
}

void Tag::createChildren() {
	Button::createChildren();
	if (tagInitialized_) {
		return;
	}
	tagInitialized_ = true;

	bg = Chrome::get(Chrome::Type::TAG);
	bg->hardlight(r, g, b);
	add(bg);
}

void Tag::layout() {
	Button::layout();

	if (bg) {
		bg->x = x_;
		bg->y = y_;
		bg->size(width_, height_);
	}
}

void Tag::onClick() {
	scenes::GameScene::tagDisappeared = false;
}

void Tag::flash() {
	lightness_ = 1.0f;
}

void Tag::flip(bool value) {
	flipped = value;
	if (bg) {
		bg->flipHorizontal(value);
	}
	layout();
}

void Tag::setColor(int color) {
	setColorChannels(color);
	if (bg) {
		bg->hardlight(r, g, b);
	}
}

void Tag::brightnessWithColor(float brightness) {
	lightness_ = 0.0f;
	if (bg) {
		bg->hardlight(r * brightness, g * brightness, b * brightness);
	}
}

void Tag::update() {
	Button::update();

	// Java (:101-110): the decrement happens inside the condition, so the
	// frame that crosses 0.5 takes the hardlight() branch.
	if (bg && visible && lightness_ > 0.5f) {
		lightness_ -= watabou::noosa::Game::elapsed;
		if (lightness_ > 0.5f) {
			bg->ra = bg->ga = bg->ba = 2.0f * lightness_ - 1.0f;
			bg->rm = 2.0f * r * (1.0f - lightness_);
			bg->gm = 2.0f * g * (1.0f - lightness_);
			bg->bm = 2.0f * b * (1.0f - lightness_);
		} else {
			bg->hardlight(r, g, b);
		}
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
