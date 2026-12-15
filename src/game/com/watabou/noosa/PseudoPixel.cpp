// SPD C++17 port -- com.watabou.noosa.PseudoPixel. See PseudoPixel.h.
#include "game/com/watabou/noosa/PseudoPixel.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

PseudoPixel::PseudoPixel() : Image(Texture::solid(0xFFFFFFFFu)) {}

PseudoPixel::PseudoPixel(float posX, float posY, int colorValue) : PseudoPixel() {
	x = posX;
	y = posY;
	color(colorValue);
}

void PseudoPixel::size(float w, float h) {
	scale.set(w, h);
}

void PseudoPixel::size(float value) {
	scale.set(value);
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
