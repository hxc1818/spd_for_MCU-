// SPD C++17 port -- com.watabou.utils.DeviceCompat (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/DeviceCompat.java
//
// PORT NOTES
//   * libGDX exposes the host OS through SharedLibraryLoader.os, a runtime
//     value. Here the OS is a compile-time fact (the port targets desktop
//     Windows/macOS/Linux), so os() is resolved with preprocessor macros and
//     the enum mirrors com.badlogic.gdx.utils.Os one-for-one. Android/iOS stay
//     in the enum for source fidelity but are NOT build targets: if Android
//     were ever one it would need an explicit __ANDROID__ branch before
//     __linux__, because the NDK defines both.
//   * getPlatformVersion() returns 0. libGDX returns the Android API level or
//     the iOS major version; on desktop it is 0, and the HAL has no OS-version
//     query at all.
//   * hasHardKeyboard() is true: every target is driven by a physical keyboard
//     through the HAL input group, unlike a touchscreen phone.
//   * isDebug() is false: libGDX checks Game.version for "INDEV", and the C++
//     shell does not carry a version string.
//   * log(tag, message) writes "[tag] message" through spd::javaLog(), the
//     port's non-fatal diagnostic sink; the HAL has no logging group.
//   * getRealPixelScaleX/Y divide the HAL panel geometry by Game::width/height
//     (Java divides the Gdx.graphics back-buffer size by the same fields). On
//     the fixed 480x320 panel both are 1.0 unless the game shrinks its logical
//     size; a zero logical dimension yields 1.0f instead of Java's
//     Infinity/NaN.
#pragma once

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class DeviceCompat {
public:
	// Java: com.badlogic.gdx.utils.Os. Same order as the libGDX enum.
	enum class Os {
		Windows,
		MacOsX,
		Linux,
		Android,
		IOS,
		Unknown,
	};

	// Java: getPlatformVersion() (:34-36). Always 0 here.
	static int getPlatformVersion();

	// Resolved at compile time from the host macros; see the header notes.
	static Os os();

	static bool isAndroid();
	static bool isiOS();
	static bool isDesktop();

	static bool hasHardKeyboard();
	static bool isDebug();

	// Java: log(String tag, String message). Java String is a NUL-terminated
	// const char* here, matching the HAL's string convention.
	static void log(const char* tag, const char* message);

	static float getRealPixelScaleX();
	static float getRealPixelScaleY();
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
