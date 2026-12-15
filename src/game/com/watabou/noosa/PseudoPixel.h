// SPD C++17 port -- com.watabou.noosa.PseudoPixel (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/PseudoPixel.java
//
// A 1x1 solid-white Image whose scale is used as its size, so it draws as a
// plain coloured rectangle. Java gets the white texture from
// TextureCache.createSolid(0xFFFFFFFF); the port uses Texture::solid, the same
// cached 1x1 texture the ColorBlock port uses.
#pragma once

#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class PseudoPixel : public Image {
public:
	PseudoPixel();
	PseudoPixel(float posX, float posY, int colorValue);

	// Java: public void size( float w, float h ) { scale.set( w, h ); }
	void size(float w, float h);

	// Java: public void size( float value ) { scale.set( value ); }
	void size(float value);
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
