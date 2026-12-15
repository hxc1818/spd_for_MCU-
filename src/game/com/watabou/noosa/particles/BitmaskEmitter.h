// SPD C++17 port -- com.watabou.noosa.particles.BitmaskEmitter (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/particles/BitmaskEmitter.java
//
// An Emitter that only spawns on opaque texels of the target Image's texture:
// a rejection loop draws a random texel inside the image's current UV frame and
// retries while that texel is transparent. Java samples SmartTexture.bitmap
// (a libGDX Pixmap); here Texture wraps the same idea as an ARGB Bitmap, so the
// port samples texture->bitmap().get(...).
//
// ALPHA-CHANNEL NOTE: Java's Pixmap is RGBA8888, so Java's
// `( pixel & 0x000000FF ) == 0` tests the ALPHA byte, which is the LOW byte
// there. This port's Bitmap is 0xAARRGGBB (see Bitmap.h), so the alpha byte is
// the HIGH byte and the equivalent test is `( pixel >> 24 ) & 0xFF`. Keeping
// Java's literal mask would test blue instead.
//
// WARNING (copied from Java): do not use with a completely transparent image.
// The rejection loop would never terminate.
//
// Ownership: like Emitter::target, the Image is a non-owning pointer; the
// caller keeps it alive. The texture is held by reference (spd::Ref).
#pragma once

#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace particles {

class BitmaskEmitter : public Emitter {
public:
	// Java: public BitmaskEmitter( Image target )
	explicit BitmaskEmitter(Image* image);

protected:
	// Java: @Override protected void emit( int index )
	void emit(int index) override;

private:
	// Java: private SmartTexture map;
	spd::Ref<Texture> map;
	// Java: private int mapW; private int mapH;
	int mapW = 0;
	int mapH = 0;
};

}  // namespace particles
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
