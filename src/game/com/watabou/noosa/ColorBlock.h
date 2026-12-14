// SPD C++17 port -- com.watabou.noosa.ColorBlock (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/ColorBlock.java
//
// A 1x1 solid-colour texture scaled to the requested size. In the GL build
// width()/height() are overridden to return the scale (the texture is one
// pixel); the software renderer gets the same result from the 1x1 quad times
// the scale in the model matrix, so only size() remains overridden here.
#pragma once

#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class ColorBlock : public Image {
public:
	ColorBlock(float width, float height, int color);

	void size(float width, float height);
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
