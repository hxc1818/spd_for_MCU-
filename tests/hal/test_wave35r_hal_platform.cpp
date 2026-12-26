// Tests for the SPD hal-platform wave 35R batch: the remaining watabou
// utility classes, SPDSettings/GameSettings, ControllerHandler and the HAL
// platform surface.
//
// WHAT THIS PINS
//  1. BitmapCache: layer/asset ids, same-object caching, failed loads are not
//     cached, clear(layer)/clear() release the layers.
//  2. BitmapFilm: the full-bitmap null frame and the rows-major grid ids.
//  3. GameSettings: defaults, put/get round-trips, clamp-and-write-back, the
//     string max-length rule and libGDX's string-backed parsing quirks.
//  4. SPDSettings: every ported default and clamp range, plus the HAL-backed
//     audio side effects.
//  5. DeviceCompat: desktop facts on this target and the pixel-scale maths.
//  6. PlatformSupport: zero safe insets, no-op hooks, and the HAL-backed
//     external data folder/file bridge.
//  7. ControllerHandler: button mapping, D-pad range, controller type names,
//     stick/trigger axes and the controller pointer state.
//  8. News/Updates: the service seam, one-hour check cache, unread counting
//     and the update-available state.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/news/News.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/updates/Updates.h"
#include "game/com/watabou/input/ControllerHandler.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Audio.h"
#include "game/com/watabou/utils/BitmapCache.h"
#include "game/com/watabou/utils/BitmapFilm.h"
#include "game/com/watabou/utils/DeviceCompat.h"
#include "game/com/watabou/utils/GameSettings.h"
#include "game/com/watabou/utils/PlatformSupport.h"
#include "hal/hal.h"
#include "hal_stub.h"

using spd::game::com::watabou::input::ControllerHandler;
using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::utils::BitmapCache;
using spd::game::com::watabou::utils::BitmapFilm;
using spd::game::com::watabou::utils::DeviceCompat;
using spd::game::com::watabou::utils::GameSettings;
using spd::game::com::watabou::utils::PlatformSupport;
using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::Rect;
using spd::game::com::watabou::utils::RectF;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDSettings;

namespace news = spd::game::com::shatteredpixel::shatteredpixeldungeon::services::news;
namespace updates =
    spd::game::com::shatteredpixel::shatteredpixeldungeon::services::updates;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

bool near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// ------------------------------------------------ BitmapCache loader seam
int g_loads = 0;

std::shared_ptr<Bitmap> testLoader(const std::string& assetName) {
	++g_loads;
	if (assetName == "missing.png") return nullptr;
	return std::make_shared<Bitmap>(3, 2, 0xFF00FF00u);
}

// ------------------------------------------- PlatformSupport test subclass
class TestPlatform : public PlatformSupport {
public:
	bool displaySizeUpdated = false;
	bool systemUIUpdated = false;

	void updateDisplaySize() override { displaySizeUpdated = true; }
	void updateSystemUI() override { systemUIUpdated = true; }
	bool connectedToUnmeteredNetwork() override { return false; }
	bool supportsVibration() override { return false; }
};

class RecordingFolderCallback : public PlatformSupport::FolderCreationCallback {
public:
	bool called = false;
	std::string name;

	void call(const char* foldername) override {
		called = true;
		name = foldername != nullptr ? foldername : "<null>";
	}
};

void testBitmapCache() {
	const auto a = BitmapCache::get("a.png");
	check(a != nullptr, "BitmapCache loads an asset through the seam");
	check(g_loads == 1, "the first get() calls the loader once");
	const auto a2 = BitmapCache::get("a.png");
	check(a2 == a, "the second get() returns the same Bitmap");
	check(g_loads == 1, "a cached asset does not reload");

	const auto layered = BitmapCache::get("layer2", "a.png");
	check(layered != nullptr && layered != a,
	      "the same asset name in another layer is a different entry");
	check(g_loads == 2, "another layer loads the asset again");
	check(BitmapCache::get("layer2", "a.png") == layered,
	      "the layered entry is cached");
	check(BitmapCache::loadedCount() == 2, "two bitmaps are cached");

	const auto missing = BitmapCache::get("missing.png");
	check(missing == nullptr, "a failed load returns null like Java");
	check(BitmapCache::get("missing.png") == nullptr,
	      "a failed load is retried (never cached)");
	check(g_loads == 4, "the failed asset was attempted twice");

	BitmapCache::clear("layer2");
	check(BitmapCache::loadedCount() == 1, "clear(layer) drops that layer only");
	check(BitmapCache::get("a.png") == a,
	      "the default layer survived clear(layer2)");

	BitmapCache::clear();
	check(BitmapCache::loadedCount() == 0, "clear() drops every layer");

	BitmapCache::setLoader(nullptr);
	check(BitmapCache::get("a.png") == nullptr,
	      "without a loader get() returns null (Java's exception path)");
	BitmapCache::setLoader(testLoader);
}

void testBitmapFilm() {
	auto bitmap = std::make_shared<Bitmap>(8, 6);

	BitmapFilm full(bitmap);
	check(full.getNull() != nullptr, "the full-bitmap frame exists under null");
	check(full.getNull()->left == 0 && full.getNull()->top == 0 &&
	          full.getNull()->right == 8 && full.getNull()->bottom == 6,
	      "the full frame is the whole bitmap");

	BitmapFilm grid(bitmap, 4, 3);
	check(grid.getNull() == nullptr,
	      "the grid constructor does not install the null frame");
	check(grid.get(0) != nullptr && grid.get(0)->left == 0 &&
	          grid.get(0)->top == 0 && grid.get(0)->right == 4 &&
	          grid.get(0)->bottom == 3,
	      "cell 0 is the top-left 4x3 rect");
	check(grid.get(1)->left == 4 && grid.get(1)->top == 0,
	      "cell 1 is to the right (cols-major id)");
	check(grid.get(2)->left == 0 && grid.get(2)->top == 3,
	      "cell 2 wraps to the next row");
	check(grid.get(3)->left == 4 && grid.get(3)->top == 3,
	      "cell 3 is bottom-right");
	check(grid.get(4) == nullptr, "a missing id is Java's null");

	grid.add(42, Rect(1, 2, 3, 4));
	check(grid.get(42) != nullptr && grid.get(42)->left == 1 &&
	          grid.get(42)->bottom == 4,
	      "add() stores a custom frame");

	grid.addNull(Rect(0, 0, 2, 2));
	check(grid.getNull() != nullptr && grid.getNull()->right == 2,
	      "addNull() stores under the null key");
}

void testGameSettings() {
	GameSettings::clearAll();

	check(!GameSettings::contains("k"), "an empty store contains nothing");
	check(GameSettings::getInt("k", 7) == 7, "a missing int is the default");

	GameSettings::put("k", 5);
	check(GameSettings::contains("k"), "put() creates the key");
	check(GameSettings::getInt("k", 7) == 5, "a stored int is returned");

	check(GameSettings::getInt("k", 0, 0, 4) == 4,
	      "an out-of-range value is gated to max");
	check(GameSettings::getInt("k", 0, 0, 4) == 4,
	      "the gated value was written back");
	check(GameSettings::getInt("fresh", 99, 0, 4) == 4,
	      "the default is gated too (Java clamps after the read)");
	check(GameSettings::getInt("fresh2", 99, 0, 100) == 99,
	      "an in-range default is returned unchanged");

	GameSettings::put("l", static_cast<int64_t>(1234567890123LL));
	check(GameSettings::getLong("l", 0) == 1234567890123LL,
	      "a long round-trips");
	check(GameSettings::getLong("l", 0, 0, 100) == 100,
	      "a long is gated like Java's float-based gate");

	GameSettings::put("b", true);
	check(GameSettings::getBoolean("b", false), "a stored boolean is true");
	GameSettings::put("bs", std::string("TRUE"));
	check(GameSettings::getBoolean("bs", false),
	      "Boolean.parseBoolean ignores case");
	GameSettings::put("bx", std::string("yes"));
	check(!GameSettings::getBoolean("bx", true),
	      "a non-\"true\" string parses to false, not the default");

	GameSettings::put("s", std::string("hello"));
	check(GameSettings::getString("s", "x") == "hello",
	      "a stored string is returned");
	check(GameSettings::getString("s", "x", 3) == "x",
	      "an over-long string returns the default");
	check(GameSettings::getString("s", "x") == "x",
	      "and the default was written back");

	GameSettings::put("bad", std::string("abc"));
	check(GameSettings::getInt("bad", 11) == 11,
	      "an unparseable int falls back to the default");
	check(GameSettings::getString("bad", "x") == "11",
	      "and Java's catch writes the default back");
	GameSettings::put("bad", std::string("abc"));
	check(GameSettings::getLong("bad", 22) == 22,
	      "an unparseable long falls back to the default");
	check(GameSettings::getString("bad", "x") == "22",
	      "the long default is written back too");

	GameSettings::clearAll();
	check(!GameSettings::contains("k"), "clearAll() empties the store");

	// Disk persistence round-trip (escaped chars: '=', '\\', '\n').
	const char* const prefsFile = "test_prefs_roundtrip.xml";
	GameSettings::load(prefsFile);
	GameSettings::put("p_int", 42);
	GameSettings::put("p_long", static_cast<int64_t>(9876543210123LL));
	GameSettings::put("p_bool", true);
	GameSettings::put("p_str", std::string("a=b\\c\nd"));

	GameSettings::clearAll();
	check(!GameSettings::contains("p_int"), "clearAll drops in-memory keys");

	GameSettings::load(prefsFile);
	check(GameSettings::getInt("p_int", 0) == 42,
	      "persisted int round-trips across load()");
	check(GameSettings::getLong("p_long", 0) == 9876543210123LL,
	      "persisted long round-trips across load()");
	check(GameSettings::getBoolean("p_bool", false),
	      "persisted bool round-trips across load()");
	check(GameSettings::getString("p_str", "") == "a=b\\c\nd",
	      "persisted escaped string round-trips across load()");

	GameSettings::setPersistenceEnabled(false);
	GameSettings::clearAll();
	(void)hal_files_remove(prefsFile);
}

void testSPDSettings() {
	GameSettings::clearAll();

	check(SPDSettings::fullscreen(), "fullscreen defaults to true");
	check(SPDSettings::brightness() == 0, "brightness defaults to 0");
	SPDSettings::brightness(5);
	check(SPDSettings::brightness() == 2, "brightness clamps to 2");
	SPDSettings::brightness(-5);
	check(SPDSettings::brightness() == -2, "brightness clamps to -2");

	check(SPDSettings::visualGrid() == 0, "visual grid defaults to 0");
	SPDSettings::visualGrid(5);
	check(SPDSettings::visualGrid() == 2, "visual grid clamps to 2");
	SPDSettings::visualGrid(-5);
	check(SPDSettings::visualGrid() == -1, "visual grid clamps to -1");

	check(SPDSettings::cameraFollow() == 4, "camera follow defaults to 4");
	SPDSettings::cameraFollow(0);
	check(SPDSettings::cameraFollow() == 1, "camera follow clamps to 1");

	check(SPDSettings::screenShake() == 2, "screen shake defaults to 2");
	SPDSettings::screenShake(9);
	check(SPDSettings::screenShake() == 4, "screen shake clamps to 4");

	check(SPDSettings::quickslotWaterskin(),
	      "quickslot waterskin defaults to true");
	SPDSettings::quickslotWaterskin(false);
	check(!SPDSettings::quickslotWaterskin(), "the waterskin flag round-trips");

	check(SPDSettings::lastClass() == 0, "last class defaults to 0");
	SPDSettings::lastClass(9);
	check(SPDSettings::lastClass() == 3, "last class clamps to 3");

	check(SPDSettings::challenges() == 0, "challenges default to 0");
	SPDSettings::challenges(
	    spd::game::com::shatteredpixel::shatteredpixeldungeon::Challenges::
	            MAX_VALUE +
	    100);
	check(SPDSettings::challenges() ==
	          spd::game::com::shatteredpixel::shatteredpixeldungeon::Challenges::
	              MAX_VALUE,
	      "challenges clamp to MAX_VALUE");

	check(SPDSettings::customSeed().empty(), "custom seed defaults to empty");
	SPDSettings::customSeed("012345678901234567890123");  // 24 chars
	check(SPDSettings::customSeed().empty(),
	      "a seed longer than 20 is rejected and reset");
	SPDSettings::customSeed("abc");
	check(SPDSettings::customSeed() == "abc", "a short seed round-trips");

	check(SPDSettings::controllerPointerSensitivity() == 5,
	      "controller sensitivity defaults to 5");
	SPDSettings::controllerPointerSensitivity(0);
	check(SPDSettings::controllerPointerSensitivity() == 1,
	      "controller sensitivity clamps to 1");
	check(SPDSettings::movementHoldSensitivity() == 3,
	      "movement sensitivity defaults to 3");
	SPDSettings::movementHoldSensitivity(9);
	check(SPDSettings::movementHoldSensitivity() == 4,
	      "movement sensitivity clamps to 4");

	check(SPDSettings::news(), "news defaults to newsDefault (true)");
	SPDSettings::newsDefault = false;
	GameSettings::clearAll();
	check(!SPDSettings::news(), "news follows a changed newsDefault");
	SPDSettings::newsDefault = true;
	check(SPDSettings::updates(), "updates default to true");
	check(!SPDSettings::betas(), "betas default to false (no version string)");
	check(SPDSettings::WiFi(), "WiFi defaults to true");
	check(SPDSettings::newsLastRead() == 0, "news last-read defaults to 0");
	SPDSettings::newsLastRead(123456789);
	check(SPDSettings::newsLastRead() == 123456789,
	      "news last-read round-trips");

	check(SPDSettings::musicVol() == 10, "music volume defaults to 10");
	SPDSettings::musicVol(7);
	check(SPDSettings::musicVol() == 7, "music volume round-trips");
	check(near(spd::game::com::watabou::noosa::Music::instance().volume(),
	           0.49f),
	      "musicVol drives Music.volume(v*v/100)");
	check(SPDSettings::SFXVol() == 10, "SFX volume defaults to 10");
	SPDSettings::SFXVol(3);
	check(SPDSettings::SFXVol() == 3, "SFX volume round-trips");
	check(near(spd::game::com::watabou::noosa::Sample::instance().volume(),
	           0.09f),
	      "SFXVol drives Sample.volume(v*v/100)");
	check(SPDSettings::music(), "music defaults to on");
	check(SPDSettings::soundFx(), "sound FX default to on");

	check(SPDSettings::windowResolution().x == 800 &&
	          SPDSettings::windowResolution().y == 600,
	      "the window defaults to 800x600");
	SPDSettings::windowResolution(SPDSettings::Point(1024, 768));
	check(SPDSettings::windowResolution().x == 1024 &&
	          SPDSettings::windowResolution().y == 768,
	      "the window resolution round-trips");
	SPDSettings::windowResolution(SPDSettings::Point(0, 0));
	check(SPDSettings::windowResolution().x == 720 &&
	          SPDSettings::windowResolution().y == 400,
	      "the window resolution clamps to 720x400");

	const int savedW = Game::width;
	const int savedH = Game::height;
	Game::width = 480;
	Game::height = 320;
	GameSettings::clearAll();
	check(SPDSettings::toolbarMode() == "GROUP",
	      "toolbar mode defaults to GROUP in landscape");
	Game::width = 320;
	Game::height = 480;
	check(SPDSettings::toolbarMode() == "SPLIT",
	      "toolbar mode defaults to SPLIT in portrait");
	SPDSettings::toolbarMode("GROUP");
	check(SPDSettings::toolbarMode() == "GROUP",
	      "a stored toolbar mode wins over the screen shape");
	Game::width = savedW;
	Game::height = savedH;

	GameSettings::clearAll();
}

void testDeviceCompat() {
	check(DeviceCompat::isDesktop(), "this target is desktop");
	check(!DeviceCompat::isAndroid(), "this target is not Android");
	check(!DeviceCompat::isiOS(), "this target is not iOS");
	check(DeviceCompat::hasHardKeyboard(), "desktop has a hard keyboard");
	check(!DeviceCompat::isDebug(), "the shell has no INDEV version");
	check(DeviceCompat::getPlatformVersion() == 0,
	      "desktop reports platform version 0");

	const int savedW = Game::width;
	const int savedH = Game::height;
	Game::width = HAL_DISPLAY_W;
	Game::height = HAL_DISPLAY_H;
	check(near(DeviceCompat::getRealPixelScaleX(), 1.0f),
	      "pixel scale X is 1 at native width");
	check(near(DeviceCompat::getRealPixelScaleY(), 1.0f),
	      "pixel scale Y is 1 at native height");
	Game::width = HAL_DISPLAY_W / 2;
	check(near(DeviceCompat::getRealPixelScaleX(), 2.0f),
	      "pixel scale X doubles at half the logical width");
	Game::width = 0;
	check(near(DeviceCompat::getRealPixelScaleX(), 1.0f),
	      "a zero logical width yields 1.0 (guard, not Infinity)");
	Game::width = savedW;
	Game::height = savedH;
}

void testPlatformSupport() {
	TestPlatform platform;

	const RectF all = platform.getSafeInsets(PlatformSupport::INSET_ALL);
	check(all.left == 0 && all.top == 0 && all.right == 0 &&
	          all.bottom == 0,
	      "the fixed panel has zero safe insets");
	const RectF cutout = platform.getDisplayCutout();
	check(cutout.left == 0 && cutout.right == 0,
	      "there is no display cutout");
	check(platform.supportsFullScreen(), "desktop supports fullscreen");
	check(!platform.connectedToUnmeteredNetwork(),
	      "the subclass reports no unmetered network");
	check(!platform.supportsVibration(), "the subclass reports no vibration");
	platform.vibrate(100);  // must not crash
	platform.setHonorSilentSwitch(true);
	platform.setOnscreenKeyboardVisible(true, true);
	check(!platform.openURI("https://example.com"),
	      "openURI is unsupported without a HAL network group");

	platform.updateDisplaySize();
	platform.updateSystemUI();
	check(platform.displaySizeUpdated, "updateDisplaySize reaches the subclass");
	check(platform.systemUIUpdated, "updateSystemUI reaches the subclass");

	hal_files_init();
	const std::string root = hal_stub_files_reset("w35r_platform");
	hal_files_mkdirs(root.c_str());
	// The HAL cannot cheaply tell a file from a directory, so the port checks
	// existence only; use a real file so the check works on every host (the
	// stub's exists() cannot see a directory on Windows).
	const std::string marker = root + "/marker.bin";
	check(hal_files_write(marker.c_str(), "x", 1) == 1, "marker written");
	check(platform.getExternalDataFolder(marker.c_str()) == marker,
	      "an existing external path is returned");
	check(platform.getExternalDataFolder("no-such-folder-xyz").empty(),
	      "a missing external folder is empty (Java null)");

	HalFile* out = platform.writeExternalDataFile(root, "x.bin");
	check(out != nullptr, "writeExternalDataFile opens a HAL stream");
	check(hal_files_write_at(out, "abcd", 4) == 4, "the stream writes");
	hal_files_close(out);
	check(hal_files_size((root + "/x.bin").c_str()) == 4,
	      "the external file exists with 4 bytes");

	HalFile* in = platform.readExternalDataFile(root, "x.bin");
	check(in != nullptr, "readExternalDataFile opens a HAL stream");
	char buffer[8] = {};
	check(hal_files_read_at(in, buffer, 4) == 4, "the stream reads");
	check(std::memcmp(buffer, "abcd", 4) == 0, "the bytes round-trip");
	hal_files_close(in);

	RecordingFolderCallback callback;
	const std::string created = root + "/newdir";
	platform.createExternalDataFolder(created.c_str(), callback);
	check(callback.called && callback.name == created,
	      "createExternalDataFolder creates and reports the folder");

	hal_files_shutdown();
}

void testControllerHandler() {
	ControllerHandler::reset();

	ControllerHandler::Mapping mapping;
	mapping.buttonA = 0;
	mapping.buttonB = 1;
	mapping.buttonX = 2;
	mapping.buttonY = 3;
	mapping.buttonBack = 4;
	mapping.buttonStart = 5;
	mapping.buttonL1 = 6;
	mapping.buttonL2 = 7;
	mapping.buttonR1 = 8;
	mapping.buttonR2 = 9;
	mapping.buttonDpadUp = 10;
	mapping.buttonDpadDown = 11;
	mapping.buttonDpadLeft = 12;
	mapping.buttonDpadRight = 13;
	mapping.buttonLeftStick = 14;
	mapping.buttonRightStick = 15;
	mapping.axisLeftX = 0;
	mapping.axisLeftY = 1;
	mapping.axisRightX = 2;
	mapping.axisRightY = 3;

	check(ControllerHandler::buttonToKey(mapping, 0) ==
	          ControllerHandler::Key::A,
	      "button A maps");
	check(ControllerHandler::buttonToKey(mapping, 4) ==
	          ControllerHandler::Key::SELECT,
	      "the back button maps to SELECT");
	check(ControllerHandler::buttonToKey(mapping, 13) ==
	          ControllerHandler::Key::DPAD_RIGHT,
	      "the D-pad right button maps");
	check(ControllerHandler::buttonToKey(mapping, 99) ==
	          ControllerHandler::Key::UNKNOWN,
	      "an unmapped button is UNKNOWN");

	check(ControllerHandler::typeForName("Xbox Controller") ==
	          ControllerHandler::ControllerType::XBOX,
	      "an Xbox name is detected");
	check(ControllerHandler::typeForName("PS4 Controller") ==
	          ControllerHandler::ControllerType::PLAYSTATION,
	      "a PS name is detected (Java's \"PS\" contains)");
	check(ControllerHandler::typeForName("Nintendo Switch Pro") ==
	          ControllerHandler::ControllerType::NINTENDO,
	      "a Nintendo name is detected");
	check(ControllerHandler::typeForName("Generic Pad") ==
	          ControllerHandler::ControllerType::OTHER,
	      "an unknown name is OTHER");

	ControllerHandler::connected("PS4 Controller");
	check(ControllerHandler::isControllerConnected(),
	      "connected() marks the pad connected");
	check(ControllerHandler::lastUsedType ==
	          ControllerHandler::ControllerType::PLAYSTATION,
	      "connected() records the type");
	ControllerHandler::disconnected();
	check(!ControllerHandler::isControllerConnected(),
	      "disconnected() clears the connection");
	check(!ControllerHandler::vibrationSupported(),
	      "there is no vibration actuator");

	check(ControllerHandler::axisMoved(mapping, 0, 0.5f, true) ==
	          ControllerHandler::Key::UNKNOWN,
	      "a left-stick axis is not a button");
	check(near(ControllerHandler::leftStickPosition.x, 0.5f),
	      "the left stick x updates");
	ControllerHandler::axisMoved(mapping, 3, -0.25f, true);
	check(near(ControllerHandler::rightStickPosition.y, -0.25f),
	      "the right stick y updates");

	check(ControllerHandler::axisMoved(mapping, 4, 1.0f, true) ==
	          ControllerHandler::Key::L2,
	      "L2 fires when the desktop trigger reaches 1");
	check(near(ControllerHandler::l2Trigger(), 1.0f), "L2 value latched");
	check(ControllerHandler::axisMoved(mapping, 4, 0.5f, true) ==
	          ControllerHandler::Key::UNKNOWN,
	      "a partial trigger value is not an edge");
	check(near(ControllerHandler::l2Trigger(), 0.5f), "L2 value updates");
	check(ControllerHandler::axisMoved(mapping, 4, 1.0f, false) ==
	          ControllerHandler::Key::UNKNOWN,
	      "the trigger is ignored when not desktop");
	check(ControllerHandler::axisMoved(mapping, 5, 1.0f, true) ==
	          ControllerHandler::Key::R2,
	      "R2 fires when the desktop trigger reaches 1");

	check(ControllerHandler::isControllerKey(ControllerHandler::Key::UNKNOWN),
	      "Java treats key code 0 (UNKNOWN) as a controller key");
	check(ControllerHandler::isControllerKey(ControllerHandler::Key::A),
	      "A is in [BUTTON_A, BUTTON_MODE]");
	check(ControllerHandler::isControllerKey(ControllerHandler::Key::MODE),
	      "MODE is the top of the button range");
	check(ControllerHandler::isControllerKey(
	          ControllerHandler::Key::DPAD_UP),
	      "the D-pad keys count as controller keys");
	check(!ControllerHandler::isControllerKey(
	          ControllerHandler::Key::COUNT),
	      "the sentinel is not a controller key");

	check(std::strcmp(ControllerHandler::customButtonName(
	                      ControllerHandler::ControllerType::PLAYSTATION,
	                      ControllerHandler::Key::A),
	                  "Cross Button") == 0,
	      "PlayStation names A the Cross button");
	check(ControllerHandler::customButtonName(
	          ControllerHandler::ControllerType::PLAYSTATION,
	          ControllerHandler::Key::L1) == nullptr,
	      "PlayStation has no custom L1 name");
	check(std::strcmp(ControllerHandler::customButtonName(
	                      ControllerHandler::ControllerType::XBOX,
	                      ControllerHandler::Key::L1),
	                  "Left Bumper") == 0,
	      "Xbox names L1 the left bumper");
	check(ControllerHandler::customButtonName(
	          ControllerHandler::ControllerType::XBOX,
	          ControllerHandler::Key::A) == nullptr,
	      "Xbox has no custom A name");
	check(ControllerHandler::customButtonName(
	          ControllerHandler::ControllerType::OTHER,
	          ControllerHandler::Key::DPAD_LEFT) != nullptr,
	      "the D-pad always has a name");

	ControllerHandler::setControllerPointer(true, PointF(10.0f, 20.0f));
	check(ControllerHandler::controllerPointerActive(),
	      "the controller pointer becomes active");
	check(near(ControllerHandler::getControllerPointerPos().x, 10.0f),
	      "the pointer position is the hover position");
	ControllerHandler::setCursorCaptured(true);
	check(!ControllerHandler::controllerPointerActive(),
	      "a captured cursor hides the controller pointer");
	ControllerHandler::setCursorCaptured(false);
	check(ControllerHandler::controllerPointerActive(),
	      "releasing the cursor shows it again");
	ControllerHandler::setControllerPointer(false, PointF());
	check(!ControllerHandler::controllerPointerActive(),
	      "deactivating hides the controller pointer");

	ControllerHandler::updateControllerPointer(PointF(3.0f, 4.0f), false);
	check(near(PointerEvent::currentHoverPos().x, 3.0f) &&
	          near(PointerEvent::currentHoverPos().y, 4.0f),
	      "updateControllerPointer(sendEvent=false) sets the hover pos");

	ControllerHandler::reset();
	check(!ControllerHandler::controllerActive &&
	          !ControllerHandler::isControllerConnected(),
	      "reset() restores the initial state");
}

// ------------------------------------------------------------ News / Updates
int64_t g_fakeNow = 0;
int64_t fakeClock() { return g_fakeNow; }

class FakeNewsService : public news::NewsService {
public:
	int calls = 0;
	bool lastUseMetered = false;
	bool lastForceHTTPS = false;
	NewsResultCallback* callback = nullptr;

	void checkForArticles(bool useMetered, bool forceHTTPS,
	                      NewsResultCallback* cb) override {
		++calls;
		lastUseMetered = useMetered;
		lastForceHTTPS = forceHTTPS;
		callback = cb;
	}
};

class FakeUpdateService : public updates::UpdateService {
public:
	bool prompts = true;
	bool betaChannel = true;
	bool reviews = true;
	int calls = 0;
	bool lastUseMetered = false;
	bool lastIncludeBetas = false;
	UpdateResultCallback* callback = nullptr;
	int launchCalls = 0;
	updates::AvailableUpdateData launched;
	int reviewCalls = 0;
	ReviewResultCallback* reviewCallback = nullptr;
	int openReviewCalls = 0;

	bool supportsUpdatePrompts() override { return prompts; }
	bool supportsBetaChannel() override { return betaChannel; }
	void checkForUpdate(bool useMetered, bool includeBetas,
	                    UpdateResultCallback* cb) override {
		++calls;
		lastUseMetered = useMetered;
		lastIncludeBetas = includeBetas;
		callback = cb;
	}
	void initializeUpdate(const updates::AvailableUpdateData& update) override {
		++launchCalls;
		launched = update;
	}
	bool supportsReviews() override { return reviews; }
	void initializeReview(ReviewResultCallback* cb) override {
		++reviewCalls;
		reviewCallback = cb;
	}
	void openReviewURI() override { ++openReviewCalls; }
};

class TestCallback : public spd::game::com::watabou::utils::Callback {
public:
	bool called = false;
	void call() override { called = true; }
};

void testNews() {
	news::News::clearArticles();
	g_fakeNow = 1000;
	news::News::setClockForTesting(fakeClock);

	check(!news::News::supportsNews(), "no news service by default");
	news::News::checkForNews();  // no-op without a service

	FakeNewsService service;
	news::News::service = &service;
	check(news::News::supportsNews(), "a service enables news");
	check(!news::News::articlesAvailable(), "articles start null");

	news::News::checkForNews();
	check(service.calls == 1, "checkForNews asks the service");
	check(service.callback != nullptr, "the result callback is handed over");
	check(service.lastForceHTTPS, "the C++ seam always asks for HTTPS");
	check(service.lastUseMetered == !SPDSettings::WiFi(),
	      "useMetered is !WiFi()");

	std::vector<news::NewsArticle> list;
	list.push_back(news::NewsArticle("t1", "ICON: NEWS", 2000));
	list.push_back(news::NewsArticle("t2", "", 500));
	service.callback->onArticlesFound(list);
	check(news::News::articlesAvailable(),
	      "delivered articles are available");
	check(news::News::articles().size() == 2, "both articles are kept");
	check(news::News::unreadArticles(0) == 2, "both are unread at time 0");
	check(news::News::unreadArticles(1000) == 1,
	      "Date.after is strict (only 2000 counts)");
	check(news::News::unreadArticles(2000) == 0,
	      "nothing is after the newest date");

	// One-hour cache: strictly less than the delay is skipped.
	g_fakeNow = 1000 + news::News::CHECK_DELAY - 1;
	news::News::checkForNews();
	check(service.calls == 1, "a check within the hour is skipped");
	g_fakeNow = 1000 + news::News::CHECK_DELAY;
	news::News::checkForNews();
	check(service.calls == 2, "exactly one hour later checks again");

	service.callback->onConnectionFailed();
	check(!news::News::articlesAvailable(),
	      "a failed fetch clears the articles");
	news::News::checkForNews();
	check(service.calls == 3,
	      "a failure clears the cache so the next check runs");

	news::NewsArticle dated;
	dated.date = 0;
	check(news::News::parseArticleDate(dated) == "1970-01-01",
	      "epoch milliseconds format as 1970-01-01");
	dated.date = 1700000000000LL;
	check(news::News::parseArticleDate(dated) == "2023-11-14",
	      "milliseconds convert to a UTC date");

	news::News::clearArticles();
	check(!news::News::articlesAvailable(), "clearArticles() empties the cache");
	news::News::service = nullptr;
	news::News::setClockForTesting(nullptr);
}

void testUpdates() {
	updates::Updates::clearUpdate();
	g_fakeNow = 5000;
	updates::Updates::setClockForTesting(fakeClock);

	check(!updates::Updates::supportsUpdates(),
	      "no update service by default");
	check(!updates::Updates::supportsUpdatePrompts(),
	      "no prompts without a service");
	updates::Updates::checkForUpdate();  // no-op

	FakeUpdateService service;
	updates::Updates::service = &service;
	check(updates::Updates::supportsUpdates(), "a service enables updates");
	check(updates::Updates::supportsUpdatePrompts(),
	      "prompts come from the service");
	check(updates::Updates::supportsBetaChannel(),
	      "the beta channel comes from the service");
	check(updates::Updates::supportsReviews(), "reviews come from the service");
	check(!updates::Updates::updateAvailable(),
	      "no update is known initially");
	check(updates::Updates::updateData() == nullptr,
	      "updateData() is null initially");

	updates::Updates::checkForUpdate();
	check(service.calls == 1, "checkForUpdate asks the service");
	check(service.callback != nullptr, "the update callback is handed over");
	check(service.lastUseMetered == !SPDSettings::WiFi(),
	      "useMetered is !WiFi()");
	check(service.lastIncludeBetas == SPDSettings::betas(),
	      "the beta preference is forwarded");

	updates::AvailableUpdateData data;
	data.versionName = "1.2.0";
	data.versionCode = 42;
	data.desc = "notes";
	data.URL = "https://example.com";
	service.callback->onUpdateAvailable(data);
	check(updates::Updates::updateAvailable(),
	      "an available update is recorded");
	check(updates::Updates::updateData() != nullptr &&
	          updates::Updates::updateData()->versionCode == 42,
	      "the update data round-trips");

	g_fakeNow += 1000;
	updates::Updates::checkForUpdate();
	check(service.calls == 1, "a check within the hour is skipped");
	g_fakeNow += updates::Updates::CHECK_DELAY;
	updates::Updates::checkForUpdate();
	check(service.calls == 2, "an hour later checks again");

	service.callback->onNoUpdateFound();
	updates::Updates::checkForUpdate();
	check(service.calls == 2, "a no-update answer also starts the cache");
	g_fakeNow += updates::Updates::CHECK_DELAY;
	updates::Updates::checkForUpdate();
	check(service.calls == 3, "the cache expires again");

	service.callback->onConnectionFailed();
	updates::Updates::checkForUpdate();
	check(service.calls == 4, "a connection failure clears the cache");

	updates::Updates::launchUpdate(data);
	check(service.launchCalls == 1 &&
	          service.launched.versionName == "1.2.0",
	      "launchUpdate forwards the data");

	TestCallback reviewCallback;
	updates::Updates::launchReview(reviewCallback);
	check(service.reviewCalls == 1, "launchReview asks the service");
	service.reviewCallback->onComplete();
	check(reviewCallback.called, "service completion calls the callback");

	updates::Updates::openReviewURI();
	check(service.openReviewCalls == 1, "openReviewURI reaches the service");

	updates::Updates::service = nullptr;
	TestCallback direct;
	updates::Updates::launchReview(direct);
	check(direct.called,
	      "without a service the review callback runs immediately");

	updates::Updates::clearUpdate();
	check(!updates::Updates::updateAvailable(),
	      "clearUpdate() forgets the update");
	updates::Updates::setClockForTesting(nullptr);
}

}  // namespace

int main() {
	hal_files_init();
	BitmapCache::setLoader(testLoader);

	testBitmapCache();
	testBitmapFilm();
	testGameSettings();
	testSPDSettings();
	testDeviceCompat();
	testPlatformSupport();
	testControllerHandler();
	testNews();
	testUpdates();

	BitmapCache::setLoader(nullptr);
	hal_files_shutdown();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave35r_hal_platform: all %d checks passed\n", g_checks);
	return 0;
}
