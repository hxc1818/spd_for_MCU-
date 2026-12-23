#include "compat/png_write.h"

#include <cstddef>
#include <vector>

#include "hal/hal.h"

#if defined(SPD_HAVE_MINIZ)
#include "miniz.h"
#endif

namespace spd {
namespace compat {

#if defined(SPD_HAVE_MINIZ)

namespace {

// PNG integers are big-endian.
void putU32Be(std::vector<std::uint8_t>& out, std::uint32_t value) {
	out.push_back((std::uint8_t)(value >> 24));
	out.push_back((std::uint8_t)(value >> 16));
	out.push_back((std::uint8_t)(value >> 8));
	out.push_back((std::uint8_t)value);
}

// Append one PNG chunk: length, type, body, then the CRC32 over type + body
// (the same polynomial zlib uses; miniz computes it). The whole file is built
// in memory so the HAL sees one ordered write.
void putChunk(std::vector<std::uint8_t>& out, const char type[4],
              const std::uint8_t* body, std::size_t len) {
	putU32Be(out, (std::uint32_t)len);
	const std::size_t crcStart = out.size();
	out.insert(out.end(), type, type + 4);
	if (len != 0) out.insert(out.end(), body, body + len);
	const std::uint32_t crc =
	    (std::uint32_t)mz_crc32(0, out.data() + crcStart, 4 + len);
	putU32Be(out, crc);
}

// Write the whole buffer; the HAL length is int32_t, so split long writes.
bool writeAll(HalFile* file, const std::uint8_t* data, std::size_t len) {
	while (len != 0) {
		const std::int32_t chunk =
		    len > 0x7FFFFFFFu ? 0x7FFFFFFF : (std::int32_t)len;
		if (hal_files_write_at(file, data, chunk) != chunk) return false;
		data += chunk;
		len -= (std::size_t)chunk;
	}
	return true;
}

}  // namespace

#endif  // SPD_HAVE_MINIZ

bool writePng(const char* path, const std::uint32_t* argb, int width,
              int height) {
	if (path == nullptr || path[0] == '\0' || argb == nullptr || width <= 0 ||
	    height <= 0) {
		return false;
	}
#if !defined(SPD_HAVE_MINIZ)
	// No deflate implementation: the IDAT stream cannot be produced.
	return false;
#else
	const std::int64_t pixels =
	    (std::int64_t)width * (std::int64_t)height;
	// One filter byte per row plus RGBA per pixel. Keep the raw buffer and
	// both miniz lengths inside 2 GB: mz_ulong is 32-bit on Windows even in a
	// 64-bit build, and a captured frame is never close to this anyway.
	if (pixels > (0x7FFFFFFFLL - height) / 4) return false;

	// Raw scanlines: filter type 0 (None) then row-major RGBA, top-down.
	std::vector<std::uint8_t> raw;
	raw.reserve((std::size_t)pixels * 4 + (std::size_t)height);
	for (int y = 0; y < height; ++y) {
		raw.push_back(0);
		for (int x = 0; x < width; ++x) {
			const std::uint32_t p =
			    argb[(std::size_t)y * (std::size_t)width + (std::size_t)x];
			raw.push_back((std::uint8_t)(p >> 16));  // R
			raw.push_back((std::uint8_t)(p >> 8));   // G
			raw.push_back((std::uint8_t)p);          // B
			raw.push_back((std::uint8_t)(p >> 24));  // A
		}
	}

	// One zlib stream (mz_compress adds the zlib header/adler32 that PNG's
	// IDAT expects), at miniz's default level - deterministic bytes.
	mz_ulong packedLen = mz_compressBound((mz_ulong)raw.size());
	std::vector<std::uint8_t> packed((std::size_t)packedLen);
	if (mz_compress(packed.data(), &packedLen, raw.data(),
	                (mz_ulong)raw.size()) != MZ_OK) {
		return false;
	}
	packed.resize((std::size_t)packedLen);

	std::vector<std::uint8_t> png;
	png.reserve(8 + 25 + (12 + packed.size()) + 12);
	static const std::uint8_t kSignature[8] = {0x89, 0x50, 0x4E, 0x47,
	                                          0x0D, 0x0A, 0x1A, 0x0A};
	png.insert(png.end(), kSignature, kSignature + 8);

	std::vector<std::uint8_t> ihdr;
	putU32Be(ihdr, (std::uint32_t)width);
	putU32Be(ihdr, (std::uint32_t)height);
	ihdr.push_back(8);  // bit depth
	ihdr.push_back(6);  // colour type: RGBA
	ihdr.push_back(0);  // compression: deflate
	ihdr.push_back(0);  // filter method: adaptive
	ihdr.push_back(0);  // interlace: none
	putChunk(png, "IHDR", ihdr.data(), ihdr.size());
	putChunk(png, "IDAT", packed.data(), packed.size());
	putChunk(png, "IEND", nullptr, 0);

	HalFile* file = hal_files_open(path, "wb");
	if (file == nullptr) return false;
	const bool wrote = writeAll(file, png.data(), png.size());
	// Close even after a failed write; a close error can mean the last bytes
	// never reached the filesystem, so it fails the call too.
	const int closed = hal_files_close(file);
	return wrote && closed == HAL_OK;
#endif
}

}  // namespace compat
}  // namespace spd
