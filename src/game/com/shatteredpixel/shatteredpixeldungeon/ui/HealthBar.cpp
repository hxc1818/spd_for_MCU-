// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.HealthBar.
// See HealthBar.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HealthBar.h"

#include <algorithm>
#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/watabou/noosa/Camera.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// HealthBar.java (:30-35): colours are ARGB ints, height is 2 world pixels.
constexpr uint32_t COLOR_BG = 0xFFAA0000u;
constexpr uint32_t COLOR_HP = 0xFF00EE00u;
constexpr uint32_t COLOR_SHLD = 0xFFFFFFFFu;
constexpr uint32_t COLOR_DOT = 0x66000000u;

constexpr float HEIGHT = 2.0f;

}  // namespace

// Java has an implicit no-arg constructor that runs createChildren() through
// Component's constructor; init() is the C++ stand-in (see HealthBar.h).
HealthBar::HealthBar() {
	init();
}

// Java: protected void createChildren()
void HealthBar::createChildren() {
	Component::createChildren();
	if (initialized_) return;
	initialized_ = true;

	bg = spd::makeRef<watabou::noosa::ColorBlock>(
	    1.0f, 1.0f, static_cast<int>(COLOR_BG));
	add(bg);

	shld = spd::makeRef<watabou::noosa::ColorBlock>(
	    1.0f, 1.0f, static_cast<int>(COLOR_SHLD));
	add(shld);

	hp = spd::makeRef<watabou::noosa::ColorBlock>(
	    1.0f, 1.0f, static_cast<int>(COLOR_HP));
	add(hp);

	dot = spd::makeRef<watabou::noosa::ColorBlock>(
	    1.0f, 1.0f, static_cast<int>(COLOR_DOT));
	add(dot);

	height_ = HEIGHT;
}

// Java: protected void layout()
void HealthBar::layout() {
	if (!bg || !shld || !hp || !dot) return;

	bg->x = x_;
	bg->y = y_;
	shld->x = x_;
	shld->y = y_;
	hp->x = x_;
	hp->y = y_;
	dot->x = x_;
	dot->y = y_;

	bg->size(width_, height_);

	// The logic here rounds up to the nearest pixel (Java :71-79).
	float pixelWidth = width_;
	if (camera() != nullptr) pixelWidth *= camera()->zoom;

	shld->size(width_ * std::ceil(shield * pixelWidth) / pixelWidth,
	           height_);
	hp->size(width_ * std::ceil(health * pixelWidth) / pixelWidth, height_);
	dot->size(width_ * std::ceil(incomingDOT * pixelWidth) / pixelWidth,
	          height_);

	// The DOT darkening cannot go outside of the shield bar.
	dot->scale.x = std::min(dot->scale.x, shld->scale.x);
	dot->x += shld->widthScaled() - dot->widthScaled();
}

// Java: public void level( float value )
void HealthBar::level(float value) {
	level(value, 0.0f, 0.0f);
}

// Java: public void level( float health, float shield, float DOT )
void HealthBar::level(float healthValue, float shieldValue, float dotValue) {
	health = healthValue;
	shield = shieldValue;
	incomingDOT = dotValue;
	layout();
}

// Java: public void level( Char c )
void HealthBar::level(actors::Char* c) {
	if (c != nullptr) {
		const float healthValue = static_cast<float>(c->HP);
		const float shieldValue = static_cast<float>(c->shielding());
		const float incomingDot = static_cast<float>(c->incomingDOT());
		const float maximum = std::max(
		    healthValue + shieldValue, static_cast<float>(c->HT));

		level(healthValue / maximum, (healthValue + shieldValue) / maximum,
		      incomingDot / maximum);
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
