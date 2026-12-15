// SPD C++17 port -- com.watabou.utils.PlatformSupport (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/PlatformSupport.java
//
// WHAT THIS IS: the per-platform policy object the game asks about the things
// that differ between devices -- display resizing, system UI, network
// metering, vibration, URI opening, the on-screen keyboard and the external
// save folder.
//
// PORT NOTES
//   * FONT APIS ARE NOT DECLARED. Java's setupFontGenerators(),
//     getGeneratorForString(), splitforTextBlock(), resetGenerators(),
//     reloadGenerators(), getFont() and the fonts/pageSize/packer/systemfont
//     fields only exist to drive FreeTypeFontGenerator + PixmapPacker +
//     BitmapFont. The C++ port has no renderer font pipeline yet, so this is
//     the seam for a later wave rather than a stub that would silently do
//     nothing.
//   * supportsFullScreen() returns true (Java's default): fullscreen is a
//     window concept and the desktop backend owns a window.
//   * getSafeInsets(level) returns an all-zero RectF and getDisplayCutout()
//     an empty one. The HAL panel is a fixed 480x320 rectangle with no
//     safe-area or notch concept -- exactly what libGDX reports on desktop for
//     getSafeInsetLeft/Top/Right/Bottom. `level` is kept for call-site fidelity
//     and ignored.
//   * vibrate() and setHonorSilentSwitch() are no-ops: the HAL has neither a
//     vibration actuator nor a silent switch.
//   * openURI() returns false: the HAL has no network/URI group.
//   * setOnscreenKeyboardVisible() is a no-op: the HAL has no on-screen
//     keyboard (every target has a hardware keyboard).
//   * read/writeExternalDataFile return HalFile* (hal.h) instead of Java's
//     InputStream/OutputStream -- HalFile is the HAL's opaque stream.
//   * getExternalDataFolder() returns "" where Java returns null, because
//     std::string has no null; callers test .empty().
#pragma once

#include <string>

#include "game/com/watabou/utils/RectF.h"

// Opaque HAL file stream (defined in hal/hal.h). The return types below only
// need the declaration, so the HAL header is not pulled in here.
struct HalFile;

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class PlatformSupport {
public:
	// Java: public static final int INSET_ALL = 3; // all insets, hole
	// punches to nav bars
	static constexpr int INSET_ALL = 3;
	// Java: INSET_LRG = 2 // only big insets, full-size notches and nav bars
	static constexpr int INSET_LRG = 2;
	// Java: INSET_BLK = 1 // only complete blocker assets like navbars
	static constexpr int INSET_BLK = 1;

	// Java: public interface FolderCreationCallback { void call(String); }
	class FolderCreationCallback {
	public:
		virtual ~FolderCreationCallback() = default;
		// foldername is null when creation failed (Java passes null too).
		virtual void call(const char* foldername) = 0;
	};

	virtual ~PlatformSupport() = default;

	// Java: public abstract void updateDisplaySize();
	virtual void updateDisplaySize() = 0;

	// Java: public boolean supportsFullScreen() { return true; }
	virtual bool supportsFullScreen();

	// Java: public RectF getSafeInsets( int level )
	virtual RectF getSafeInsets(int level);

	// Java: public RectF getDisplayCutout()
	virtual RectF getDisplayCutout();

	// Java: public abstract void updateSystemUI();
	virtual void updateSystemUI() = 0;

	// Java: public abstract boolean connectedToUnmeteredNetwork();
	virtual bool connectedToUnmeteredNetwork() = 0;

	// Java: public abstract boolean supportsVibration();
	virtual bool supportsVibration() = 0;

	// Java: public void vibrate( int millis )
	virtual void vibrate(int millis);

	// Java: public void setHonorSilentSwitch( boolean value )
	virtual void setHonorSilentSwitch(bool value);

	// Java: public boolean openURI( String uri )
	virtual bool openURI(const char* uri);

	// Java: public void setOnscreenKeyboardVisible(boolean value,
	//                                             boolean multiline)
	virtual void setOnscreenKeyboardVisible(bool value, bool multiline);

	// Java: public String getExternalDataFolder(String folderName)
	// Returns "" where Java returns null.
	virtual std::string getExternalDataFolder(const char* folderName);

	// Java: public void createExternalDataFolder(String,
	//                                           FolderCreationCallback)
	virtual void createExternalDataFolder(const char* folderName,
	                                      FolderCreationCallback& callback);

	// Java: public InputStream readExternalDataFile(String, String)
	//       public OutputStream writeExternalDataFile(String, String)
	// const char* arguments convert implicitly to std::string.
	virtual HalFile* readExternalDataFile(const std::string& folderName,
	                                      const std::string& fileName);
	virtual HalFile* writeExternalDataFile(const std::string& folderName,
	                                       const std::string& fileName);
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
