// SPD C++17 port -- com.watabou.utils.PlatformSupport.
// See PlatformSupport.h for the port notes.
#include "game/com/watabou/utils/PlatformSupport.h"

#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

bool PlatformSupport::supportsFullScreen() {
	// Java's default; fullscreen is a window concept and the desktop backend
	// owns a window.
	return true;
}

RectF PlatformSupport::getSafeInsets(int /*level*/) {
	// Fixed 480x320 panel: no notch, no system bars, so all four insets are
	// zero -- libGDX's desktop answer for getSafeInset*.
	return RectF(0.0f, 0.0f, 0.0f, 0.0f);
}

RectF PlatformSupport::getDisplayCutout() {
	// No cutout on the fixed panel; empty matches Java's `new RectF()`.
	return RectF();
}

void PlatformSupport::vibrate(int /*millis*/) {
	// No vibration actuator in the HAL.
}

void PlatformSupport::setHonorSilentSwitch(bool /*value*/) {
	// No silent switch in the HAL.
}

bool PlatformSupport::openURI(const char* /*uri*/) {
	// The HAL has no network/URI group.
	return false;
}

void PlatformSupport::setOnscreenKeyboardVisible(bool /*value*/,
                                                 bool /*multiline*/) {
	// No on-screen keyboard: every target uses a hardware keyboard.
}

std::string PlatformSupport::getExternalDataFolder(const char* folderName) {
	// Java: Gdx.files.absolute(folderName).exists() && isDirectory()
	//         ? path : null
	// There is one writable HAL root: a bare name is relative to it and an
	// absolute path passes through. The HAL cannot cheaply tell a file from a
	// directory, so only existence is checked. Empty string stands in for
	// Java's null.
	const char* root = hal_files_root();
	if (root == nullptr || root[0] == '\0') {
		return std::string();
	}
	if (folderName != nullptr && hal_files_exists(folderName) > 0) {
		return std::string(folderName);
	}
	return std::string();
}

void PlatformSupport::createExternalDataFolder(
    const char* folderName, FolderCreationCallback& callback) {
	if (folderName == nullptr) {
		callback.call(nullptr);
		return;
	}
	if (hal_files_exists(folderName) > 0) {
		callback.call(folderName);
		return;
	}
	const int made = hal_files_mkdirs(folderName);
	// Java passes null when creation failed; the callback contract is the
	// same here (foldername == nullptr). hal_files_exists() cannot see a
	// directory on every host, so mkdirs' own HAL_OK is the success signal.
	if (made == HAL_OK || hal_files_exists(folderName) > 0) {
		callback.call(folderName);
	} else {
		callback.call(nullptr);
	}
}

HalFile* PlatformSupport::readExternalDataFile(const std::string& folderName,
                                               const std::string& fileName) {
	// Java returns an InputStream; HalFile is the HAL's opaque stream.
	const std::string path = folderName + "/" + fileName;
	return hal_files_open(path.c_str(), "rb");
}

HalFile* PlatformSupport::writeExternalDataFile(const std::string& folderName,
                                                const std::string& fileName) {
	const std::string path = folderName + "/" + fileName;
	return hal_files_open(path.c_str(), "wb");
}

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
