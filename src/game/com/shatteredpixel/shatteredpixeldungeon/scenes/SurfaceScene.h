// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.SurfaceScene (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   SurfaceScene.java (481 lines)
//
// WHAT THIS IS: the post-victory surface view. A framed little window shows a
// day or night sky (stars, drifting clouds, swaying grass), the hero's avatar,
// a pet rat, the best ally the hero earned and a grave when a RemainsItem is
// carried. A red button leaves the scene.
//
// PORT NOTES / SEAMS
//   * ASSET SEAM (closed in Wave 76): Assets.Interfaces.SURFACE and
//     Assets.Sprites.AVATARS are PNG assets and the PNG decoder is ported, so
//     both resolve through Texture::get via the HAL asset loader. A neutral
//     stand-in with the real sheet sizes (256x128, 256x32) is used only while
//     no loader is installed (headless), and a failed lookup is retried.
//   * The Sky's custom GL quad (a hand-built vertex buffer) has no software
//     counterpart: Sky is an Image over a pre-interpolated vertical gradient
//     texture, and create() scales only its width (the texture already spans
//     SKY_HEIGHT). Documented visual approximation.
//   * GrassPatch's Matrix.skewX is applied in its updateMatrix() override
//     (Visual::updateMatrix is virtual; Transform2D::skewX is Java's formula).
//   * Calendar is not ported: dayTime reads the host clock through
//     <ctime> (local hour, 8..19 = day), exactly Java's HOUR_OF_DAY test.
//   * `Dungeon.hero.armorAbility instanceof Ratmogrify` becomes a compare of
//     ArmorAbility::javaClassName() with Ratmogrify's binary name (no RTTI).
//   * `Dungeon.hero` may be null in the ported shell (Java would NPE); the
//     scene falls back to the WARRIOR avatar and skips the hero-only pieces,
//     documented at each site.
//   * Music.INSTANCE.playTracks( [THEME_2, THEME_1], ... ) runs the real
//     playlist.
//   * Java switches to RankingsScene when leaving; the port's RankingsScene
//     exists, see the .cpp for the current target.
//   * PointerArea's anonymous onClick subclass becomes SkyPointerArea, a
//     nested class so it can name the private Pet type.
#pragma once

#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

class SurfaceScene : public PixelScene {
public:
	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Java: public void create() (:86-272) / public void update() (:276-287) /
	// public void destroy() (:290-293).
	void create() override;
	void update() override;
	void destroy() override;

protected:
	// Java: protected void onBackPressed() (:296-297) -- does nothing.
	void onBackPressed() override;

private:
	// Java's private static nested classes (:299-480). Defined in the .cpp so
	// the header only names them.
	class Sky;
	class Cloud;
	class Avatar;
	class Pet;
	class GrassPatch;
	class SkyPointerArea;

	// Java's private constants (:68-80).
	static constexpr int FRAME_WIDTH = 88;
	static constexpr int FRAME_HEIGHT = 125;
	static constexpr int FRAME_MARGIN_TOP = 9;
	static constexpr int FRAME_MARGIN_X = 4;
	static constexpr int BUTTON_HEIGHT = 20;
	static constexpr int SKY_WIDTH = 80;
	static constexpr int SKY_HEIGHT = 112;
	static constexpr int NSTARS = 100;
	static constexpr int NCLOUDS = 5;

	// Java: private Pet[] rats; (:82)
	std::vector<spd::Ref<Pet>> rats;
	// Java: private Camera viewport; (:84)
	spd::Ref<watabou::noosa::Camera> viewport;
	// Java: private float ratJumpTimer = 0.02f; (:274)
	float ratJumpTimer = 0.02f;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
