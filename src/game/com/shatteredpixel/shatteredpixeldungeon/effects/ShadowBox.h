// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.ShadowBox
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   ShadowBox.java
//
// WHAT THIS IS: a NinePatch drop shadow. SIZE is the patch's source margin;
// size() is interpreted in screen pixels and converted to patch units, and
// boxRect() places the shadow around a rectangle.
//
// ASSET SEAM: Assets is not ported, so the shadow texture is a constructor
// parameter (the BannerSprites pattern) instead of Assets.Interfaces.SHADOW.
// The Java `texture.id == -1` filtering branch is GL-only (there is no texture
// id in the software port; filtering is the renderer's concern), documented in
// the .cpp.
//
// NAME NOTE: Java overrides NinePatch.size(float,float). The port's
// NinePatch::size is not virtual (only Visual's members are), so this is a
// SHADOW with identical bodies, like DungeonTilemap::overlapsPoint.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class ShadowBox : public watabou::noosa::NinePatch {
public:
	// Java: public static final float SIZE = 16; (:29)
	static constexpr float SIZE = 16;

	// Java: public ShadowBox() (:31-41). `shadow` is the asset seam.
	explicit ShadowBox(const spd::Ref<watabou::noosa::Texture>& shadow);

	// Java: @Override public void size(float width, float height) (:43-46)
	void size(float width, float height);

	// Java: public void boxRect( float x, float y, float width, float height )
	// (:48-53)
	void boxRect(float x, float y, float width, float height);
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
