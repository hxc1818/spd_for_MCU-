// Assets pipeline tests: manifest invariants, the PNG decoder and the HAL file
// contract.
//
// WHAT THIS PINS
//  1. src/compat/asset_manifest.h is non-empty, strictly sorted by unique
//     forward-slash paths, every size is positive, no path is absolute or
//     contains a ".." component, every extension is known and every path sits
//     under a known top-level asset directory.
//  2. ASSET_MANIFEST_COUNT matches the table length, and findAsset() resolves
//     every entry and returns nullptr for unknown / empty / null paths.
//  3. pngDecode() (hal/asset_io.h) decodes 1/2/4-bit grey and palette fixtures
//     with exact ARGB values (packed samples, sample-depth expansion, palette
//     tRNS), handles sub-byte scanline filters and refuses unsupported
//     combinations (16-bit, interlaced, packed RGB).
//  4. BitmapText's font metrics: the built-in 5x7 fallback when no asset loader
//     is installed, the Java Font.splitBy() glyph-run split on a synthetic
//     sheet, and (when the staging tree is present) the real 8 px pixel font
//     from fonts/pixel_font.png.
//  5. Through hal.h: hal_files_init(), then for staged files that exist,
//     hal_files_exists() / hal_files_size() agree with the manifest and the
//     first bytes carry the right magic (PNG, OGG, WAV; staged .jpg splashes
//     are PNG payloads because tools/stage_assets.py converts them). Every
//     staged .ogg and .wav header is checked; no audio or GL device is ever
//     opened.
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
#include "hal/asset_io.h"
#include "hal/hal.h"

#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/utils/BitmapCache.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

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

// ---- PNG fixture builder -------------------------------------------------
// Hand-built PNGs with stored (uncompressed) deflate blocks: valid input for
// any inflate implementation, so the decoder tests need no compressor and no
// image library. Only compiled when a deflate implementation is linked.

#if defined(SPD_HAVE_MINIZ)

void append_be32(std::vector<std::uint8_t>& out, std::uint32_t value) {
	out.push_back((std::uint8_t)(value >> 24));
	out.push_back((std::uint8_t)(value >> 16));
	out.push_back((std::uint8_t)(value >> 8));
	out.push_back((std::uint8_t)value);
}

std::uint32_t crc32(const std::uint8_t* data, std::size_t len) {
	std::uint32_t crc = 0xFFFFFFFFu;
	for (std::size_t i = 0; i < len; ++i) {
		crc ^= data[i];
		for (int k = 0; k < 8; ++k) {
			crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
		}
	}
	return ~crc;
}

void append_chunk(std::vector<std::uint8_t>& png, const char* type,
                  const std::vector<std::uint8_t>& body) {
	append_be32(png, (std::uint32_t)body.size());
	const std::size_t crc_start = png.size();
	png.insert(png.end(), type, type + 4);
	png.insert(png.end(), body.begin(), body.end());
	append_be32(png, crc32(png.data() + crc_start, 4 + body.size()));
}

void append_zlib_stored(std::vector<std::uint8_t>& out,
                        const std::vector<std::uint8_t>& raw) {
	out.push_back(0x78);  // CMF: deflate, 32K window
	out.push_back(0x01);  // FLG: no dict, fastest; (0x7801 % 31) == 0
	std::size_t pos = 0;
	do {
		const std::size_t chunk =
			std::min<std::size_t>(raw.size() - pos, 65535);
		const bool final = pos + chunk == raw.size();
		out.push_back(final ? 1 : 0);  // BFINAL, BTYPE 00 (stored)
		out.push_back((std::uint8_t)(chunk & 0xFF));
		out.push_back((std::uint8_t)(chunk >> 8));
		out.push_back((std::uint8_t)(~chunk & 0xFF));
		out.push_back((std::uint8_t)((~chunk >> 8) & 0xFF));
		out.insert(out.end(), raw.begin() + pos, raw.begin() + pos + chunk);
		pos += chunk;
	} while (pos < raw.size());
	std::uint32_t a = 1;
	std::uint32_t b = 0;
	for (std::size_t i = 0; i < raw.size(); ++i) {
		a = (a + raw[i]) % 65521u;
		b = (b + a) % 65521u;
	}
	out.push_back((std::uint8_t)(b >> 8));
	out.push_back((std::uint8_t)b);
	out.push_back((std::uint8_t)(a >> 8));
	out.push_back((std::uint8_t)a);
}

struct PngSpec {
	int width = 1;
	int height = 1;
	int bitDepth = 8;
	int colorType = 0;
	int interlace = 0;
	std::vector<std::uint8_t> palette;  // PLTE: RGB triples
	std::vector<std::uint8_t> trns;     // tRNS
	std::vector<std::uint8_t> rows;     // filter byte + packed row, per line
};

std::vector<std::uint8_t> make_png(const PngSpec& spec) {
	std::vector<std::uint8_t> png = {
		0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A};
	std::vector<std::uint8_t> ihdr;
	append_be32(ihdr, (std::uint32_t)spec.width);
	append_be32(ihdr, (std::uint32_t)spec.height);
	ihdr.push_back((std::uint8_t)spec.bitDepth);
	ihdr.push_back((std::uint8_t)spec.colorType);
	ihdr.push_back(0);  // deflate
	ihdr.push_back(0);  // adaptive filtering
	ihdr.push_back((std::uint8_t)spec.interlace);
	append_chunk(png, "IHDR", ihdr);
	if (!spec.palette.empty()) append_chunk(png, "PLTE", spec.palette);
	if (!spec.trns.empty()) append_chunk(png, "tRNS", spec.trns);
	std::vector<std::uint8_t> idat;
	append_zlib_stored(idat, spec.rows);
	append_chunk(png, "IDAT", idat);
	append_chunk(png, "IEND", std::vector<std::uint8_t>());
	return png;
}

std::uint32_t pixel_at(const spd::hal::asset::Image& image, int x, int y) {
	return image.pixels[static_cast<std::size_t>(y) *
	                        static_cast<std::size_t>(image.width) +
	                    static_cast<std::size_t>(x)];
}

#endif  // SPD_HAVE_MINIZ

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

// ---- PNG decoder at bit depths 1/2/4 --------------------------------------

void test_png_decode() {
#if !defined(SPD_HAVE_MINIZ)
	// Without a deflate implementation pngDecode() reports NoDecoder by
	// design; there is nothing to pin here.
	std::printf("note: SPD_HAVE_MINIZ is off; PNG decode checks SKIPPED\n");
#else
	using spd::hal::asset::Image;
	using spd::hal::asset::pngDecode;

	auto decode = [](const std::vector<std::uint8_t>& bytes, Image& image) {
		return pngDecode(bytes.data(), bytes.size(), image);
	};

	// 1-bit grey, 8 px wide: bits 10110001 -> white black white white black
	// black black white. 1-bit samples expand to 0 or 255.
	{
		PngSpec spec;
		spec.width = 8;
		spec.height = 1;
		spec.bitDepth = 1;
		spec.colorType = 0;
		spec.rows = {0, 0xB1};
		Image image;
		check(decode(make_png(spec), image), "1-bit grey decodes");
		check(image.width == 8 && image.height == 1,
		      "1-bit grey dimensions");
		check(pixel_at(image, 0, 0) == 0xFFFFFFFFu,
		      "1-bit grey sample 1 -> white");
		check(pixel_at(image, 1, 0) == 0xFF000000u,
		      "1-bit grey sample 0 -> black");
		check(pixel_at(image, 2, 0) == 0xFFFFFFFFu,
		      "1-bit grey packs MSB first");
		check(pixel_at(image, 7, 0) == 0xFFFFFFFFu,
		      "1-bit grey last sample");
	}

	// 2-bit grey, 4 px wide: samples 0,1,2,3 -> 0x00, 0x55, 0xAA, 0xFF.
	{
		PngSpec spec;
		spec.width = 4;
		spec.height = 1;
		spec.bitDepth = 2;
		spec.colorType = 0;
		spec.rows = {0, 0x1B};
		Image image;
		check(decode(make_png(spec), image), "2-bit grey decodes");
		check(pixel_at(image, 0, 0) == 0xFF000000u, "2-bit grey 0 -> 0x00");
		check(pixel_at(image, 1, 0) == 0xFF555555u, "2-bit grey 1 -> 0x55");
		check(pixel_at(image, 2, 0) == 0xFFAAAAAAu, "2-bit grey 2 -> 0xAA");
		check(pixel_at(image, 3, 0) == 0xFFFFFFFFu, "2-bit grey 3 -> 0xFF");
	}

	// 4-bit grey with a Sub-filtered row: the filter runs on packed bytes with
	// bpp 1, then the samples expand by 17. Unfiltered bytes are
	// 0x01 0x23 0x45 0x67 -> samples 0..7 -> 0x00, 0x11, ... 0x77.
	{
		PngSpec spec;
		spec.width = 8;
		spec.height = 1;
		spec.bitDepth = 4;
		spec.colorType = 0;
		spec.rows = {1, 0x01, 0x22, 0x22, 0x22};
		Image image;
		check(decode(make_png(spec), image), "4-bit grey Sub filter decodes");
		check(pixel_at(image, 0, 0) == 0xFF000000u, "4-bit grey first sample");
		check(pixel_at(image, 1, 0) == 0xFF111111u, "4-bit grey expands by 17");
		check(pixel_at(image, 7, 0) == 0xFF777777u, "4-bit grey last sample");
	}

	// 4-bit palette with tRNS: raw indices 3,2,1,0 and one alpha per entry.
	{
		PngSpec spec;
		spec.width = 4;
		spec.height = 1;
		spec.bitDepth = 4;
		spec.colorType = 3;
		spec.palette = {10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120};
		spec.trns = {255, 128, 0, 64};
		spec.rows = {0, 0x32, 0x10};
		Image image;
		check(decode(make_png(spec), image), "4-bit palette decodes");
		check(pixel_at(image, 0, 0) == 0x40646E78u,
		      "4-bit palette index 3 + tRNS alpha");
		check(pixel_at(image, 1, 0) == 0x0046505Au,
		      "4-bit palette index 2 + tRNS alpha 0");
		check(pixel_at(image, 2, 0) == 0x8028323Cu,
		      "4-bit palette index 1 + tRNS alpha 128");
		check(pixel_at(image, 3, 0) == 0xFF0A141Eu,
		      "4-bit palette index 0 + default alpha");
	}

	// 1-bit palette, 8 px wide: alternating indices 1,0,1,0,...
	{
		PngSpec spec;
		spec.width = 8;
		spec.height = 1;
		spec.bitDepth = 1;
		spec.colorType = 3;
		spec.palette = {0, 0, 0, 255, 255, 255};
		spec.rows = {0, 0xAA};
		Image image;
		check(decode(make_png(spec), image), "1-bit palette decodes");
		check(pixel_at(image, 0, 0) == 0xFFFFFFFFu, "1-bit palette index 1");
		check(pixel_at(image, 1, 0) == 0xFF000000u, "1-bit palette index 0");
	}

	// Refusals: 16-bit samples, packed RGB, and interlacing.
	{
		PngSpec spec;
		spec.bitDepth = 16;
		spec.colorType = 0;
		spec.rows = {0, 0x00, 0x00};
		Image image;
		check(!decode(make_png(spec), image), "16-bit grey is refused");
	}
	{
		PngSpec spec;
		spec.bitDepth = 2;
		spec.colorType = 2;
		spec.rows = {0, 0x1B};
		Image image;
		check(!decode(make_png(spec), image), "2-bit RGB is refused");
	}
	{
		PngSpec spec;
		spec.bitDepth = 1;
		spec.colorType = 0;
		spec.interlace = 1;
		spec.rows = {0, 0x00};
		Image image;
		check(!decode(make_png(spec), image), "interlaced PNG is refused");
	}
#endif
}

// ---- BitmapText font metrics --------------------------------------------

void test_font_metrics_fallback() {
	using spd::game::com::watabou::noosa::BitmapText;

	// No asset loader is installed in this process before test_real_font()
	// runs, so the built-in 5x7 table is active. tests/noosa/test_bitmap_text
	// pins the same numbers through BitmapText itself.
	check(!BitmapText::pixelFontLoaded(),
	      "font sheet unavailable before the loader is installed");
	check(BitmapText::tracking() == 1, "fallback tracking is +1");
	check(BitmapText::glyphWidth('A') == 5, "fallback glyph is 5 px");
	check(BitmapText::advance('A') == 6, "fallback advance is 6 px");
	check(BitmapText::glyphHeight() == 7, "fallback cell is 7 px");
	check(BitmapText::linePitch() == 8, "line pitch is 8 px");
	check(BitmapText::textWidth("PLAY") == 23, "fallback PLAY width");

	BitmapText play("PLAY");
	check((int)play.width == 23 && (int)play.height == 7,
	      "BitmapText fallback measures 23x7");
	check(play.baseLine() == 6.0f, "baseline is row 6");
}

void test_font_sheet_split() {
	using spd::game::com::watabou::noosa::Bitmap;
	using spd::game::com::watabou::noosa::BitmapText;

	// 12 px wide, 8 tall: a 2 px transparent lead, then ink runs [2,5),
	// [7,9) and [10,12) separated by single transparent columns.
	Bitmap sheet(12, 8);
	for (int y = 0; y < 8; ++y) {
		sheet.set(2, y, 0xFFFFFFFF);
		sheet.set(3, y, 0xFFFFFFFF);
		sheet.set(4, y, 0xFFFFFFFF);
		sheet.set(7, y, 0xFF000000);
		sheet.set(8, y, 0xFF000000);
		sheet.set(10, y, 0x80FFFFFF);
		sheet.set(11, y, 0x80FFFFFF);
	}
	std::vector<BitmapText::GlyphRect> glyphs;
	BitmapText::splitGlyphSheet(sheet, glyphs);
	check(glyphs.size() == 96, "one glyph rect per LATIN_FULL character");
	check(glyphs[0].left == 0 && glyphs[0].width() == 2,
	      "space is the leading transparent run");
	check(glyphs[1].width() == 3, "'!' is the first ink run");
	check(glyphs[2].width() == 2, "'\"' is the second ink run");
	check(glyphs[3].width() == 2, "'#' is the third ink run");
	check(glyphs[4].width() == 0, "a run past the ink is empty");

	const char* latin = BitmapText::LATIN_FULL();
	check(std::strlen(latin) == 96, "LATIN_FULL covers 0x20..0x7F");
	check(latin[0] == ' ', "LATIN_FULL starts at space");
	check(latin[95] == 0x7F, "LATIN_FULL ends at DEL");
}

// ---- 3: HAL file contract over the staged tree ---------------------------

std::string staging_dir() {
	const char* env = std::getenv("SPD_ASSET_STAGE_DIR");
	if (env != nullptr && env[0] != '\0') return std::string(env);
	return std::string(SPD_SOURCE_DIR) + "/assets/generated";
}

bool magic_ok(const std::string& ext, const std::uint8_t* bytes, int count) {
	// tools/stage_assets.py re-encodes every JPEG as PNG (the runtime only has
	// a PNG decoder), so staged .jpg/.jpeg payloads are PNG files too.
	if (ext == "png" || ext == "jpg" || ext == "jpeg") {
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
		if (got > 0 &&
		    (ext == "png" || ext == "jpg" || ext == "jpeg" ||
		     ext == "ogg" || ext == "wav")) {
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

// ---- real pixel font through BitmapCache + the staging tree --------------

void test_real_font() {
	using spd::game::com::watabou::noosa::BitmapText;
	using spd::game::com::watabou::utils::BitmapCache;
	namespace asset = spd::hal::asset;

	if (hal_files_init() != HAL_OK) {
		check(false, "hal_files_init() succeeds for the font");
		return;
	}
	const std::string dir = staging_dir();
	bool visible = hal_files_exists(dir.c_str()) == 1;
	if (!visible && ASSET_MANIFEST_COUNT > 0) {
		visible = hal_files_exists(
		              (dir + "/" + ASSET_MANIFEST[0].path).c_str()) == 1;
	}
	if (!visible) {
		std::printf("note: staging dir absent; real font checks SKIPPED\n");
		hal_files_shutdown();
		return;
	}

	asset::setStageRoot(dir.c_str());

#if defined(SPD_HAVE_MINIZ)
	// fonts/pixel_font.png is a 4-bit palette PNG, so this also decodes real
	// Java sub-byte data (the fixtures above are synthetic).
	asset::Image image;
	check(asset::loadPng("fonts/pixel_font.png", image) == asset::Status::Ok,
	      "pixel font PNG loads through manifest + HAL");
	check(image.width == 1024 && image.height == 8,
	      "pixel font sheet is 1024x8");
	check(pixel_at(image, 0, 0) == 0u, "font sheet corner is transparent");
	check(pixel_at(image, 3, 0) == 0xFF000000u,
	      "font sheet '!' column is opaque black");
	check(pixel_at(image, 4, 1) == 0xFFFFFFFFu,
	      "font sheet '!' inner pixel is opaque white");
#endif

	BitmapCache::installHalAssetLoader();
	check(BitmapText::pixelFontLoaded(), "BitmapText loads the pixel font");
	if (BitmapText::pixelFontLoaded()) {
		check(BitmapText::tracking() == -1, "pixel font tracking is -1");
		check(BitmapText::glyphWidth(' ') == 3, "pixel space is 3 px");
		check(BitmapText::glyphWidth('!') == 3, "pixel '!' is 3 px");
		check(BitmapText::glyphWidth('"') == 5, "pixel '\"' is 5 px");
		check(BitmapText::glyphWidth('A') == 5, "pixel 'A' is 5 px");
		check(BitmapText::glyphWidth('M') == 7, "pixel 'M' is 7 px");
		check(BitmapText::advance('A') == 4, "pixel advance is width - 1");
		check(BitmapText::glyphHeight() == 8, "pixel cell is 8 px");
		check(BitmapText::textWidth("PLAY") == 17, "pixel PLAY width");
		BitmapText play("PLAY");
		check((int)play.width == 17 && (int)play.height == 8,
		      "BitmapText pixel font measures 17x8");
		check(play.baseLine() == 6.0f, "pixel font baseline is row 6");
	}

	// Leave no process-wide state behind for later checks.
	BitmapCache::clear();
	asset::setStageRoot(nullptr);
	hal_files_shutdown();
}

}  // namespace

int main() {
	test_manifest();
	test_png_decode();
	test_font_metrics_fallback();
	test_font_sheet_split();
	test_staged_files();
	test_real_font();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("assets pipeline: all %d checks passed\n", g_checks);
	return 0;
}
