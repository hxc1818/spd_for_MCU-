// Assets pipeline tests: manifest invariants plus the HAL file contract.
//
// WHAT THIS PINS
//  1. src/compat/asset_manifest.h is non-empty, strictly sorted by unique
//     forward-slash paths, every size is positive, no path is absolute or
//     contains a ".." component, every extension is known and every path sits
//     under a known top-level asset directory.
//  2. ASSET_MANIFEST_COUNT matches the table length, and findAsset() resolves
//     every entry and returns nullptr for unknown / empty / null paths.
//  3. Through hal.h: hal_files_init(), then for staged files that exist,
//     hal_files_exists() / hal_files_size() agree with the manifest and the
//     first bytes carry the right magic (PNG, OGG, WAV). Every staged .ogg and
//     .wav header is checked; no audio or GL device is ever opened.
//
// STAGING DIRECTORY
//   Resolved at runtime as:
//     - $SPD_ASSET_STAGE_DIR, when set and non-empty (optional override), else
//     - SPD_SOURCE_DIR "/assets/generated".
//   SPD_SOURCE_DIR is supplied by the build (-DSPD_SOURCE_DIR="..."); the
//   fallback below keeps the file self-contained when compiled by hand. When
//   the staging directory is absent the file-based checks are SKIPPED with a
//   printed note, so the manifest checks still run without staged binaries.

#include "compat/asset_manifest.h"
#include "hal/hal.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#ifndef SPD_SOURCE_DIR
#define SPD_SOURCE_DIR "."
#endif

using spd::compat::ASSET_MANIFEST;
using spd::compat::ASSET_MANIFEST_COUNT;
using spd::compat::AssetEntry;
using spd::compat::findAsset;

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

// Kept in the same shape as tests/hal/test_pc_audio_mix.cpp. The asset checks
// are integer/byte based today, so this is unused until a numeric tolerance is
// needed; [[maybe_unused]] keeps -Wall -Wextra quiet.
[[maybe_unused]] void checkNear(float got, float want, float tol,
                                const char* what) {
	++g_checks;
	float diff = got - want;
	if (diff < 0.0f) diff = -diff;
	if (diff > tol) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

const char* const kKnownExtensions[] = {
	"atlas", "fnt", "gif", "jpeg", "jpg", "json", "mp3", "ogg",
	"png", "properties", "txt", "ttf", "wav", "xml",
};
const int kKnownExtensionCount =
	(int)(sizeof(kKnownExtensions) / sizeof(kKnownExtensions[0]));

const char* const kTopLevelDirs[] = {
	"effects", "environment", "fonts", "gdx", "interfaces",
	"messages", "music", "sounds", "splashes", "sprites",
};
const int kTopLevelDirCount =
	(int)(sizeof(kTopLevelDirs) / sizeof(kTopLevelDirs[0]));

bool in_list(const char* const* list, int count, const std::string& value) {
	for (int i = 0; i < count; ++i) {
		if (value == list[i]) return true;
	}
	return false;
}

std::string lower_extension(const char* path) {
	const char* dot = std::strrchr(path, '.');
	if (dot == nullptr || dot[1] == '\0') return std::string();
	std::string ext(dot + 1);
	for (std::size_t i = 0; i < ext.size(); ++i) {
		if (ext[i] >= 'A' && ext[i] <= 'Z') {
			ext[i] = (char)(ext[i] - 'A' + 'a');
		}
	}
	return ext;
}

bool has_parent_component(const char* path) {
	const std::string text(path);
	std::string::size_type start = 0;
	while (start <= text.size()) {
		const std::string::size_type slash = text.find('/', start);
		const std::string part = text.substr(
			start, slash == std::string::npos ? std::string::npos : slash - start);
		if (part == "..") return true;
		if (slash == std::string::npos) break;
		start = slash + 1;
	}
	return false;
}

// ---- 1 + 2: pure manifest invariants (always run) -------------------------

void test_manifest() {
	check(ASSET_MANIFEST_COUNT > 0, "manifest is non-empty");

	const int count = (int)(sizeof(ASSET_MANIFEST) / sizeof(ASSET_MANIFEST[0]));
	check(ASSET_MANIFEST_COUNT == count, "COUNT matches the table length");

	bool sorted_unique = true;
	bool forward_slashes = true;
	bool relative = true;
	bool no_parent = true;
	bool positive_sizes = true;
	bool known_extensions = true;
	bool known_top_dirs = true;

	for (int i = 0; i < count; ++i) {
		const AssetEntry& entry = ASSET_MANIFEST[i];
		const char* path = entry.path;

		if (path == nullptr || path[0] == '\0') {
			relative = false;
			continue;
		}
		if (entry.size <= 0) positive_sizes = false;
		if (std::strchr(path, '\\') != nullptr) forward_slashes = false;
		if (path[0] == '/' || std::strstr(path, "//") != nullptr) {
			relative = false;
		}
		if (has_parent_component(path)) no_parent = false;

		if (i > 0) {
			const int cmp = std::strcmp(ASSET_MANIFEST[i - 1].path, path);
			if (cmp >= 0) sorted_unique = false;
		}

		if (!in_list(kKnownExtensions, kKnownExtensionCount,
		             lower_extension(path))) {
			known_extensions = false;
		}

		const std::string text(path);
		const std::string::size_type slash = text.find('/');
		if (slash == std::string::npos ||
		    !in_list(kTopLevelDirs, kTopLevelDirCount, text.substr(0, slash))) {
			known_top_dirs = false;
		}
	}

	check(sorted_unique, "paths are strictly sorted and unique");
	check(forward_slashes, "paths use forward slashes only");
	check(relative, "paths are relative and have no empty component");
	check(no_parent, "paths contain no parent traversal");
	check(positive_sizes, "every size is positive");
	check(known_extensions, "every extension is known");
	check(known_top_dirs, "every path is under a known top-level asset dir");

	bool every_entry_found = true;
	for (int i = 0; i < count; ++i) {
		if (findAsset(ASSET_MANIFEST[i].path) != &ASSET_MANIFEST[i]) {
			every_entry_found = false;
		}
	}
	check(every_entry_found, "findAsset() resolves every entry");
	check(findAsset("no/such/asset.png") == nullptr,
	      "findAsset() misses an unknown path");
	check(findAsset("") == nullptr, "findAsset() misses an empty path");
	check(findAsset(nullptr) == nullptr, "findAsset() misses a null path");
}

// ---- 3: HAL file contract over the staged tree ---------------------------

std::string staging_dir() {
	const char* env = std::getenv("SPD_ASSET_STAGE_DIR");
	if (env != nullptr && env[0] != '\0') return std::string(env);
	return std::string(SPD_SOURCE_DIR) + "/assets/generated";
}

bool magic_ok(const std::string& ext, const std::uint8_t* bytes, int count) {
	if (ext == "png") {
		static const std::uint8_t kPng[8] = {
			0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A,
		};
		return count >= 8 && std::memcmp(bytes, kPng, 8) == 0;
	}
	if (ext == "ogg") {
		return count >= 4 && std::memcmp(bytes, "OggS", 4) == 0;
	}
	if (ext == "wav") {
		return count >= 12 && std::memcmp(bytes, "RIFF", 4) == 0 &&
		       std::memcmp(bytes + 8, "WAVE", 4) == 0;
	}
	return true;  // no magic contract for the other asset kinds
}

void test_staged_files() {
	if (hal_files_init() != HAL_OK) {
		check(false, "hal_files_init() succeeds");
		return;
	}

	const std::string dir = staging_dir();
	// Some backends cannot stat a directory through hal_files_exists() (the
	// headless stub opens paths with fopen, which fails on a directory on
	// Windows), so a visible staged file counts as "the tree is there" too.
	bool visible = hal_files_exists(dir.c_str()) == 1;
	if (!visible && ASSET_MANIFEST_COUNT > 0) {
		const std::string probe = dir + "/" + ASSET_MANIFEST[0].path;
		visible = hal_files_exists(probe.c_str()) == 1;
	}
	if (!visible) {
		std::printf("note: staging dir \"%s\" is absent; "
		            "file-based checks SKIPPED\n", dir.c_str());
		hal_files_shutdown();
		return;
	}

	int present = 0;
	int missing = 0;
	int audio_headers = 0;

	for (int i = 0; i < ASSET_MANIFEST_COUNT; ++i) {
		const AssetEntry& entry = ASSET_MANIFEST[i];
		const std::string path = dir + "/" + entry.path;

		if (hal_files_exists(path.c_str()) != 1) {
			++missing;
			continue;
		}
		++present;

		const std::string size_what =
			std::string("staged size matches manifest for ") + entry.path;
		check(hal_files_size(path.c_str()) == entry.size, size_what.c_str());

		std::uint8_t head[16];
		std::memset(head, 0, sizeof(head));
		const std::int32_t got = hal_files_read(
			path.c_str(), head, (std::int32_t)sizeof(head));
		const std::string read_what =
			std::string("staged file is readable: ") + entry.path;
		check(got > 0, read_what.c_str());

		const std::string ext = lower_extension(entry.path);
		if (got > 0 && (ext == "png" || ext == "ogg" || ext == "wav")) {
			if (ext == "ogg" || ext == "wav") ++audio_headers;
			const std::string magic_what =
				std::string("magic matches ") + ext + " for " + entry.path;
			check(magic_ok(ext, head, (int)got), magic_what.c_str());
		}
	}

	if (missing > 0) {
		std::printf("note: %d manifest file(s) not staged; skipped\n", missing);
	}
	std::printf("note: checked %d staged file(s), %d audio header(s)\n",
	            present, audio_headers);
	check(present > 0, "staging dir holds at least one manifest file");

	hal_files_shutdown();
}

}  // namespace

int main() {
	test_manifest();
	test_staged_files();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("assets pipeline: all %d checks passed\n", g_checks);
	return 0;
}
