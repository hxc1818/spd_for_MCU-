// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Archs
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/Archs.java
//
// WHAT THIS IS: the scrolling arch background used behind title/menu screens.
// Two tiled SkinnedBlocks (background and foreground arches) scroll at
// different speeds and a vertical gradient darkens the lower edge.
//
// PORT NOTES
//   * Assets.Interfaces.ARCS_BG / ARCS_FG resolve through UiAtlas (which is
//     Texture::get with a retry). Without the HAL asset loader each
//     SkinnedBlock gets a neutral grey fallback of the real 32x32 / 64x64
//     atlas dimensions, so the tiling math is unchanged.
//   * TextureCache.createGradient() is ported as GradientTexture (header
//     only): the darkness overlay keeps Java's N x 1 orientation and stop
//     colours, with the linear ramp baked across GradientTexture::kRows texels
//     and the texture marked Texture::Filter::LINEAR. The layout divides by
//     kRows where Java divides by the stop count, so the quad stays Java's
//     size.
//   * Java's Component constructor calls the virtual createChildren(). C++
//     cannot dispatch to a virtual from a constructor, so init() is called
//     from Archs' own constructor body (fully constructed at that point), the
//     same pattern as Tooltip.
//   * Java's static offsets are written from update() and read by the next
//     instance, so the scroll position survives screen changes; kept exactly.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/SkinnedBlock.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class Archs : public watabou::noosa::ui::Component {
public:
	Archs();

	// Java: public boolean reversed = false;
	bool reversed = false;

	// Java: @Override public void update()
	void update() override;

protected:
	// Java: @Override protected void createChildren()
	void createChildren() override;
	// Java: @Override protected void layout()
	void layout() override;

private:
	// Java: private static final float SCROLL_SPEED = 20f;
	static constexpr float SCROLL_SPEED = 20.0f;

	// Java: private SkinnedBlock arcsBg; private SkinnedBlock arcsFg;
	// private Image darkness;
	spd::Ref<watabou::noosa::SkinnedBlock> arcsBg;
	spd::Ref<watabou::noosa::SkinnedBlock> arcsFg;
	spd::Ref<watabou::noosa::Image> darkness;

	// Java: private static float offsB = 0; private static float offsF = 0;
	static float offsB;
	static float offsF;

	// Port-only: createChildren() guard (init() may be called more than once).
	bool archsInitialized_ = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
