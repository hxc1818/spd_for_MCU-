// SPD C++17 port -- com.watabou.noosa.ui.Component. See Component.h.
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace ui {

Component* Component::setPos(float px, float py) {
	x_ = px;
	y_ = py;
	layout();
	return this;
}

Component* Component::setSize(float w, float h) {
	width_ = w;
	height_ = h;
	layout();
	return this;
}

Component* Component::setRect(float px, float py, float w, float h) {
	x_ = px;
	y_ = py;
	width_ = w;
	height_ = h;
	layout();
	return this;
}

Component* Component::fill(const Component& c) {
	return setRect(c.x_, c.y_, c.width_, c.height_);
}

bool Component::inside(float px, float py) const {
	return px >= x_ && py >= y_ && px < x_ + width_ && py < y_ + height_;
}

float Component::left() const { return x_; }
float Component::right() const { return x_ + width_; }
float Component::centerX() const { return x_ + width_ / 2; }
float Component::top() const { return y_; }
float Component::bottom() const { return y_ + height_; }
float Component::centerY() const { return y_ + height_ / 2; }
float Component::width() const { return width_; }
float Component::height() const { return height_; }

}  // namespace ui
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
