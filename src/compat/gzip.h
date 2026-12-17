// SPD-MCU -- gzip container I/O for save files.
//
// The original game writes saves with java.util.zip.GZIPOutputStream(stream,
// 4096) over UTF-8 JSON. We reproduce the *container* (a valid RFC 1952 gzip
// member with FMTIME=0 and OS=255) but not the deflate byte stream: per the
// coordinator decision (board #8) our contract is semantic equivalence, and
// matching zlib's exact match-finding is neither portable nor useful.
//
// See docs/SAVES.md for the measured Java header bytes and what differs.
#ifndef SPD_COMPAT_GZIP_H
#define SPD_COMPAT_GZIP_H

#include <cstddef>
#include <cstdint>
#include <string>

namespace spd {
namespace gzip {

// True when the buffer starts with the gzip magic 0x1f 0x8b, which is exactly
// how Bundle.read() decides whether to decompress. Exposed so the save layer can
// mirror that sniff without duplicating the constant.
bool looksCompressed(const char* data, size_t len);

// Compress `in` into a complete gzip member (header + deflate + CRC32 + ISIZE).
// `level` is a zlib/deflate level 0..9; 6 matches GZIPOutputStream's default
// (java.util.zip.Deflater.DEFAULT_COMPRESSION == 6).
// Returns false on failure (out is then unspecified but valid to free).
bool compress(const std::string& in, std::string& out, int level = 6);

// Decompress a complete gzip file. Concatenated members are inflated in order
// (as java.util.zip.GZIPInputStream does); trailing bytes that are not another
// member are tolerated as padding. Returns false on a corrupt stream or if a
// CRC/ISIZE check fails.
bool decompress(const char* data, size_t len, std::string& out);
bool decompress(const std::string& in, std::string& out);

// Same pair, but silently pass data through when it is not gzip-wrapped. This
// is the shape Bundle needs: the Java reader sniffs the magic and either
// inflates or parses the bytes as plain JSON.
bool decompressIfNeeded(const char* data, size_t len, std::string& out);

// zlib's crc32 over a buffer, seeded with `crc` (start with 0). Exposed for
// tests that want to check the gzip trailer we emit.
uint32_t crc32(uint32_t crc, const void* data, size_t len);

}  // namespace gzip
}  // namespace spd

#endif  // SPD_COMPAT_GZIP_H
