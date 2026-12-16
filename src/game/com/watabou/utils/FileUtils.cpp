// SPD C++17 port -- com.watabou.utils.FileUtils.
// See FileUtils.h for the port notes.
#include "game/com/watabou/utils/FileUtils.h"

#include <string>
#include <vector>

#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

namespace {

// One entry of a HAL directory listing, with the directory it came from so
// callers can rebuild Java's `dirName + file.name()`.
struct ListedEntry {
	spd::String name;
	bool isDir = false;
	uint32_t size = 0;
};

int collectEntry(void* user, const HalDirEntry* entry) {
	auto* out = static_cast<std::vector<ListedEntry>*>(user);
	ListedEntry e;
	e.name = spd::String(entry->name);
	e.isDir = entry->is_dir != 0;
	e.size = entry->size;
	out->push_back(e);
	return 0;
}

bool listDir(const spd::String& path, std::vector<ListedEntry>& out) {
	out.clear();
	return hal_files_list(path.c_str(), collectEntry, &out) == HAL_OK;
}

int stopListing(void*, const HalDirEntry*) { return 1; }

// Java: new FileHandle( dir, name ) -- File(parent, child) joins with the
// platform separator when the parent does not already end in one.
spd::String joinPath(const spd::String& dir, const spd::String& name) {
	if (dir.isEmpty() || dir.endsWith("/") || dir.endsWith("\\")) {
		return dir + name;
	}
	return dir + "/" + name;
}

// The HAL has no stat/is-dir call; a directory is exactly a path that can be
// listed.
bool isDirectory(const spd::String& path) {
	return hal_files_list(path.c_str(), stopListing, nullptr) == HAL_OK;
}

bool readWholeFile(const spd::String& path, std::string& out) {
	const int32_t size = hal_files_size(path.c_str());
	if (size <= 0) {
		return false;
	}
	std::vector<char> buffer(static_cast<std::size_t>(size));
	const int32_t got =
	    hal_files_read(path.c_str(), buffer.data(), static_cast<int32_t>(size));
	if (got != size) {
		return false;
	}
	out.assign(buffer.data(), buffer.size());
	return true;
}

bool readBundle(const spd::String& path, spd::Bundle& out) {
	std::string bytes;
	if (!readWholeFile(path, bytes)) {
		return false;
	}
	return spd::Bundle::read(bytes, out);
}

// Java: FileHandle.deleteDirectory() -- recursive. Operates on an already
// resolved path (the HAL rmdir needs an empty directory).
bool removeDirRecursive(const spd::String& path) {
	std::vector<ListedEntry> entries;
	if (listDir(path, entries)) {
		for (const ListedEntry& e : entries) {
			const spd::String child = joinPath(path, e.name);
			if (e.isDir) {
				removeDirRecursive(child);
			} else {
				hal_files_remove(child.c_str());
			}
		}
	}
	return hal_files_rmdir(path.c_str()) == HAL_OK;
}

}  // namespace

// Java: private static Files.FileType defaultFileType = null;
FileUtils::FileType FileUtils::requireDefaultType() {
	if (!defaultFileType.has_value()) {
		// Java dereferences the null in the switch: an uncaught NPE.
		spd::throwJavaException("NullPointerException",
		                        "FileUtils.defaultFileType is null");
	}
	return *defaultFileType;
}

// Java: public static void setDefaultFileProperties( FileType type, String path )
void FileUtils::setDefaultFileProperties(FileType type,
                                         const spd::String& path) {
	defaultFileType = type;
	defaultPath = path;
}

// Java: public static FileHandle getFileHandle( String name ) (:30-32)
spd::String FileUtils::getFileHandle(const spd::String& name) {
	return getFileHandle(requireDefaultType(), defaultPath, name);
}

// Java: getFileHandle( FileType type, String name ) (:34-36)
spd::String FileUtils::getFileHandle(FileType type, const spd::String& name) {
	return getFileHandle(type, spd::String(""), name);
}

// Java: getFileHandle( FileType type, String basePath, String name ) (:38-52)
spd::String FileUtils::getFileHandle(FileType type, const spd::String& basePath,
                                     const spd::String& name) {
	switch (type) {
		case FileType::Classpath:
		case FileType::Internal:
		case FileType::External:
		case FileType::Absolute:
		case FileType::Local:
			// All libGDX roots collapse onto the HAL's single namespace; the
			// concatenation is Java's.
			return basePath + name;
	}
	return spd::String("");
}

// Java: public static boolean cleanTempFiles() (:56-58)
bool FileUtils::cleanTempFiles() { return cleanTempFiles(spd::String("")); }

// Java: public static boolean cleanTempFiles( String dirName ) (:60-100)
bool FileUtils::cleanTempFiles(const spd::String& dirName) {
	std::vector<ListedEntry> entries;
	const bool listed = listDir(dirName, entries);
	bool foundTemp = false;
	if (!listed) {
		return false;
	}
	for (const ListedEntry& file : entries) {
		const spd::String path = joinPath(dirName, file.name);
		if (file.isDir) {
			foundTemp = cleanTempFiles(path) || foundTemp;
		} else if (file.size == 0) {
			hal_files_remove(path.c_str());
		} else if (file.name.endsWith(".spdtmp")) {
			// Java: FileHandle original = ... temp.path().replace(".spdtmp","")
			const spd::String originalPath =
			    path.substring(0, path.length() - 7);
			spd::Bundle temp;
			if (readBundle(path, temp)) {
				spd::Bundle original;
				if (!readBundle(originalPath, original)) {
					// The base file is missing/corrupt: keep the temp data.
					hal_files_rename(path.c_str(), originalPath.c_str());
				} else {
					// No mtime in the HAL: both readable, keep the base file.
					// (Java keeps the newer one.) See FileUtils.h.
					hal_files_remove(path.c_str());
				}
			} else {
				hal_files_remove(path.c_str());
			}
			foundTemp = true;
		}
	}
	return foundTemp;
}

// Java: public static boolean fileExists( String name ) (:102-105)
bool FileUtils::fileExists(const spd::String& name) {
	const spd::String path = getFileHandle(name);
	return hal_files_exists(path.c_str()) > 0 && !isDirectory(path) &&
	       hal_files_size(path.c_str()) > 0;
}

// Java: public static long fileLength( String name ) (:108-115)
int64_t FileUtils::fileLength(const spd::String& name) {
	const spd::String path = getFileHandle(name);
	if (hal_files_exists(path.c_str()) <= 0 || isDirectory(path)) {
		return 0;
	}
	const int32_t size = hal_files_size(path.c_str());
	return size > 0 ? size : 0;
}

// Java: public static boolean deleteFile( String name ) (:117-119)
bool FileUtils::deleteFile(const spd::String& name) {
	return hal_files_remove(getFileHandle(name).c_str()) == HAL_OK;
}

// Java: public static void overwriteFile( String name, int bytes ) (:123-127)
void FileUtils::overwriteFile(const spd::String& name, int bytes) {
	std::vector<char> data(static_cast<std::size_t>(bytes < 0 ? 0 : bytes),
	                       static_cast<char>(1));
	const spd::String path = getFileHandle(name);
	hal_files_write(path.c_str(), data.data(), static_cast<int32_t>(data.size()));
}

// Java: public static boolean dirExists( String name ) (:133-136)
bool FileUtils::dirExists(const spd::String& name) {
	const spd::String path = getFileHandle(name);
	return hal_files_exists(path.c_str()) > 0 && isDirectory(path);
}

// Java: public static boolean deleteDir( String name ) (:138-147)
// Java's FileHandle.deleteDirectory() is recursive; the HAL rmdir needs an
// empty directory, so this walks the tree first.
bool FileUtils::deleteDir(const spd::String& name) {
	const spd::String path = getFileHandle(name);
	if (!dirExists(name)) {
		return false;
	}
	return removeDirRecursive(path);
}

// Java: public static ArrayList<String> filesInDir( String name ) (:149-158)
spd::ArrayList<spd::String> FileUtils::filesInDir(const spd::String& name) {
	spd::ArrayList<spd::String> result;
	const spd::String path = getFileHandle(name);
	std::vector<ListedEntry> entries;
	if (hal_files_exists(path.c_str()) > 0 && listDir(path, entries)) {
		for (const ListedEntry& e : entries) {
			result.add(e.name);
		}
	}
	return result;
}

// Java: public static Bundle bundleFromFile( String fileName ) throws IOException
// (:162-174)
bool FileUtils::bundleFromFile(const spd::String& fileName,
                               spd::Bundle& out) {
	if (!fileExists(fileName)) {
		return false;  // Java: throw new IOException("file does not exist!")
	}
	return readBundle(getFileHandle(fileName), out);
}

// Java: public static void bundleToFile( String fileName, Bundle bundle )
// throws IOException (:178-195)
bool FileUtils::bundleToFile(const spd::String& fileName,
                             const spd::Bundle& bundle) {
	std::string bytes;
	bundle.write(bytes, true);
	const spd::String path = getFileHandle(fileName);
	if (hal_files_exists(path.c_str()) > 0) {
		// Write to a temp file then swap, so an interrupted save never
		// corrupts the original.
		const spd::String tempPath = path + ".spdtmp";
		const int32_t wrote = hal_files_write(
		    tempPath.c_str(), bytes.data(), static_cast<int32_t>(bytes.size()));
		if (wrote != static_cast<int32_t>(bytes.size())) {
			return false;
		}
		hal_files_remove(path.c_str());
		return hal_files_rename(tempPath.c_str(), path.c_str()) == HAL_OK;
	}
	const int32_t wrote =
	    hal_files_write(path.c_str(), bytes.data(), static_cast<int32_t>(bytes.size()));
	return wrote == static_cast<int32_t>(bytes.size());
}

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
