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
// ASSET: the no-arg constructor resolves Assets.Interfaces.SHADOW through
// ui::uiAtlas() -- the retrying form of Java's TextureCache.get(), so a late
// asset install upgrades later shadows instead of pinning the first miss.
// UiAtlas's neutral stand-in is not adopted there: Java keeps the asset as-is,
// which is null headlessly (the Wave 63 contract). The explicit-texture
// constructor stays as the host/test seam (the BannerSprites pattern).
// FILTERING: Java's `if (texture.id == -1) texture.filter(LINEAR, LINEAR)`
// runs on the first ShadowBox (the shared shadow texture is not uploaded yet),
// so the shadow ends up LINEAR. The software Texture has no GL id but the same
// persistent filter flag, so the constructor sets LINEAR; see ShadowBox.cpp.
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

	// Java: public ShadowBox() (:31-41). Resolves Assets.Interfaces.SHADOW.
	ShadowBox();

	// Host/test seam: an explicit shadow texture instead of the asset.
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
