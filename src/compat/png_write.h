// SPD-MCU -- PNG encoding for captured frames (the visual half of the replay
// harness).
//
// The decoder lives in hal/asset_io.h (pngDecode); this is its writer: a
// small deterministic 8-bit RGBA encoder built on the vendored miniz. A
// captured PC frame can be dumped as a PNG and inspected (or diffed against a
// golden file) later, both on the desktop and in tests.
#ifndef SPD_COMPAT_PNG_WRITE_H
#define SPD_COMPAT_PNG_WRITE_H

#include <cstdint>

namespace spd {
namespace compat {

// Pixels are 0xAARRGGBB, the noosa::Bitmap and hal/asset_io.h convention.
// `path` is a HAL path: the file is written through the HAL Files group
// (hal_files_open(path, "wb") / hal_files_write_at / hal_files_close), so the
// test stub filesystem works exactly like the PC one.
// Returns false on any failure (bad args, no miniz, HAL write error).
bool writePng(const char* path, const std::uint32_t* argb, int width,
              int height);

}  // namespace compat
}  // namespace spd

#endif  // SPD_COMPAT_PNG_WRITE_H
