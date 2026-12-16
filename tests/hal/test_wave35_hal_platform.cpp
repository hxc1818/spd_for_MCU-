// Tests for the SPD hal-platform wave 35 batch: FileUtils on the HAL file API.
//
// WHAT THIS PINS
//  1. Path resolution: default FileType/base path, Java's plain concatenation,
//     and getFileHandle(type, name) with an empty base.
//  2. Whole-file helpers: fileExists/fileLength (a missing file is 0), write,
//     overwriteFile's junk fill, deleteFile.
//  3. Directory helpers: dirExists, filesInDir order/content, deleteDir's
//     recursive removal.
//  4. Bundle round-trip: bundleToFile then bundleFromFile restores the values,
//     and bundleFromFile refuses a missing file.
//  5. cleanTempFiles: a zero-length file is deleted, an invalid .spdtmp is
//     deleted, a valid .spdtmp with no base file is promoted, and a valid temp
//     next to a valid base is discarded (no mtime in the HAL).

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/watabou/utils/FileUtils.h"
#include "hal/hal.h"
#include "hal_stub.h"

using spd::Bundle;
using spd::game::com::watabou::utils::FileUtils;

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

// FileUtils resolves names against its own base path and the HAL resolves
// relative paths against its writable root, so the two layers must not both
// include the sandbox directory. The sandbox lives under the system temp
// directory (never the repository), and FileUtils owns its subdirectory.
spd::String dir() {
	std::error_code ec;
	std::filesystem::path base = std::filesystem::temp_directory_path(ec);
	if (ec) {
		ec.clear();
		base = std::filesystem::current_path(ec);
	}
	base /= "spd_wave35_hal_platform";
	std::filesystem::remove_all(base, ec);
	std::filesystem::create_directories(base, ec);
	std::string path = base.generic_string();
	if (!path.empty() && path.back() != '/') path += '/';
	hal_stub_files_reset(path.c_str());
	hal_files_mkdirs(path.c_str());
	return spd::String(path);
}

bool hasFile(const spd::ArrayList<spd::String>& list, const char* name) {
	for (int i = 0; i < list.size(); ++i) {
		if (list.get(i).equals(name)) return true;
	}
	return false;
}

int writeRaw(const spd::String& path, const char* data, int len) {
	return hal_files_write(path.c_str(), data, len);
}

}  // namespace

int main() {
	hal_files_init();
	const spd::String root = dir();
	FileUtils::setDefaultFileProperties(FileUtils::FileType::Local, root);

	// ------------------------------------------- 1: path resolution
	check(FileUtils::getFileHandle(spd::String("save.dat")).equals(
	          root + "save.dat"),
	      "getFileHandle concatenates basePath + name");
	check(FileUtils::getFileHandle(FileUtils::FileType::Absolute,
	                               spd::String("/tmp/x")).equals("/tmp/x"),
	      "getFileHandle(type, name) uses an empty base");
	check(FileUtils::getFileHandle(FileUtils::FileType::Internal,
	                               spd::String("assets/"),
	                               spd::String("a.png"))
	          .equals("assets/a.png"),
	      "getFileHandle(type, basePath, name)");

	// ------------------------------------------- 2: whole-file helpers
	check(!FileUtils::fileExists(spd::String("missing.dat")),
	      "a missing file does not exist");
	check(FileUtils::fileLength(spd::String("missing.dat")) == 0,
	      "a missing file has length 0");

	FileUtils::overwriteFile(spd::String("junk.bin"), 16);
	check(FileUtils::fileExists(spd::String("junk.bin")),
	      "overwriteFile creates the file");
	check(FileUtils::fileLength(spd::String("junk.bin")) == 16,
	      "overwriteFile writes the requested byte count");

	check(FileUtils::deleteFile(spd::String("junk.bin")),
	      "deleteFile removes the file");
	check(!FileUtils::fileExists(spd::String("junk.bin")),
	      "the deleted file is gone");
	check(!FileUtils::deleteFile(spd::String("junk.bin")),
	      "deleting a missing file reports failure");

	// ------------------------------------------- 3: directories
	check(FileUtils::dirExists(spd::String("")),
	      "the writable root is a directory");
	check(!FileUtils::dirExists(spd::String("nope")),
	      "a missing directory is not a directory");
	hal_files_mkdirs((root + "sub/deep").c_str());
	check(FileUtils::dirExists(spd::String("sub/deep")),
	      "dirExists sees a nested directory");
	writeRaw(root + "sub/deep/x.bin", "abcd", 4);
	{
		const spd::ArrayList<spd::String> names =
		    FileUtils::filesInDir(spd::String("sub/deep"));
		check(names.size() == 1 && hasFile(names, "x.bin"),
		      "filesInDir lists the entry");
	}
	check(FileUtils::deleteDir(spd::String("sub")),
	      "deleteDir removes a non-empty tree");
	check(!FileUtils::dirExists(spd::String("sub")),
	      "the tree is gone");

	// ------------------------------------------- 4: Bundle round-trip
	{
		Bundle save;
		save.putInt("depth", 7);
		save.putString("name", "hero");
		save.putBool("alive", true);
		check(FileUtils::bundleToFile(spd::String("run.sav"), save),
		      "bundleToFile writes a bundle");

		Bundle back;
		check(FileUtils::bundleFromFile(spd::String("run.sav"), back),
		      "bundleFromFile reads it back");
		check(back.getInt("depth") == 7, "int survives the round-trip");
		check(back.getString("name") == "hero", "string survives");
		check(back.getBoolean("alive"), "boolean survives");

		// A second write goes through the temp-file swap.
		save.putInt("depth", 8);
		check(FileUtils::bundleToFile(spd::String("run.sav"), save),
		      "bundleToFile overwrites through the temp swap");
		Bundle again;
		check(FileUtils::bundleFromFile(spd::String("run.sav"), again) &&
		          again.getInt("depth") == 8,
		      "the overwritten bundle is the new one");

		Bundle missing;
		check(!FileUtils::bundleFromFile(spd::String("nope.sav"), missing),
		      "bundleFromFile refuses a missing file");
	}

	// ------------------------------------------- 5: cleanTempFiles
	{
		// zero-length file -> deleted
		writeRaw(root + "empty.dat", "", 0);
		// invalid temp -> deleted
		writeRaw(root + "bad.sav.spdtmp", "not a bundle", 12);
		// valid temp, no base file -> promoted
		{
			Bundle b;
			b.putInt("v", 42);
			std::string bytes;
			b.write(bytes, true);
			writeRaw(root + "orphan.sav.spdtmp", bytes.data(),
			         static_cast<int>(bytes.size()));
		}
		// valid temp next to a valid base -> temp discarded
		{
			Bundle b;
			b.putInt("v", 1);
			check(FileUtils::bundleToFile(spd::String("kept.sav"), b),
			      "base bundle written");
			b.putInt("v", 2);
			std::string bytes;
			b.write(bytes, true);
			writeRaw(root + "kept.sav.spdtmp", bytes.data(),
			         static_cast<int>(bytes.size()));
		}

		check(FileUtils::cleanTempFiles(root),
		      "cleanTempFiles reports temp files");
		check(!FileUtils::fileExists(spd::String("empty.dat")),
		      "the zero-length file is removed");
		check(!FileUtils::fileExists(spd::String("bad.sav.spdtmp")),
		      "the invalid temp is removed");
		check(FileUtils::fileExists(spd::String("orphan.sav")),
		      "the orphan temp is promoted");
		check(!FileUtils::fileExists(spd::String("orphan.sav.spdtmp")),
		      "the promoted temp is gone");
		check(FileUtils::fileExists(spd::String("kept.sav")) &&
		          !FileUtils::fileExists(spd::String("kept.sav.spdtmp")),
		      "a valid temp next to a valid base is discarded");
		{
			Bundle kept;
			check(FileUtils::bundleFromFile(spd::String("kept.sav"), kept) &&
			          kept.getInt("v") == 1,
			      "the base file wins when both are valid");
		}
	}

	hal_files_shutdown();
	{
		std::error_code ec;
		std::filesystem::remove_all(std::filesystem::path(root.c_str()), ec);
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave35_hal_platform: all %d checks passed\n", g_checks);
	return 0;
}
