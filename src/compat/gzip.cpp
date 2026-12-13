#include "compat/gzip.h"

#include <cstring>

#if defined(SPD_HAVE_MINIZ)
#include "miniz.h"
#elif defined(SPD_HAVE_ZLIB)
#include <zlib.h>
#else
#error "gzip.cpp needs either SPD_HAVE_MINIZ (vendored miniz) or SPD_HAVE_ZLIB"
#endif

namespace spd {
namespace gzip {

namespace {

const uint8_t  kMagic0 = 0x1f;
const uint8_t  kMagic1 = 0x8b;
const uint8_t  kMethod = 0x08;  // deflate
const uint8_t  kOsUnknown = 255;

void putU32LE(std::string& s, uint32_t v) {
    s.push_back((char)(v & 0xFF));
    s.push_back((char)((v >> 8) & 0xFF));
    s.push_back((char)((v >> 16) & 0xFF));
    s.push_back((char)((v >> 24) & 0xFF));
}

uint32_t getU32LE(const char* p) {
    return (uint32_t)(uint8_t)p[0] | ((uint32_t)(uint8_t)p[1] << 8) |
           ((uint32_t)(uint8_t)p[2] << 16) | ((uint32_t)(uint8_t)p[3] << 24);
}

// Raw deflate (window_bits = -15 means "no zlib header/trailer"), which is what
// a gzip member's payload is.
bool deflateRaw(const char* in, size_t inLen, std::string& out, int level) {
    mz_stream zs;
    std::memset(&zs, 0, sizeof(zs));
    if (mz_deflateInit2(&zs, level, MZ_DEFLATED, -MZ_DEFAULT_WINDOW_BITS, 9,
                        MZ_DEFAULT_STRATEGY) != MZ_OK) {
        return false;
    }
    out.clear();
    // Conservative bound; deflate can expand incompressible input slightly.
    out.resize(mz_compressBound((mz_ulong)inLen) + 64);

    zs.next_in = (const unsigned char*)in;
    zs.avail_in = (unsigned int)inLen;
    zs.next_out = (unsigned char*)&out[0];
    zs.avail_out = (unsigned int)out.size();

    int rc = mz_deflate(&zs, MZ_FINISH);
    if (rc != MZ_STREAM_END) {
        mz_deflateEnd(&zs);
        return false;
    }
    out.resize(zs.total_out);
    mz_deflateEnd(&zs);
    return true;
}

// Inflate a raw deflate stream that ends at `inLen` or at the end of the gzip
// member (the 8-byte trailer is not part of the deflate stream, so we hand
// inflate only the bytes before it and let it report STREAM_END).
bool inflateRaw(const char* in, size_t inLen, std::string& out) {
    mz_stream zs;
    std::memset(&zs, 0, sizeof(zs));
    if (mz_inflateInit2(&zs, -MZ_DEFAULT_WINDOW_BITS) != MZ_OK) return false;

    out.clear();
    size_t chunk = 16 * 1024;
    std::string buf(chunk, '\0');
    zs.next_in = (const unsigned char*)in;
    zs.avail_in = (unsigned int)inLen;

    for (;;) {
        zs.next_out = (unsigned char*)&buf[0];
        zs.avail_out = (unsigned int)chunk;
        int rc = mz_inflate(&zs, MZ_NO_FLUSH);
        size_t produced = chunk - zs.avail_out;
        if (produced) out.append(buf.data(), produced);
        if (rc == MZ_STREAM_END) break;
        if (rc != MZ_OK) { mz_inflateEnd(&zs); return false; }
        // MZ_OK with no progress and no input left would spin forever.
        if (produced == 0 && zs.avail_in == 0) { mz_inflateEnd(&zs); return false; }
        if (out.size() > (size_t)64 * 1024 * 1024) {  // sane cap for a save file
            mz_inflateEnd(&zs);
            return false;
        }
    }
    mz_inflateEnd(&zs);
    return true;
}

}  // namespace

bool looksCompressed(const char* data, size_t len) {
    if (!data || len < 2) return false;
    return (uint8_t)data[0] == kMagic0 && (uint8_t)data[1] == kMagic1;
}

uint32_t crc32(uint32_t crc, const void* data, size_t len) {
    return (uint32_t)mz_crc32((mz_ulong)crc, (const unsigned char*)data, len);
}

bool compress(const std::string& in, std::string& out, int level) {
    if (level < 0 || level > 9) level = 6;
    std::string body;
    if (!deflateRaw(in.data(), in.size(), body, level)) return false;

    out.clear();
    out.reserve(body.size() + 18);
    // ---- RFC 1952 header, 10 bytes. Identical shape to GZIPOutputStream:
    //      ID1 ID2 CM FLG MTIME(4) XFL OS, with MTIME = 0 and OS = 255.
    out.push_back((char)kMagic0);
    out.push_back((char)kMagic1);
    out.push_back((char)kMethod);
    out.push_back((char)0);        // FLG: no FTEXT/FHCRC/FEXTRA/FNAME/FCOMMENT
    putU32LE(out, 0);              // MTIME = 0 (deterministic output)
    out.push_back((char)0);        // XFL = 0 (Java writes 0 for all levels)
    out.push_back((char)kOsUnknown);
    out += body;
    // ---- trailer: CRC32 of the *uncompressed* data, then ISIZE mod 2^32.
    putU32LE(out, crc32(0, in.data(), in.size()));
    putU32LE(out, (uint32_t)(in.size() & 0xFFFFFFFFu));
    return true;
}

bool decompress(const char* data, size_t len, std::string& out) {
    out.clear();
    if (!looksCompressed(data, len)) return false;
    if (len < 18) return false;  // 10-byte header + 8-byte trailer minimum

    size_t p = 2;
    uint8_t flg = (uint8_t)data[p + 1];
    // Re-derive header offsets: ID1 ID2 CM FLG MTIME XFL OS
    p = 10;

    if (flg & 0x04) {  // FEXTRA
        if (p + 2 > len) return false;
        size_t xlen = (size_t)(uint8_t)data[p] | ((size_t)(uint8_t)data[p + 1] << 8);
        p += 2 + xlen;
    }
    if (flg & 0x08) {  // FNAME, zero-terminated
        while (p < len && data[p] != '\0') ++p;
        ++p;
    }
    if (flg & 0x10) {  // FCOMMENT, zero-terminated
        while (p < len && data[p] != '\0') ++p;
        ++p;
    }
    if (flg & 0x02) p += 2;  // FHCRC
    if (p + 8 > len) return false;

    size_t bodyLen = len - p - 8;
    if (!inflateRaw(data + p, bodyLen, out)) return false;

    uint32_t wantCrc = getU32LE(data + len - 8);
    uint32_t wantSize = getU32LE(data + len - 4);
    if (wantCrc != crc32(0, out.data(), out.size())) return false;
    if (wantSize != (uint32_t)(out.size() & 0xFFFFFFFFu)) return false;
    return true;
}

bool decompress(const std::string& in, std::string& out) {
    return decompress(in.data(), in.size(), out);
}

bool decompressIfNeeded(const char* data, size_t len, std::string& out) {
    if (looksCompressed(data, len)) return decompress(data, len, out);
    out.assign(data, len);
    return true;
}

}  // namespace gzip
}  // namespace spd

