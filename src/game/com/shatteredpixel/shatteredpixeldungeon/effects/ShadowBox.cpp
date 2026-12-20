// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.ShadowBox.
// See ShadowBox.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShadowBox.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

// Java: public ShadowBox() (:31-41) -- Assets.Interfaces.SHADOW, null headless.
ShadowBox::ShadowBox()
    : ShadowBox(watabou::noosa::Texture::get(Assets::Interfaces::SHADOW)) {}

// Host/test seam: Java's constructor body over an explicit texture.
ShadowBox::ShadowBox(const spd::Ref<watabou::noosa::Texture>& shadow)
    : watabou::noosa::NinePatch(shadow, 1) {
	// Java:
	//   if (texture.id == -1) texture.filter( LINEAR, LINEAR );
	// The branch only fires for a texture with no GL id; the shadow asset is a
	// regular sheet, so Java keeps it NEAREST. The software Texture has no GL
	// id at all, but the same asset-driven choice applies: leave the default
	// NEAREST (Texture::filter exists for the gradients that do opt in).

	scale.set(SIZE, SIZE);
}

// Java: @Override public void size(float width, float height) (:43-46)
void ShadowBox::size(float width, float height) {
	NinePatch::size(width / SIZE, height / SIZE);
}

// Java: public void boxRect( float x, float y, float width, float height )
// (:48-53)
void ShadowBox::boxRect(float x, float y, float width, float height) {
	this->x = x - SIZE;
	this->y = y - SIZE;
	size(width + SIZE * 2, height + SIZE * 2);
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
