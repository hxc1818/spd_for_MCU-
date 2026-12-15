// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.ShadowBox.
// See ShadowBox.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShadowBox.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

// Java: public ShadowBox() (:31-41)
ShadowBox::ShadowBox(const spd::Ref<watabou::noosa::Texture>& shadow)
    : watabou::noosa::NinePatch(shadow, 1) {
	// Java:
	//   if (texture.id == -1) texture.filter( LINEAR, LINEAR );
	// The software port has no GL texture id and no filtering mode: the
	// renderer is always nearest-neighbour (Renderer.h). Nothing to do.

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
