// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndAndroidLocalBackupRestore
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndAndroidLocalBackupRestore.java
//
// WHAT THIS IS: the local backup/restore window -- a DATA icon title, an
// explanatory body, and either "assign folder" (no external folder yet) or
// "backup"/"restore" buttons that show a hard confirmation before touching the
// save files.
//
// PORT NOTES / SEAMS
//   * SEAM: Game.platform.getExternalDataFolder("") is a platform support
//     call that does not exist in the port. A function-pointer provider
//     (the repo's established seam style) supplies the folder string; the
//     default nullptr reproduces Java's null folder (the "assign folder"
//     branch).
//   * SEAM: the folder-creation callback and the actual file read/write are
//     platform I/O; the buttons open their confirmation windows but
//     buttonPressed() is a documented TODO.
//   * normalizeFolderName() is a port-only extraction of Java's
//     substring("%3A"+3)/replaceAll("%20", " ") trimming, so it is testable.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndAndroidLocalBackupRestore : public ui::Window {
public:
	// Java: protected static final int WIDTH_P = 120; WIDTH_L = 144;
	//         MARGIN = 2; BUTTON_HEIGHT = 18;
	static constexpr int WIDTH_P = 120;
	static constexpr int WIDTH_L = 144;
	static constexpr int MARGIN = 2;
	static constexpr int BUTTON_HEIGHT = 18;

	// Java binary name (SPD_REGISTER_WINDOW / makeRestorableWindow key).
	static constexpr const char* JAVA_NAME =
	    "com.shatteredpixel.shatteredpixeldungeon.windows."
	    "WndAndroidLocalBackupRestore";

	WndAndroidLocalBackupRestore();

	// Port-only: Java's folder-name trimming (:110-113).
	static std::string normalizeFolderName(const std::string& uri);

	// SEAM: Game.platform.getExternalDataFolder(""). Returns nullptr for
	// "no external folder", exactly like the Java call on unsupported
	// platforms.
	using BackupFolderProvider = const char* (*)();
	static void setBackupFolderProvider(BackupFolderProvider provider);

private:
	inline static BackupFolderProvider backupFolderProvider_ = nullptr;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
