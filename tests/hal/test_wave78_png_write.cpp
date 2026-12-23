// Wave 78 lane A: the PNG writer (compat/png_write.h) round-trips through the
// PNG decoder (hal/asset_io.h) over the HAL stub filesystem.
//
// WHAT THIS PINS
//  1. writePng() writes a real PNG through the HAL file API - 8-bit RGBA,
//     filter-0 rows, one IDAT chunk - and pngDecode() reads it back with the
//     exact width/height and every pixel equal. The 4x3 image gives all twelve
//     pixels a distinct alpha (0 included), so a dropped or reordered alpha
//     byte cannot hide.
//  2. The same input encodes to the same bytes (deterministic output).
//  3. The 1x1 edge case.
//  4. Bad arguments are refused without creating a file or crashing.
//
// No window, no SDL: this links spd_hal_stub only.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <system_error>
#include <vector>

#include "compat/png_write.h"
#include "hal/asset_io.h"
#include "hal/hal.h"
#include "hal_stub.h"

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

#if defined(SPD_HAVE_MINIZ)

bool readFile(const char* path, std::vector<std::uint8_t>& out) {
	const std::int32_t size = hal_files_size(path);
	if (size <= 0) return false;
	out.resize((std::size_t)size);
	return hal_files_read(path, out.data(), size) == size;
}

// Read a written PNG back through the HAL and decode it.
bool readAndDecode(const char* path, spd::hal::asset::Image& image) {
	std::vector<std::uint8_t> bytes;
	if (!readFile(path, bytes)) return false;
	return spd::hal::asset::pngDecode(bytes.data(), bytes.size(), image);
}

#endif  // SPD_HAVE_MINIZ

}  // namespace

int main() {
	hal_files_init();
	hal_stub_files_reset("spd_wave78_png");

	const int w = 4;
	const int h = 3;
	std::uint32_t argb[w * h];
	for (int y = 0; y < h; ++y) {
		for (int x = 0; x < w; ++x) {
			const int i = y * w + x;
			// Distinct alpha per pixel, 0 included; every channel varies.
			const std::uint32_t a = (std::uint32_t)(i * 23) & 0xFFu;
			const std::uint32_t r = (std::uint32_t)(x * 60 + 5) & 0xFFu;
			const std::uint32_t g = (std::uint32_t)(y * 80 + 7) & 0xFFu;
			const std::uint32_t b =
			    (std::uint32_t)((x + y) * 33 + 11) & 0xFFu;
			argb[i] = (a << 24) | (r << 16) | (g << 8) | b;
		}
	}

#if defined(SPD_HAVE_MINIZ)
	// ------------------------------------------------ 4x3 round trip
	check(spd::compat::writePng("wave78_4x3.png", argb, w, h),
	      "writePng writes a 4x3 image through the HAL");
	{
		spd::hal::asset::Image image;
		check(readAndDecode("wave78_4x3.png", image),
		      "the 4x3 PNG decodes with pngDecode");
		check(image.width == w && image.height == h,
		      "the decoded 4x3 dimensions match");
		bool same = image.pixels.size() == (std::size_t)(w * h);
		for (std::size_t i = 0; same && i < image.pixels.size(); ++i) {
			same = image.pixels[i] == argb[i];
		}
		check(same, "every 4x3 pixel round-trips exactly (ARGB)");
	}

	check(spd::compat::writePng("wave78_again.png", argb, w, h),
	      "writePng writes the same image a second time");
	{
		std::vector<std::uint8_t> first;
		std::vector<std::uint8_t> second;
		check(readFile("wave78_4x3.png", first) &&
		          readFile("wave78_again.png", second) &&
		          first == second,
		      "the same image encodes to the same bytes (deterministic)");
	}

	// ------------------------------------------------ 1x1
	{
		const std::uint32_t one = 0x7F336699u;
		check(spd::compat::writePng("wave78_1x1.png", &one, 1, 1),
		      "writePng writes a 1x1 image");
		spd::hal::asset::Image image;
		check(readAndDecode("wave78_1x1.png", image),
		      "the 1x1 PNG decodes");
		check(image.width == 1 && image.height == 1 &&
		          image.pixels.size() == 1 && image.pixels[0] == one,
		      "the 1x1 pixel round-trips exactly");
	}
#else
	check(!spd::compat::writePng("wave78_4x3.png", argb, w, h),
	      "without miniz writePng refuses instead of writing a broken PNG");
	check(hal_files_size("wave78_4x3.png") < 0,
	      "the refused write created no file");
#endif

	// ------------------------------------------------ bad arguments
	check(!spd::compat::writePng("wave78_bad.png", nullptr, w, h),
	      "a null image is refused");
	check(!spd::compat::writePng("wave78_bad.png", argb, 0, h),
	      "a zero width is refused");
	check(!spd::compat::writePng("wave78_bad.png", argb, w, 0),
	      "a zero height is refused");
	check(!spd::compat::writePng("wave78_bad.png", argb, -1, h),
	      "a negative width is refused");
	check(!spd::compat::writePng(nullptr, argb, w, h),
	      "a null path is refused");
	check(hal_files_size("wave78_bad.png") < 0,
	      "no refused call created a file");

	hal_files_shutdown();
	{
		std::error_code ec;
		std::filesystem::remove_all(std::filesystem::path("spd_wave78_png"),
		                            ec);
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave78_png_write: all %d checks passed\n", g_checks);
	return 0;
}
