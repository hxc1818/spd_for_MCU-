// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.SPDSettings.
// See SPDSettings.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/Audio.h"
#include "game/com/watabou/utils/DeviceCompat.h"
#include "game/com/watabou/utils/GameSettings.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

using spd::game::com::watabou::utils::GameSettings;

// ------------------------------------------------------------------- version
void SPDSettings::version(int value) { GameSettings::put(KEY_VERSION, value); }
int SPDSettings::version() { return GameSettings::getInt(KEY_VERSION, 0); }

// ------------------------------------------------------------------- display
void SPDSettings::fullscreen(bool value) {
	GameSettings::put(KEY_FULLSCREEN, value);
	// Java: ShatteredPixelDungeon.updateSystemUI()
	ShatteredPixelDungeon::updateSystemUI();
}
bool SPDSettings::fullscreen() {
	return GameSettings::getBoolean(KEY_FULLSCREEN, true);
}

void SPDSettings::landscape(bool value) {
	GameSettings::put(KEY_LANDSCAPE, value);
	// Java: ((ShatteredPixelDungeon) instance).updateDisplaySize()
	ShatteredPixelDungeon::updateDisplaySize();
}
bool SPDSettings::landscape() {
	return GameSettings::getBoolean(KEY_LANDSCAPE, false);
}

void SPDSettings::zoom(int value) { GameSettings::put(KEY_ZOOM, value); }
int SPDSettings::zoom() { return GameSettings::getInt(KEY_ZOOM, 0); }

void SPDSettings::brightness(int value) {
	GameSettings::put(KEY_BRIGHTNESS, value);
	// Java: GameScene.updateFog(). The scene refresh hook is not wired here;
	// FogOfWar reads brightness() when it next redraws.
}
int SPDSettings::brightness() {
	return GameSettings::getInt(KEY_BRIGHTNESS, 0, -2, 2);
}

void SPDSettings::visualGrid(int value) {
	GameSettings::put(KEY_GRID, value);
	// Java: GameScene.updateMap() -- re-resolve the grid layer (GridTileMap
	// reads the setting in its updateMap override).
	scenes::GameScene::updateMap();
}
int SPDSettings::visualGrid() {
	return GameSettings::getInt(KEY_GRID, 0, -1, 2);
}

void SPDSettings::cameraFollow(int value) {
	GameSettings::put(KEY_CAMERA_FOLLOW, value);
}
int SPDSettings::cameraFollow() {
	return GameSettings::getInt(KEY_CAMERA_FOLLOW, 4, 1, 4);
}

void SPDSettings::screenShake(int value) {
	GameSettings::put(KEY_SCREEN_SHAKE, value);
}
int SPDSettings::screenShake() {
	return GameSettings::getInt(KEY_SCREEN_SHAKE, 2, 0, 4);
}

// ----------------------------------------------------------------- interface
void SPDSettings::interfaceSize(int value) {
	GameSettings::put(KEY_UI_SIZE, value);
}
int SPDSettings::interfaceSize() {
	// Java: getInt(KEY_UI_SIZE, DeviceCompat.isDesktop() ? 2 : 0), then a
	// "force mobile UI if there is not enough space" check against
	// PixelScene.MIN_WIDTH_FULL/MIN_HEIGHT_FULL. Those constants are not
	// ported, so the value is returned unchanged.
	return GameSettings::getInt(KEY_UI_SIZE,
	                            spd::game::com::watabou::utils::DeviceCompat::
	                                    isDesktop()
	                                ? 2
	                                : 0);
}

void SPDSettings::scale(int value) { GameSettings::put(KEY_SCALE, value); }
int SPDSettings::scale() { return GameSettings::getInt(KEY_SCALE, 0); }

void SPDSettings::quickSwapper(bool value) {
	GameSettings::put(KEY_QUICK_SWAP, value);
}
bool SPDSettings::quickSwapper() {
	return GameSettings::getBoolean(KEY_QUICK_SWAP, true);
}

void SPDSettings::flipToolbar(bool value) {
	GameSettings::put(KEY_FLIPTOOLBAR, value);
}
bool SPDSettings::flipToolbar() {
	return GameSettings::getBoolean(KEY_FLIPTOOLBAR, false);
}

void SPDSettings::flipTags(bool value) {
	GameSettings::put(KEY_FLIPTAGS, value);
}
bool SPDSettings::flipTags() {
	return GameSettings::getBoolean(KEY_FLIPTAGS, false);
}

void SPDSettings::toolbarMode(const std::string& value) {
	GameSettings::put(KEY_BARMODE, value);
}
std::string SPDSettings::toolbarMode() {
	return GameSettings::getString(KEY_BARMODE,
	                               scenes::PixelScene::landscape() ? "GROUP"
	                                                               : "SPLIT");
}

void SPDSettings::quickslotWaterskin(bool value) {
	GameSettings::put(KEY_SLOTWATERSKIN, value);
}
bool SPDSettings::quickslotWaterskin() {
	return GameSettings::getBoolean(KEY_SLOTWATERSKIN, true);
}

void SPDSettings::systemFont(bool value) {
	GameSettings::put(KEY_SYSTEMFONT, value);
}
bool SPDSettings::systemFont() {
	// Java default: Languages.requiresSmoothFont(language()). Languages is not
	// ported, so the conservative default is false (bitmap font).
	return GameSettings::getBoolean(KEY_SYSTEMFONT, false);
}

void SPDSettings::vibration(bool value) {
	GameSettings::put(KEY_VIBRATION, value);
}
bool SPDSettings::vibration() {
	return GameSettings::getBoolean(KEY_VIBRATION, true);
}

std::string SPDSettings::gamesInProgressSort() {
	return GameSettings::getString(KEY_GAMES_SORT, "level");
}
void SPDSettings::gamesInProgressSort(const std::string& value) {
	GameSettings::put(KEY_GAMES_SORT, value);
}

// ---------------------------------------------------------------- game state
void SPDSettings::intro(bool value) { GameSettings::put(KEY_INTRO, value); }
bool SPDSettings::intro() { return GameSettings::getBoolean(KEY_INTRO, true); }

void SPDSettings::lastClass(int value) {
	GameSettings::put(KEY_LAST_CLASS, value);
}
int SPDSettings::lastClass() {
	return GameSettings::getInt(KEY_LAST_CLASS, 0, 0, 3);
}

void SPDSettings::challenges(int value) {
	GameSettings::put(KEY_CHALLENGES, value);
}
int SPDSettings::challenges() {
	return GameSettings::getInt(KEY_CHALLENGES, 0, 0, Challenges::MAX_VALUE);
}

void SPDSettings::customSeed(const std::string& value) {
	GameSettings::put(KEY_CUSTOM_SEED, value);
}
std::string SPDSettings::customSeed() {
	return GameSettings::getString(KEY_CUSTOM_SEED, std::string(""), 20);
}

void SPDSettings::lastDaily(int64_t value) {
	GameSettings::put(KEY_LAST_DAILY, value);
}
int64_t SPDSettings::lastDaily() {
	return GameSettings::getLong(KEY_LAST_DAILY, 0);
}

void SPDSettings::supportNagged(bool value) {
	GameSettings::put(KEY_SUPPORT_NAGGED, value);
}
bool SPDSettings::supportNagged() {
	return GameSettings::getBoolean(KEY_SUPPORT_NAGGED, false);
}

void SPDSettings::victoryNagged(bool value) {
	GameSettings::put(KEY_VICTORY_NAGGED, value);
}
bool SPDSettings::victoryNagged() {
	return GameSettings::getBoolean(KEY_VICTORY_NAGGED, false);
}

void SPDSettings::vaultInjureWarns(int value) {
	GameSettings::put(KEY_VAULT_INJURE_WARNS, value);
}
int SPDSettings::vaultInjureWarns() {
	return GameSettings::getInt(KEY_VAULT_INJURE_WARNS, 0);
}

// --------------------------------------------------------------------- input
void SPDSettings::controllerPointerSensitivity(int value) {
	GameSettings::put(KEY_CONTROLLER_SENS, value);
}
int SPDSettings::controllerPointerSensitivity() {
	return GameSettings::getInt(KEY_CONTROLLER_SENS, 5, 1, 10);
}

void SPDSettings::movementHoldSensitivity(int value) {
	GameSettings::put(KEY_MOVE_SENS, value);
}
int SPDSettings::movementHoldSensitivity() {
	return GameSettings::getInt(KEY_MOVE_SENS, 3, 0, 4);
}

// -------------------------------------------------------------- connectivity
void SPDSettings::news(bool value) { GameSettings::put(KEY_NEWS, value); }
bool SPDSettings::news() {
	return GameSettings::getBoolean(KEY_NEWS, newsDefault);
}

void SPDSettings::updates(bool value) {
	GameSettings::put(KEY_UPDATES, value);
}
bool SPDSettings::updates() {
	return GameSettings::getBoolean(KEY_UPDATES, true);
}

void SPDSettings::betas(bool value) { GameSettings::put(KEY_BETAS, value); }
bool SPDSettings::betas() {
	// Java default: Game.version contains "BETA" or "RC". The C++ shell does
	// not carry a version string, so the default is false.
	return GameSettings::getBoolean(KEY_BETAS, false);
}

void SPDSettings::WiFi(bool value) { GameSettings::put(KEY_WIFI, value); }
bool SPDSettings::WiFi() { return GameSettings::getBoolean(KEY_WIFI, true); }

void SPDSettings::newsLastRead(int64_t lastRead) {
	GameSettings::put(KEY_NEWS_LAST_READ, lastRead);
}
int64_t SPDSettings::newsLastRead() {
	return GameSettings::getLong(KEY_NEWS_LAST_READ, 0);
}

// --------------------------------------------------------------------- audio
void SPDSettings::music(bool value) {
	// Java: Music.INSTANCE.enable(value); put(KEY_MUSIC, value);
	spd::game::com::watabou::noosa::Music::instance().enable(value);
	GameSettings::put(KEY_MUSIC, value);
}
bool SPDSettings::music() {
	return GameSettings::getBoolean(KEY_MUSIC, true);
}

void SPDSettings::musicVol(int value) {
	// Java: Music.INSTANCE.volume(value*value/100f)
	spd::game::com::watabou::noosa::Music::instance().volume(
	    static_cast<float>(value) * static_cast<float>(value) / 100.0f);
	GameSettings::put(KEY_MUSIC_VOL, value);
}
int SPDSettings::musicVol() {
	return GameSettings::getInt(KEY_MUSIC_VOL, 10, 0, 10);
}

void SPDSettings::soundFx(bool value) {
	// Java: Sample.INSTANCE.enable(value); put(KEY_SOUND_FX, value);
	spd::game::com::watabou::noosa::Sample::instance().enable(value);
	GameSettings::put(KEY_SOUND_FX, value);
}
bool SPDSettings::soundFx() {
	return GameSettings::getBoolean(KEY_SOUND_FX, true);
}

void SPDSettings::SFXVol(int value) {
	spd::game::com::watabou::noosa::Sample::instance().volume(
	    static_cast<float>(value) * static_cast<float>(value) / 100.0f);
	GameSettings::put(KEY_SFX_VOL, value);
}
int SPDSettings::SFXVol() {
	return GameSettings::getInt(KEY_SFX_VOL, 10, 0, 10);
}

void SPDSettings::ignoreSilentMode(bool value) {
	GameSettings::put(KEY_IGNORE_SILENT, value);
	// Java: Game.platform.setHonorSilentSwitch(!value). PlatformSupport's
	// silent-switch hook is a no-op on the HAL, so nothing to call.
}
bool SPDSettings::ignoreSilentMode() {
	return GameSettings::getBoolean(KEY_IGNORE_SILENT, false);
}

void SPDSettings::playMusicInBackground(bool value) {
	GameSettings::put(KEY_MUSIC_BG, value);
}
bool SPDSettings::playMusicInBackground() {
	return GameSettings::getBoolean(KEY_MUSIC_BG, true);
}

// -------------------------------------------------------------------- window
void SPDSettings::windowResolution(const Point& p) {
	GameSettings::put(KEY_WINDOW_WIDTH, p.x);
	GameSettings::put(KEY_WINDOW_HEIGHT, p.y);
}
SPDSettings::Point SPDSettings::windowResolution() {
	return Point(GameSettings::getInt(KEY_WINDOW_WIDTH, 800, 720, INT32_MAX),
	             GameSettings::getInt(KEY_WINDOW_HEIGHT, 600, 400, INT32_MAX));
}

void SPDSettings::windowMaximized(bool value) {
	GameSettings::put(KEY_WINDOW_MAXIMIZED, value);
}
bool SPDSettings::windowMaximized() {
	return GameSettings::getBoolean(KEY_WINDOW_MAXIMIZED, false);
}

void SPDSettings::fulLScreenMonitor(int value) {
	GameSettings::put(KEY_FULLSCREEN_MONITOR, value);
}
int SPDSettings::fulLScreenMonitor() {
	return GameSettings::getInt(KEY_FULLSCREEN_MONITOR, 0);
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
