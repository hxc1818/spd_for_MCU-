// Host test for the real RP2350 Files backend (src/hal/rp2350/pico_storage.cpp).
//
// WHAT THIS PINS
//  1. Canonicalisation: "" and null are HAL_ERR_INVAL (and never read past the
//     NUL); both slashes, repeated separators, "." and "..", trailing slashes,
//     absolute "/x" and drive-style "X:" are all resolved lexically.
//  2. Error codes for the whole hal.h Files group: read missing => NOENT,
//     mkdir existing => EXISTS, rmdir non-empty => IO, rename onto existing =>
//     EXISTS, open "rb" missing => null, null write buffer with len > 0 =>
//     INVAL, negative seek => INVAL.
//  3. Bounded tables: the 33rd file and the 25th directory report NOSPACE
//     instead of overwriting or crashing.
//  4. Chunked handles: append starts at EOF, SET/CUR/END seek, tell,
//     write_at extends the size, read_at shorts at EOF, close(null) => OK.
//  5. list(): immediate children only, file and directory entries, visitor
//     early stop is HAL_OK, null visitor => INVAL, missing dir => NOENT.
//  6. shutdown then init resets the filesystem state deterministically.
//
// This test links the REAL backend, not the headless stub: spd_tests.cmake
// routes test_pico_host_* executables to spd_hal_pico_host. On the host the
// backend runs its documented no-SDK fallbacks (ram-backed storage, no panel),
// so this is exactly the PC-safe path pico_hal.h promises - it is not a
// substitute for hardware or for the pico CI build.

#include "hal/hal.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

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

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

// ---- list() visitors ------------------------------------------------------

struct Listing {
	int files = 0;
	int dirs = 0;
	int dataFiles = 0;
};

int count_all(void* user, const HalDirEntry* entry) {
	Listing* listing = (Listing*)user;
	if (entry->is_dir) {
		++listing->dirs;
	} else {
		++listing->files;
		if (std::strcmp(entry->name, "data.bin") == 0) ++listing->dataFiles;
	}
	return 0;
}

int stop_after_first(void* user, const HalDirEntry*) {
	int* seen = (int*)user;
	++*seen;
	return 1;  // early stop: list() must still return HAL_OK
}

// ---------------------------------------------------------------------------

void test_empty_and_null_paths() {
	checkEq(hal_files_exists(""), 0, "exists(\"\") is false");
	checkEq(hal_files_exists(nullptr), 0, "exists(null) is false");
	checkEq(hal_files_size(""), HAL_ERR_INVAL, "size(\"\") is INVAL");
	checkEq(hal_files_size(nullptr), HAL_ERR_INVAL, "size(null) is INVAL");

	char buffer[8];
	checkEq(hal_files_read("", buffer, sizeof(buffer)), HAL_ERR_INVAL,
	        "read(\"\") is INVAL");
	checkEq(hal_files_write("", "x", 1), HAL_ERR_INVAL,
	        "write(\"\") is INVAL");
	checkEq(hal_files_mkdir(""), HAL_ERR_INVAL, "mkdir(\"\") is INVAL");
	checkEq(hal_files_remove(""), HAL_ERR_INVAL, "remove(\"\") is INVAL");
	checkEq(hal_files_rmdir(""), HAL_ERR_INVAL, "rmdir(\"\") is INVAL");
	checkEq(hal_files_rename("", "x"), HAL_ERR_INVAL,
	        "rename(\"\") is INVAL");
	check(hal_files_open("", "rb") == nullptr, "open(\"\") is null");
	check(hal_files_open(nullptr, "rb") == nullptr, "open(null) is null");
	checkEq(hal_files_list("", count_all, nullptr), HAL_ERR_INVAL,
	        "list(\"\") is INVAL");
}

void test_canonicalisation() {
	// Both separators, repeated separators, "." and ".." are lexical.
	checkEq(hal_files_write("a//dir\\sub/./file.bin", "hello", 5), 5,
	        "write through a messy path");
	checkEq(hal_files_exists("a/dir/sub/file.bin"), 1,
	        "the canonical path exists");
	checkEq(hal_files_exists("a\\dir\\sub\\file.bin"), 1,
	        "backslashes address the same file");
	checkEq(hal_files_exists("a//dir//sub//file.bin"), 1,
	        "repeated slashes address the same file");
	checkEq(hal_files_exists("a/dir/sub/../sub/file.bin"), 1,
	        ".. pops one component");
	checkEq(hal_files_size("a/dir/sub/file.bin"), 5, "the content is 5 bytes");

	// A trailing slash is dropped for a file path too.
	checkEq(hal_files_size("a/dir/sub/file.bin/"), 5,
	        "a trailing slash is dropped");

	// Absolute "/x" and drive-style "X:" stay verbatim, not under the root.
	checkEq(hal_files_write("/absolute.bin", "A", 1), 1, "write /absolute.bin");
	checkEq(hal_files_exists("/absolute.bin"), 1, "absolute path exists");
	checkEq(hal_files_exists("absolute.bin"), 0,
	        "the absolute path is not also relative");
	checkEq(hal_files_write("X:drive.bin", "B", 1), 1, "write X:drive.bin");
	checkEq(hal_files_exists("X:drive.bin"), 1, "drive path exists");

	// ".." at the root cannot escape it.
	checkEq(hal_files_exists("../../../../etc/passwd"), 0,
	        ".. never escapes the root");
}

void test_error_codes() {
	char buffer[8];
	checkEq(hal_files_read("missing.bin", buffer, sizeof(buffer)),
	        HAL_ERR_NOENT, "read missing => NOENT");
	checkEq(hal_files_size("missing.bin"), HAL_ERR_NOENT,
	        "size missing => NOENT");
	checkEq(hal_files_mkdir("existingdir"), HAL_OK, "mkdir fresh dir");
	checkEq(hal_files_mkdir("existingdir"), HAL_ERR_EXISTS,
	        "mkdir existing => EXISTS");

	checkEq(hal_files_write("existingdir/child.bin", "x", 1), 1,
	        "write a child");
	checkEq(hal_files_rmdir("existingdir"), HAL_ERR_IO,
	        "rmdir non-empty => IO");
	checkEq(hal_files_remove("existingdir/child.bin"), HAL_OK,
	        "remove the child");
	checkEq(hal_files_rmdir("existingdir"), HAL_OK, "rmdir now empty");

	checkEq(hal_files_write("from.bin", "y", 1), 1, "write from.bin");
	checkEq(hal_files_write("to.bin", "z", 1), 1, "write to.bin");
	checkEq(hal_files_rename("from.bin", "to.bin"), HAL_ERR_EXISTS,
	        "rename onto existing => EXISTS");
	checkEq(hal_files_rename("missing.bin", "x.bin"), HAL_ERR_NOENT,
	        "rename missing => NOENT");
	checkEq(hal_files_rename("from.bin", "moved.bin"), HAL_OK, "rename ok");
	checkEq(hal_files_exists("from.bin"), 0, "the old name is gone");
	checkEq(hal_files_exists("moved.bin"), 1, "the new name exists");

	check(hal_files_open("missing.bin", "rb") == nullptr,
	      "open rb missing => null");
	HalFile* file = hal_files_open("to.bin", "r+b");
	check(file != nullptr, "open r+b");
	checkEq(hal_files_write_at(file, nullptr, 1), HAL_ERR_INVAL,
	        "null write buffer with len > 0 => INVAL");
	checkEq(hal_files_read_at(file, buffer, -1), HAL_ERR_INVAL,
	        "negative read length => INVAL");
	checkEq(hal_files_seek(file, -1, 0), HAL_ERR_INVAL,
	        "negative absolute seek => INVAL");
	checkEq(hal_files_close(file), HAL_OK, "close");
	checkEq(hal_files_close(nullptr), HAL_OK, "close(null) => OK");
}

void test_bounded_tables() {
	char name[32];
	for (int i = 0; i < 32; ++i) {
		std::snprintf(name, sizeof(name), "bound_%02d.bin", i);
		checkEq(hal_files_write(name, "x", 1), 1, "fills a file slot");
	}
	checkEq(hal_files_write("bound_32.bin", "x", 1), HAL_ERR_NOSPACE,
	        "the 33rd file => NOSPACE");
	checkEq(hal_files_exists("bound_32.bin"), 0,
	        "the refused file was not created");
	for (int i = 0; i < 32; ++i) {
		std::snprintf(name, sizeof(name), "bound_%02d.bin", i);
		checkEq(hal_files_remove(name), HAL_OK, "frees a file slot");
	}

	// The root directory already occupies one of the 24 dir slots.
	for (int i = 0; i < 23; ++i) {
		std::snprintf(name, sizeof(name), "d%02d", i);
		checkEq(hal_files_mkdir(name), HAL_OK, "fills a dir slot");
	}
	checkEq(hal_files_mkdir("d23"), HAL_ERR_NOSPACE,
	        "the 25th directory => NOSPACE");
	for (int i = 0; i < 23; ++i) {
		std::snprintf(name, sizeof(name), "d%02d", i);
		checkEq(hal_files_rmdir(name), HAL_OK, "frees a dir slot");
	}
}

void test_chunked_handles() {
	checkEq(hal_files_write("chunk.bin", "abcdef", 6), 6, "seed chunk.bin");

	HalFile* file = hal_files_open("chunk.bin", "ab");
	check(file != nullptr, "open append");
	checkEq(hal_files_tell(file), 6, "append starts at EOF");
	checkEq(hal_files_write_at(file, "GH", 2), 2, "append two bytes");
	checkEq(hal_files_close(file), HAL_OK, "close append");
	checkEq(hal_files_size("chunk.bin"), 8, "append extended the file");

	file = hal_files_open("chunk.bin", "r+b");
	check(file != nullptr, "open read/write");
	char buffer[16];
	checkEq(hal_files_read_at(file, buffer, 3), 3, "read three bytes");
	checkEq(hal_files_tell(file), 3, "tell after read");
	checkEq(hal_files_seek(file, 2, 1), 5, "relative seek");
	checkEq(hal_files_seek(file, -2, 2), 6, "seek from end");
	checkEq(hal_files_tell(file), 6, "tell after seek");
	checkEq(hal_files_write_at(file, "XY", 2), 2, "overwrite at 6");
	checkEq(hal_files_read_at(file, buffer, sizeof(buffer)), 0,
	        "read at EOF => 0");
	checkEq(hal_files_seek(file, 2, 0), 2, "back to 2");
	checkEq(hal_files_read_at(file, buffer, 4), 4, "read to EOF");
	checkEq(buffer[0], 'c', "the read starts at 2");
	checkEq(buffer[3], 'f', "the read stops at EOF");
	checkEq(hal_files_close(file), HAL_OK, "close read/write");

	checkEq(hal_files_read("chunk.bin", buffer, 2), 2,
	        "whole-file read takes only cap bytes");
	checkEq(buffer[0], 'a', "whole-file read starts at 0");

	// write_at past EOF extends the file with a gap.
	file = hal_files_open("chunk.bin", "r+b");
	checkEq(hal_files_seek(file, 10, 0), 10, "seek past EOF");
	checkEq(hal_files_write_at(file, "Z", 1), 1, "write past EOF");
	checkEq(hal_files_close(file), HAL_OK, "close");
	checkEq(hal_files_size("chunk.bin"), 11, "the gap extended the file");
}

void test_listing() {
	checkEq(hal_files_mkdir("listdir"), HAL_OK, "mkdir listdir");
	checkEq(hal_files_mkdir("listdir/nested"), HAL_OK, "mkdir nested");
	checkEq(hal_files_write("listdir/data.bin", "123", 3), 3, "write child");
	checkEq(hal_files_write("listdir/nested/deep.bin", "4", 1), 1,
	        "write nested child");

	Listing listing;
	checkEq(hal_files_list("listdir", count_all, &listing), HAL_OK,
	        "list returns OK");
	checkEq(listing.files, 1, "one immediate file");
	checkEq(listing.dirs, 1, "one immediate dir");
	checkEq(listing.dataFiles, 1, "the file is data.bin");
	// deep.bin is not an immediate child of listdir.
	checkEq(listing.files + listing.dirs, 2, "no recursion");

	int seen = 0;
	checkEq(hal_files_list("listdir", stop_after_first, &seen), HAL_OK,
	        "early stop still returns OK");
	checkEq(seen, 1, "the visitor stopped after one entry");

	checkEq(hal_files_list("listdir", nullptr, nullptr), HAL_ERR_INVAL,
	        "null visitor => INVAL");
	checkEq(hal_files_list("no_such_dir", count_all, &listing), HAL_ERR_NOENT,
	        "missing dir => NOENT");
}

void test_reinit() {
	std::uint8_t payload[16];
	std::memset(payload, 0x5A, sizeof(payload));
	checkEq(hal_files_write("persist.bin", payload, (int32_t)sizeof(payload)),
	        (long long)sizeof(payload), "write before shutdown");

	hal_files_shutdown();
	checkEq(hal_files_exists("persist.bin"), 0,
	        "shutdown drops the RAM filesystem");
	checkEq(hal_files_init(), HAL_OK, "re-init");
	checkEq(hal_files_exists("persist.bin"), 0,
	        "the file is gone after re-init (documented non-persistence)");
}

}  // namespace

int main() {
	hal_files_init();

	test_empty_and_null_paths();
	// First: the bounded-table test needs an empty file/dir table.
	test_bounded_tables();
	test_canonicalisation();
	test_error_codes();
	test_chunked_handles();
	test_listing();
	test_reinit();

	hal_files_shutdown();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("pico host storage: all %d checks passed\n", g_checks);
	return 0;
}
