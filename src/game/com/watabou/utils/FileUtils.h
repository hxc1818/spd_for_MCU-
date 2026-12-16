// SPD C++17 port -- com.watabou.utils.FileUtils (SPN v4.0.3)
//
// Faithful port of
//   SPD-classes/src/main/java/com/watabou/utils/FileUtils.java
//
// WHAT THIS IS: the save-file layer. Callers name a file or directory; this
// class resolves it against a default base path and reads/writes whole files,
// lists and removes directories, and serialises a Bundle to/from disk with a
// temp-file swap so an interrupted save cannot corrupt the original.
//
// PORT NOTES
//   * libGDX's FileHandle is replaced by the path String plus the HAL file
//     group (src/hal/hal.h): exists/size/read/write/open/mkdir/list/remove/
//     rename. A FileHandle is just a path with helpers, so every operation
//     maps one-to-one.
//   * Files.FileType selects a libGDX root (Classpath/Internal/External/
//     Absolute/Local). This port has ONE HAL namespace (relative paths are
//     under the writable root, absolute paths pass through), so the type no
//     longer changes the path; it is kept because callers and tests pin it,
//     and a future asset mount can map Classpath/Internal without touching
//     call sites. Java's `basePath + name` concatenation is unchanged.
//   * Java throws IOException from bundleFromFile/bundleToFile. With
//     exceptions disabled these return bool and report the HAL/Bundle error;
//     the caller decides whether to abort (docs/PORTING.md).
//   * cleanTempFiles cannot compare timestamps: the HAL has no mtime call. A
//     valid temp file replaces an invalid original, and is discarded when the
//     original is also valid (Java would keep the newer one). Documented at
//     the call site; the conservative choice never loses a readable save.
#pragma once

#include <cstdint>
#include <optional>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class FileUtils {
public:
	// Java: com.badlogic.gdx.Files.FileType.
	enum class FileType {
		Classpath,
		Internal,
		External,
		Absolute,
		Local,
	};

	// Java: public static void setDefaultFileProperties( FileType type, String path )
	static void setDefaultFileProperties(FileType type, const spd::String& path);

	// Java: public static FileHandle getFileHandle( String name ) (:30-32).
	static spd::String getFileHandle(const spd::String& name);
	// Java: getFileHandle( FileType type, String name ) (:34-36).
	static spd::String getFileHandle(FileType type, const spd::String& name);
	// Java: getFileHandle( FileType type, String basePath, String name ) (:38-52).
	static spd::String getFileHandle(FileType type, const spd::String& basePath,
	                                 const spd::String& name);

	// Java: public static boolean cleanTempFiles() / (String dirName)
	// (:56-100).
	static bool cleanTempFiles();
	static bool cleanTempFiles(const spd::String& dirName);

	// Java: fileExists (:102-105), fileLength (:108-115), deleteFile (:117-119),
	// overwriteFile (:123-127).
	static bool fileExists(const spd::String& name);
	static int64_t fileLength(const spd::String& name);
	static bool deleteFile(const spd::String& name);
	static void overwriteFile(const spd::String& name, int bytes);

	// Java: dirExists (:133-136), deleteDir (:138-147), filesInDir (:149-158).
	static bool dirExists(const spd::String& name);
	static bool deleteDir(const spd::String& name);
	static spd::ArrayList<spd::String> filesInDir(const spd::String& name);

	// Java: public static Bundle bundleFromFile( String fileName ) throws IOException
	// (:162-174). Returns false on a missing/empty file or malformed bundle.
	static bool bundleFromFile(const spd::String& fileName, spd::Bundle& out);

	// Java: public static void bundleToFile( String fileName, Bundle bundle )
	// throws IOException (:178-195).
	static bool bundleToFile(const spd::String& fileName,
	                         const spd::Bundle& bundle);

private:
	// Java: private static Files.FileType defaultFileType = null;
	//       private static String defaultPath = "";
	inline static std::optional<FileType> defaultFileType = std::nullopt;
	inline static spd::String defaultPath = spd::String("");

	// Port-only: Java's `defaultFileType` null is an NPE in the switch; the
	// port reports the same uncaught-exception outcome.
	static FileType requireDefaultType();
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
