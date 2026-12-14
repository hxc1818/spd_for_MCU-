// SPD C++17 port -- com.watabou.noosa.Image. See Image.h.
#include "game/com/watabou/noosa/Image.h"

#include <cmath>

#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Renderer.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

Image::Image() : Visual(0, 0, 0, 0) {}

Image::Image(const Image& src) : Image() {
	copy(src);
}

Image::Image(const spd::Ref<Texture>& tx) : Image() {
	setTexture(tx);
}

Image::Image(const spd::Ref<Texture>& tx, int left, int top, int width, int height)
    : Image(tx) {
	frame(left, top, width, height);
}

void Image::setTexture(const spd::Ref<Texture>& tx) {
	texture = tx;
	frame(utils::RectF(0, 0, 1, 1));
}

void Image::frame(const utils::RectF& frameValue) {
	frame_.set(frameValue.left, frameValue.top, frameValue.right, frameValue.bottom);

	if (texture) {
		width = frame_.width() * static_cast<float>(texture->width());
		height = frame_.height() * static_cast<float>(texture->height());
	} else {
		width = 0;
		height = 0;
	}

	updateFrame();
}

void Image::frame(int left, int top, int w, int h) {
	if (!texture) return;
	float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
	texture->uvRect(left, top, left + w, top + h, u0, v0, u1, v1);
	frame(utils::RectF(u0, v0, u1, v1));
}

void Image::updateFrame() {
	// Java rebuilds the UV vertex array here. The software renderer derives
	// the UVs from frame_ at draw time, so there is nothing to cache -- but
	// the function is kept so subclasses that override it still see the same
	// call point.
}

void Image::copy(const Image& other) {
	texture = other.texture;
	frame_.set(other.frame_.left, other.frame_.top,
	           other.frame_.right, other.frame_.bottom);

	width = other.width;
	height = other.height;

	scale.set(other.scale);

	// Java does NOT copy flipHorizontal/flipVertical here; preserved.

	rm = other.rm; gm = other.gm; bm = other.bm; am = other.am;
	ra = other.ra; ga = other.ga; ba = other.ba; aa = other.aa;

	updateFrame();
}

void Image::draw() {
	if (!texture) return;

	Visual::draw();

	Camera* cam = camera();
	if (cam == nullptr) return;

	Renderer* renderer = Game::renderer();
	if (renderer == nullptr) return;

	renderer->drawTexture(*texture, frame_, width, height, matrix_, *cam,
	                      flipHorizontal, flipVertical, lighting());
}

void Image::destroy() {
	Visual::destroy();
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
