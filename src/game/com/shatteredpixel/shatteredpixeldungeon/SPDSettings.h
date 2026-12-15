// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.SPDSettings
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.java
//
// WHAT THIS IS: the named settings table. Every accessor is a key plus a
// default (and sometimes a clamp range) over GameSettings; the static methods
// here are the whole public surface, exactly as in Java. SPDSettings extends
// GameSettings in Java; C++ has no static inheritance, so each accessor calls
// the GameSettings helper directly.
//
// PORT NOTES
//   * The storage backend is GameSettings' in-memory string store (see
//     GameSettings.h); nothing here persists to disk yet.
//   * Side effects that touch unported UI are dropped and documented at the
//     call site: brightness()/visualGrid() would refresh the scene,
//     ignoreSilentMode() would toggle the platform silent switch.
//   * `Languages` (language/system-font fallback) is not ported, so
//     systemFont() defaults to false and language() is absent. interfaceSize()'s
//     "not enough space for full UI" check needs PixelScene.MIN_*_FULL, which is
//     not ported; the stored/default value is returned unchanged.
//   * music()/musicVol()/soundFx()/SFXVol() drive the real HAL-backed
//     Music/Sample facades (noosa/Audio.h), so they keep their side effects.
#pragma once

#include <cstdint>
#include <string>

#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

class SPDSettings {
public:
	// Java uses com.watabou.utils.Point for windowResolution().
	using Point = spd::game::com::watabou::utils::Point;

	// ---------------------------------------------------------------- version
	static constexpr const char* KEY_VERSION = "version";
	static void version(int value);
	static int version();

	// ---------------------------------------------------------------- display
	static constexpr const char* KEY_FULLSCREEN = "fullscreen";
	static constexpr const char* KEY_LANDSCAPE = "force_landscape";
	static constexpr const char* KEY_ZOOM = "zoom";
	static constexpr const char* KEY_BRIGHTNESS = "brightness";
	static constexpr const char* KEY_GRID = "visual_grid";
	static constexpr const char* KEY_CAMERA_FOLLOW = "camera_follow";
	static constexpr const char* KEY_SCREEN_SHAKE = "screen_shake";

	static void fullscreen(bool value);
	static bool fullscreen();
	static void landscape(bool value);
	static bool landscape();
	static void zoom(int value);
	static int zoom();
	static void brightness(int value);
	static int brightness();
	static void visualGrid(int value);
	static int visualGrid();
	static void cameraFollow(int value);
	static int cameraFollow();
	static void screenShake(int value);
	static int screenShake();

	// -------------------------------------------------------------- interface
	static constexpr const char* KEY_UI_SIZE = "full_ui";
	static constexpr const char* KEY_SCALE = "scale";
	static constexpr const char* KEY_QUICK_SWAP = "quickslot_swapper";
	static constexpr const char* KEY_FLIPTOOLBAR = "flipped_ui";
	static constexpr const char* KEY_FLIPTAGS = "flip_tags";
	static constexpr const char* KEY_BARMODE = "toolbar_mode";
	static constexpr const char* KEY_SLOTWATERSKIN = "quickslot_waterskin";
	static constexpr const char* KEY_SYSTEMFONT = "system_font";
	static constexpr const char* KEY_VIBRATION = "vibration";
	static constexpr const char* KEY_GAMES_SORT = "games_sort";

	static void interfaceSize(int value);
	static int interfaceSize();
	static void scale(int value);
	static int scale();
	static void quickSwapper(bool value);
	static bool quickSwapper();
	static void flipToolbar(bool value);
	static bool flipToolbar();
	static void flipTags(bool value);
	static bool flipTags();
	static void toolbarMode(const std::string& value);
	static std::string toolbarMode();
	static void quickslotWaterskin(bool value);
	static bool quickslotWaterskin();
	static void systemFont(bool value);
	static bool systemFont();
	static void vibration(bool value);
	static bool vibration();
	static std::string gamesInProgressSort();
	static void gamesInProgressSort(const std::string& value);

	// ------------------------------------------------------------- game state
	static constexpr const char* KEY_LAST_CLASS = "last_class";
	static constexpr const char* KEY_CHALLENGES = "challenges";
	static constexpr const char* KEY_CUSTOM_SEED = "custom_seed";
	static constexpr const char* KEY_LAST_DAILY = "last_daily";
	static constexpr const char* KEY_INTRO = "intro";
	static constexpr const char* KEY_SUPPORT_NAGGED = "support_nagged";
	static constexpr const char* KEY_VICTORY_NAGGED = "victory_nagged";
	static constexpr const char* KEY_VAULT_INJURE_WARNS = "vault_injure_warns";

	static void intro(bool value);
	static bool intro();
	static void lastClass(int value);
	static int lastClass();
	static void challenges(int value);
	static int challenges();
	static void customSeed(const std::string& value);
	static std::string customSeed();
	static void lastDaily(int64_t value);
	static int64_t lastDaily();
	static void supportNagged(bool value);
	static bool supportNagged();
	static void victoryNagged(bool value);
	static bool victoryNagged();
	static void vaultInjureWarns(int value);
	static int vaultInjureWarns();

	// ------------------------------------------------------------------ input
	static constexpr const char* KEY_CONTROLLER_SENS = "controller_sens";
	static constexpr const char* KEY_MOVE_SENS = "move_sens";

	static void controllerPointerSensitivity(int value);
	static int controllerPointerSensitivity();
	static void movementHoldSensitivity(int value);
	static int movementHoldSensitivity();

	// ----------------------------------------------------------- connectivity
	static constexpr const char* KEY_NEWS = "news";
	static constexpr const char* KEY_UPDATES = "updates";
	static constexpr const char* KEY_BETAS = "betas";
	static constexpr const char* KEY_WIFI = "wifi";
	static constexpr const char* KEY_NEWS_LAST_READ = "news_last_read";

	static void news(bool value);
	static bool news();
	static void updates(bool value);
	static bool updates();
	static void betas(bool value);
	static bool betas();
	static void WiFi(bool value);
	static bool WiFi();
	static void newsLastRead(int64_t lastRead);
	static int64_t newsLastRead();

	// Java: public static boolean newsDefault = true; (writable because the
	// platform may change the default before the first read)
	inline static bool newsDefault = true;

	// ------------------------------------------------------------------ audio
	static constexpr const char* KEY_MUSIC = "music";
	static constexpr const char* KEY_MUSIC_VOL = "music_vol";
	static constexpr const char* KEY_SOUND_FX = "soundfx";
	static constexpr const char* KEY_SFX_VOL = "sfx_vol";
	static constexpr const char* KEY_IGNORE_SILENT = "ignore_silent";
	static constexpr const char* KEY_MUSIC_BG = "music_bg";

	static void music(bool value);
	static bool music();
	static void musicVol(int value);
	static int musicVol();
	static void soundFx(bool value);
	static bool soundFx();
	static void SFXVol(int value);
	static int SFXVol();
	static void ignoreSilentMode(bool value);
	static bool ignoreSilentMode();
	static void playMusicInBackground(bool value);
	static bool playMusicInBackground();

	// --------------------------------------------------------------- window
	static constexpr const char* KEY_WINDOW_WIDTH = "window_width";
	static constexpr const char* KEY_WINDOW_HEIGHT = "window_height";
	static constexpr const char* KEY_WINDOW_MAXIMIZED = "window_maximized";
	static constexpr const char* KEY_FULLSCREEN_MONITOR = "fullscreen_monitor";

	static void windowResolution(const Point& p);
	static Point windowResolution();
	static void windowMaximized(bool value);
	static bool windowMaximized();
	// Java spells the accessor `fulLScreenMonitor`; the name is kept verbatim
	// so a search of the Java source finds the port.
	static void fulLScreenMonitor(int value);
	static int fulLScreenMonitor();
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
