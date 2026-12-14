// SPD C++17 port -- com.watabou.noosa.ColorBlock. See ColorBlock.h.
#include "game/com/watabou/noosa/ColorBlock.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

ColorBlock::ColorBlock(float w, float h, int color) : Image(Texture::solid(static_cast<uint32_t>(color))) {
	scale.set(w, h);
	origin.set(0, 0);
}

void ColorBlock::size(float w, float h) {
	scale.set(w, h);
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
