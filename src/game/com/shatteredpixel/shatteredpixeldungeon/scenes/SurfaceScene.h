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
//   * ASSET SEAM: Assets.Interfaces.SURFACE, Assets.Sprites.AVATARS and the
//     splash textures are not decodable yet. Each is a placeholder Bitmap with
//     the geometry the layout needs; every Java frame rectangle is kept.
//   * The Sky's custom GL quad (a hand-built vertex buffer) has no software
//     counterpart: Sky is an Image over a pre-interpolated vertical gradient
//     texture, and create() scales only its width (the texture already spans
//     SKY_HEIGHT). Documented visual approximation.
//   * GrassPatch's Matrix.skewX has no port hook (Visual::updateMatrix is not
//     virtual here): the vertical cos() sway is kept, the skew is dropped.
//   * Calendar is not ported: dayTime reads the host clock through
//     <ctime> (local hour, 8..19 = day), exactly Java's HOUR_OF_DAY test.
//   * `Dungeon.hero.armorAbility instanceof Ratmogrify` becomes a compare of
//     ArmorAbility::javaClassName() with Ratmogrify's binary name (no RTTI).
//   * `Dungeon.hero` may be null in the ported shell (Java would NPE); the
//     scene falls back to the WARRIOR avatar and skips the hero-only pieces,
//     documented at each site.
//   * Music.INSTANCE.playTracks( [THEME_2, THEME_1], ... ) plays a playlist the
//     HAL-backed Music cannot queue: it starts THEME_2 only.
//   * Java switches to RankingsScene when leaving; RankingsScene is not
//     ported, so the button goes to TitleScene::createScene (documented
//     factory seam).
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
