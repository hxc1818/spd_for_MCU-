// SPD C++17 port -- com.watabou.utils.DeviceCompat.
// See DeviceCompat.h for the port notes.
#include "game/com/watabou/utils/DeviceCompat.h"

#include "compat/compat.h"
#include "game/com/watabou/noosa/Game.h"
#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

DeviceCompat::Os DeviceCompat::os() {
#if defined(_WIN32)
	return Os::Windows;
#elif defined(__APPLE__)
	return Os::MacOsX;
#elif defined(__linux__)
	return Os::Linux;
#else
	return Os::Unknown;
#endif
}

int DeviceCompat::getPlatformVersion() {
	// Desktop has no OS version to report through the HAL; libGDX returns 0
	// there too.
	return 0;
}

bool DeviceCompat::isAndroid() {
	return os() == Os::Android;
}

bool DeviceCompat::isiOS() {
	return os() == Os::IOS;
}

bool DeviceCompat::isDesktop() {
	const Os current = os();
	return current == Os::Windows || current == Os::MacOsX ||
	       current == Os::Linux;
}

bool DeviceCompat::hasHardKeyboard() {
	// Every target is keyboard-driven through the HAL input group.
	return true;
}

bool DeviceCompat::isDebug() {
	// The C++ shell carries no "INDEV" version string.
	return false;
}

void DeviceCompat::log(const char* tag, const char* message) {
	// Java: Gdx.app.log(tag, message). The HAL has no logging group, so the
	// port's non-fatal diagnostic sink takes the formatted line.
	spd::javaLog("[%s] %s", tag != nullptr ? tag : "",
	             message != nullptr ? message : "");
}

float DeviceCompat::getRealPixelScaleX() {
	// libGDX's back buffer is the real framebuffer: the HAL panel geometry
	// here, against the logical Game::width.
	if (noosa::Game::width == 0) {
		return 1.0f;  // Java would divide by zero (Infinity/NaN)
	}
	HalDisplayCaps caps = {};
	hal_display_caps(&caps);
	return static_cast<float>(caps.width) /
	       static_cast<float>(noosa::Game::width);
}

float DeviceCompat::getRealPixelScaleY() {
	if (noosa::Game::height == 0) {
		return 1.0f;
	}
	HalDisplayCaps caps = {};
	hal_display_caps(&caps);
	return static_cast<float>(caps.height) /
	       static_cast<float>(noosa::Game::height);
}

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
