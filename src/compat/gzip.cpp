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

const uint8_t kMagic0 = 0x1f;
const uint8_t kMagic1 = 0x8b;
const uint8_t kMethod = 0x08;  // deflate
const uint8_t kOsUnknown = 255;

const size_t kHeaderLen = 10;   // ID1 ID2 CM FLG MTIME(4) XFL OS
const size_t kTrailerLen = 8;   // CRC32(4) ISIZE(4)
// Sane cap for a save file, per member and for the concatenated payload.
const size_t kInflateCap = 64 * 1024 * 1024;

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
#if defined(SPD_HAVE_MINIZ)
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
#else
    z_stream zs;
    std::memset(&zs, 0, sizeof(zs));
    if (deflateInit2(&zs, level, Z_DEFLATED, -15, 9, Z_DEFAULT_STRATEGY) !=
        Z_OK) {
        return false;
    }
    out.clear();
    out.resize((size_t)deflateBound(&zs, (uLong)inLen) + 64);

    zs.next_in = (Bytef*)in;
    zs.avail_in = (uInt)inLen;
    zs.next_out = (Bytef*)&out[0];
    zs.avail_out = (uInt)out.size();

    int rc = deflate(&zs, Z_FINISH);
    if (rc != Z_STREAM_END) {
        deflateEnd(&zs);
        return false;
    }
    out.resize((size_t)zs.total_out);
    deflateEnd(&zs);
    return true;
#endif
}

// Inflate one raw deflate stream. `inLen` may run past the end of the stream:
// the deflate format marks its own end, so trailing bytes are left alone and
// reported back through *consumed (the number of input bytes actually used).
bool inflateRaw(const char* in, size_t inLen, std::string& out,
                size_t* consumed) {
    out.clear();
    if (consumed) *consumed = 0;
#if defined(SPD_HAVE_MINIZ)
    mz_stream zs;
    std::memset(&zs, 0, sizeof(zs));
    if (mz_inflateInit2(&zs, -MZ_DEFAULT_WINDOW_BITS) != MZ_OK) return false;

    const size_t chunk = 16 * 1024;
    std::string buf(chunk, '\0');
    zs.next_in = (const unsigned char*)in;
    zs.avail_in = (unsigned int)inLen;

    for (;;) {
        zs.next_out = (unsigned char*)&buf[0];
        zs.avail_out = (unsigned int)chunk;
        int rc = mz_inflate(&zs, MZ_NO_FLUSH);
        size_t produced = chunk - zs.avail_out;
        if (produced) out.append(buf.data(), produced);
        if (out.size() > kInflateCap) { mz_inflateEnd(&zs); return false; }
        if (rc == MZ_STREAM_END) break;
        if (rc != MZ_OK) { mz_inflateEnd(&zs); return false; }
        // MZ_OK with no progress and no input left would spin forever.
        if (produced == 0 && zs.avail_in == 0) { mz_inflateEnd(&zs); return false; }
    }
    if (consumed) *consumed = (size_t)zs.total_in;
    mz_inflateEnd(&zs);
    return true;
#else
    z_stream zs;
    std::memset(&zs, 0, sizeof(zs));
    if (inflateInit2(&zs, -15) != Z_OK) return false;

    const size_t chunk = 16 * 1024;
    std::string buf(chunk, '\0');
    zs.next_in = (Bytef*)in;
    zs.avail_in = (uInt)inLen;

    for (;;) {
        zs.next_out = (Bytef*)&buf[0];
        zs.avail_out = (uInt)chunk;
        int rc = inflate(&zs, Z_NO_FLUSH);
        size_t produced = chunk - zs.avail_out;
        if (produced) out.append(buf.data(), produced);
        if (out.size() > kInflateCap) { inflateEnd(&zs); return false; }
        if (rc == Z_STREAM_END) break;
        if (rc != Z_OK) { inflateEnd(&zs); return false; }
        if (produced == 0 && zs.avail_in == 0) { inflateEnd(&zs); return false; }
    }
    if (consumed) *consumed = (size_t)zs.total_in;
    inflateEnd(&zs);
    return true;
#endif
}

// Inflate one complete gzip member from the front of [data, data+len).
// On success `out` holds the payload and `memberLen` the bytes consumed
// (header + deflate body + trailer). On failure the caller must not trust `out`.
bool inflateMember(const char* data, size_t len, std::string& out,
                   size_t& memberLen) {
    out.clear();
    memberLen = 0;
    if (len < kHeaderLen + kTrailerLen) return false;
    if ((uint8_t)data[0] != kMagic0 || (uint8_t)data[1] != kMagic1) return false;
    if ((uint8_t)data[2] != kMethod) return false;  // RFC 1952: deflate only

    uint8_t flg = (uint8_t)data[3];
    size_t p = kHeaderLen;
    if (flg & 0x04) {  // FEXTRA
        if (p + 2 > len) return false;
        size_t xlen =
            (size_t)(uint8_t)data[p] | ((size_t)(uint8_t)data[p + 1] << 8);
        p += 2;
        if (xlen > len - p) return false;
        p += xlen;
    }
    if (flg & 0x08) {  // FNAME, zero-terminated
        while (p < len && data[p] != '\0') ++p;
        if (p >= len) return false;
        ++p;
    }
    if (flg & 0x10) {  // FCOMMENT, zero-terminated
        while (p < len && data[p] != '\0') ++p;
        if (p >= len) return false;
        ++p;
    }
    if (flg & 0x02) {  // FHCRC
        if (p + 2 > len) return false;
        p += 2;
    }
    if (p + kTrailerLen > len) return false;

    size_t used = 0;
    if (!inflateRaw(data + p, len - p, out, &used)) return false;
    if (used > len - p || len - p - used < kTrailerLen) return false;

    const char* trailer = data + p + used;
    uint32_t wantCrc = getU32LE(trailer);
    uint32_t wantSize = getU32LE(trailer + 4);
    if (wantCrc != crc32(0, out.data(), out.size())) return false;
    if (wantSize != (uint32_t)(out.size() & 0xFFFFFFFFu)) return false;
    memberLen = p + used + kTrailerLen;
    return true;
}

}  // namespace

bool looksCompressed(const char* data, size_t len) {
    if (!data || len < 2) return false;
    return (uint8_t)data[0] == kMagic0 && (uint8_t)data[1] == kMagic1;
}

uint32_t crc32(uint32_t crc, const void* data, size_t len) {
#if defined(SPD_HAVE_MINIZ)
    return (uint32_t)mz_crc32((mz_ulong)crc, (const unsigned char*)data, len);
#else
    uLong c = (uLong)crc;
    const Bytef* p = (const Bytef*)data;
    // zlib's crc32 takes a uInt length; walk the buffer in addressable chunks.
    while (len > 0) {
        uInt n = len > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uInt)len;
        c = ::crc32(c, p, n);
        p += n;
        len -= n;
    }
    return (uint32_t)c;
#endif
}

bool compress(const std::string& in, std::string& out, int level) {
    if (level < 0 || level > 9) level = 6;
    std::string body;
    if (!deflateRaw(in.data(), in.size(), body, level)) return false;

    out.clear();
    out.reserve(body.size() + kHeaderLen + kTrailerLen);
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

    // A gzip file may hold several concatenated members (RFC 1952 section
    // 2.2); java.util.zip.GZIPInputStream reads them all, so do we. Bytes after
    // the last member that are not another member are treated as padding.
    std::string acc;
    size_t pos = 0;
    bool any = false;
    while (looksCompressed(data + pos, len - pos)) {
        std::string member;
        size_t memberLen = 0;
        if (!inflateMember(data + pos, len - pos, member, memberLen) ||
            memberLen == 0) {
            return false;
        }
        acc += member;
        if (acc.size() > kInflateCap) return false;
        pos += memberLen;
        any = true;
    }
    if (!any) return false;
    out.swap(acc);
    return true;
}

bool decompress(const std::string& in, std::string& out) {
    return decompress(in.data(), in.size(), out);
}

bool decompressIfNeeded(const char* data, size_t len, std::string& out) {
    if (!data) {
        // Mirrors an empty buffer; std::string::assign(nullptr, 0) is UB.
        out.clear();
        return len == 0;
    }
    if (looksCompressed(data, len)) return decompress(data, len, out);
    out.assign(data, len);
    return true;
}

}  // namespace gzip
}  // namespace spd
