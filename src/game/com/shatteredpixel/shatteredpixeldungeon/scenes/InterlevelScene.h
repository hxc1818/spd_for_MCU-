// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.InterlevelScene (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   InterlevelScene.java (819 lines)
//
// WHAT THIS IS: the between-floors loading screen. It picks the fade length
// and the splash art for the region being entered, paints the splash with side
// fades, animates the mode text ("Descending...") and the story page shown on a
// new region, runs the level transition (descend/ascend/fall/return/restore/
// resurrect/reset) and fades into GameScene.
//
// PORT NOTES / SEAMS
//   * THREADING: Java runs the transition on a background Thread and the UI
//     waits for it (synchronized blocks, stack-trace watchdog). The port is
//     single-threaded by design (no std::thread anywhere in this tree), so
//     create() runs the same transition synchronously and remembers that it
//     finished; the FADE_IN / STATIC / FADE_OUT state machine and every timing
//     are kept verbatim.
//   * TextureCache is not ported: the splash resolves through Texture::get (the
//     staged .jpg files are PNG bytes) with a documented stand-in, and the
//     gradient textures are local ports following the TitleBackground
//     convention. The gradient sampler is the remaining asset seam.
//   * Game.platform.getSafeInsets(...) is not reachable (the noosa Game has no
//     platform instance): commonInsets() returns an empty RectF, the same
//     documented stand-in ChangesScene uses.
//   * PixelScene.renderTextBlock() returns BitmapText in this tree, but this
//     scene needs RenderedTextBlock's text()/maxWidth()/alpha(): a local
//     renderText() builds a RenderedTextBlock exactly like ChangesScene.
//   * WndError is ported: ErrorWindow subclasses it with Java's "back returns
//     to the start screen" behaviour (StartScene is ported too).
//   * GameLog is ported: gameLogWipe() calls GameLog::wipe().
//   * Java's anonymous Tweener fades become UiFadeTweener, a Tweener driven by
//     a callback; the anonymous KeyEvent listener becomes ContinueKeyListener
//     and the anonymous IconButton becomes HideStoryButton.
//   * effects.ShadowBox takes its texture as a constructor argument: the story
//     background now uses the real Assets.Interfaces.SHADOW
//     (interfaces/shadow.png) through Texture::get, with the neutral placeholder
//     only as the headless fallback when no asset loader is installed.
//   * The loading functions keep Java's structure and drive the ported
//     save/load stack (Dungeon::saveAll/loadGame/loadLevel). Java's
//     IOException dispatch collapses to errorMsg_: the port has no
//     exceptions, so Dungeon records a failure in Dungeon::saveLoadError and
//     the loading functions surface it through errorMsg_, which the STATIC
//     phase shows as Java's WndError would.
//   * A fresh-run DESCEND (Dungeon.hero == null) runs Dungeon::init(),
//     newLevel() and switchLevel(level, -1). Dungeon::init() installs the hero
//     and the hero-as-Char provider the mob AI reads (Dungeon.h's heroChar()),
//     and initialises GamesInProgress.selectedClass as the hero's class.
//   * Level.mobs/heaps/traps/plants now serialise (Wave 40), so a transition
//     out of a populated level saves for real; a failure is still surfaced
//     through Dungeon::saveLoadError.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace effects {
class ShadowBox;
}

namespace levels {
namespace features {
class LevelTransition;
}
}  // namespace levels

namespace ui {
class IconButton;
class RenderedTextBlock;
class StyledButton;
}  // namespace ui

namespace scenes {

class InterlevelScene : public PixelScene {
public:
	// Java: private static final float SLOW_FADE = 1f; // .33 in, 1.33 steady,
	// .33 out, 2 seconds total (:73)
	static constexpr float SLOW_FADE = 1.0f;
	// Java: NORM_FADE = 0.67f (:75)
	static constexpr float NORM_FADE = 0.67f;
	// Java: FAST_FADE = 0.50f (:77)
	static constexpr float FAST_FADE = 0.50f;

	// Java: public enum Mode { DESCEND, ASCEND, CONTINUE, RESURRECT, RETURN,
	//                           FALL, RESET, NONE } (:81-83)
	// Declaration order is Java's; the constant names are the Messages keys.
	enum class Mode {
		DESCEND,
		ASCEND,
		CONTINUE,
		RESURRECT,
		RETURN,
		FALL,
		RESET,
		NONE,
	};

	// Java: public static Mode mode; (:84)
	inline static Mode mode = Mode::NONE;

	// Java: public static LevelTransition curTransition = null; (:86)
	inline static spd::Ref<levels::features::LevelTransition> curTransition;

	// Java: public static int returnDepth; returnBranch; returnPos; (:87-89)
	inline static int returnDepth = 0;
	inline static int returnBranch = 0;
	inline static int returnPos = 0;

	// Java: public static boolean fallIntoPit; (:91)
	inline static bool fallIntoPit = false;

	// Java: public static int lastRegion = -1; (:112)
	inline static int lastRegion = -1;

	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Java: public Image background; (:99)
	spd::Ref<watabou::noosa::Image> background;

	// Java: public void create() (:120-462) / public void update() (:467-606).
	void create() override;
	void update() override;
	// Port-only: unregisters the story key listener when the scene is left
	// before the fade-out clears every listener (Java has no destroy()).
	void destroy() override;

protected:
	// Java: protected void onBackPressed() (:815-818) -- does nothing.
	void onBackPressed() override;

private:
	// Java: private enum Phase { FADE_IN, STATIC, FADE_OUT } (:93-95)
	enum class Phase {
		FADE_IN,
		STATIC,
		FADE_OUT,
	};

	// Java's transition methods, each throws IOException there (:622-813).
	void descend();
	void fall();
	void ascend();
	void returnTo();
	void restore();
	void resurrect();
	void reset();

	// Java: private void afterLoading() (:608-620)
	void afterLoading();

	// Port-only: the body of Java's loading Thread (:413-461), run inline.
	void runLoading();

	// Java's anonymous UI pieces (:291-407), moved into nested classes so the
	// callbacks keep access to this scene's private state.
	class ContinueKeyListener;
	class HideStoryButton;

	// Java: private void onClick of the story buttons (:292-299, :342-395).
	bool onContinueKey(const spd::Ref<watabou::input::KeyEvent>& event,
	                   int region);
	void onHideStoryClick(int region);

	// Port-only: starts a 0.5s UI fade (Java's two anonymous Tweeners,
	// :314-325 and :350-385). fadeInText selects the direction.
	void startUiFade(int region, bool fadeInText);

	Phase phase_ = Phase::FADE_IN;
	float timeLeft_ = 0;

	spd::Ref<ui::RenderedTextBlock> loadingText_;
	spd::Ref<ui::RenderedTextBlock> storyMessage_;
	spd::Ref<effects::ShadowBox> storyBG_;
	spd::Ref<ui::StyledButton> btnContinue_;
	spd::Ref<ui::IconButton> btnHideStory_;
	// Java's anonymous Image with an update() override (:253-262).
	spd::Ref<watabou::noosa::Image> fadeOverlay_;

	// Port-only proxy for Java's anonymous KeyEvent listener; the Signal owns
	// it, this keeps it removable.
	spd::Ref<watabou::input::KeyEvent::Listener> keyListener_;

	float waitingTime_ = 0;
	int dots_ = 0;
	bool textFadingIn_ = true;

	watabou::utils::RectF insets_;

	// Port-only replacement for Java's `static Thread thread` and
	// `static Exception error` (:108-109): the synchronous load has finished,
	// and the resolved error message (empty when there was no error).
	bool loadFinished_ = false;
	std::string errorMsg_;

	// Java: private static float fadeTime; (:79)
	inline static float fadeTime = 0.0f;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
