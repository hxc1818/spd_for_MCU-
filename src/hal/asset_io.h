/* SPD asset runtime I/O - the manifest -> HAL files -> pixels loop.
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * tools/stage_asset.py stages the Java game's assets verbatim under a staging
 * directory and indexes them in src/compat/asset_manifest.h. This header is the
 * runtime half: it resolves an asset name through that index, reads the bytes
 * through the HAL Files group (src/hal/hal.h) and decodes a PNG into ARGB32.
 *
 * Why it lives beside hal.h and not in a backend: every backend (pc_sdl2 on
 * desktop, rp2350 on the RP2350) can serve assets through the same HAL file API
 * - on PC the staging directory is a relative path resolved by the HAL, on Pico
 * it is on the SD card. Nothing here touches SDL, a window or an audio device.
 *
 * STAGING ROOT (first match wins)
 *   1. setStageRoot() override - tests and the game bootstrap
 *   2. $SPD_ASSET_STAGE_DIR
 *   3. "assets/generated" -- a relative path. The PC HAL resolves relative
 *      READ paths under "assets/" against the process working directory first
 *      (a plain spd_pc.exe run from a repo checkout sees ./assets/generated)
 *      and then under the writable root (an installed build). On Pico the
 *      staging tree is on the SD card under the HAL writable root.
 *
 * LOUD FALLBACK CONTRACT: when an asset cannot be loaded the load returns a
 * non-Ok Status and the first failure of each kind prints one line to stderr,
 * prefixed "[spd assets]". Callers get nullptr/no pixels (never a crash, never
 * a silently blank texture): the Java side reports the exception and continues
 * with a null pixmap, and the port keeps that shape. A staging tree that is
 * simply absent is the normal developer state (binary assets are git-ignored),
 * so it is reported once, not per asset.
 *
 * PNG support: non-interlaced, colour types 0 (grey), 2 (RGB), 3 (palette),
 * 6 (RGBA), all five scanline filters. Bit depths 1/2/4 are supported for grey
 * and palette (the packed samples are expanded to one byte each before the
 * pixel loop, exactly as the PNG spec's sample-depth scaling says); the other
 * colour types are 8-bit-per-channel only. Deflate comes from miniz when
 * SPD_HAVE_MINIZ is defined (every spd_core build links it); without a deflate
 * implementation the decoder reports NoDecoder instead of guessing.
 */
#ifndef SPD_HAL_ASSET_IO_H
#define SPD_HAL_ASSET_IO_H

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "compat/asset_manifest.h"
#include "hal/hal.h"

#if defined(SPD_HAVE_MINIZ)
#include <miniz.h>
#endif

namespace spd {
namespace hal {
namespace asset {

/* Why a load failed. Ok is 0 so a zero-initialised Status means success. */
enum class Status {
	Ok = 0,
	NotInManifest,      /* the name is not in asset_manifest.h */
	MissingFile,        /* manifest entry exists, staging file does not */
	SizeMismatch,       /* file size differs from the manifest (asset drift) */
	ShortRead,          /* the file shrank between size() and read() */
	UnsupportedFormat,  /* not a PNG, or a PNG feature the decoder refuses */
	DecodeError,        /* corrupt/truncated PNG stream */
	NoDecoder,          /* built without a deflate implementation */
	NoMemory            /* image would exceed the decoder's size cap */
};

inline const char* statusName(Status status) {
	switch (status) {
	case Status::Ok: return "ok";
	case Status::NotInManifest: return "not-in-manifest";
	case Status::MissingFile: return "missing-file";
	case Status::SizeMismatch: return "size-mismatch";
	case Status::ShortRead: return "short-read";
	case Status::UnsupportedFormat: return "unsupported-format";
	case Status::DecodeError: return "decode-error";
	case Status::NoDecoder: return "no-decoder";
	case Status::NoMemory: return "no-memory";
	}
	return "unknown";
}

/* ---------------------------------------------------------------- root --- */

/* Port-only override; an empty string means "use the environment/default". */
inline std::string& stageRootOverride() {
	static std::string value;
	return value;
}

inline void setStageRoot(const char* root) {
	stageRootOverride() = (root != nullptr) ? root : "";
}

/* Resolved staging root (see the header comment). Never null, may be empty
 * only if a caller explicitly overrode it with "". */
inline std::string stageRoot() {
	if (!stageRootOverride().empty()) return stageRootOverride();
	const char* env = std::getenv("SPD_ASSET_STAGE_DIR");
	if (env != nullptr && env[0] != '\0') return std::string(env);
	return std::string("assets/generated");
}

/* Full HAL path of one manifest entry: "<root>/<relative path>". */
inline std::string assetPath(const char* name) {
	std::string path = stageRoot();
	if (!path.empty() && path.back() != '/' && path.back() != '\\') path += '/';
	path += (name != nullptr) ? name : "";
	return path;
}

/* ---------------------------------------------------------- warnings --- */

/* One line per distinct key, so a missing staging tree cannot flood the log
 * while every asset is requested. Tests can inspect the count. */
inline int& warningCount() {
	static int count = 0;
	return count;
}

inline std::vector<std::string>& warnedKeys() {
	static std::vector<std::string> keys;
	return keys;
}

inline bool warnOnce(const char* key, const char* message) {
	if (key == nullptr || message == nullptr) return false;
	std::vector<std::string>& keys = warnedKeys();
	for (std::size_t i = 0; i < keys.size(); ++i) {
		if (keys[i] == key) return false;
	}
	keys.push_back(key);
	++warningCount();
	std::fprintf(stderr, "[spd assets] %s\n", message);
	return true;
}

/* Test hook: forget the once-per-key warnings. */
inline void resetWarnings() {
	warnedKeys().clear();
	warningCount() = 0;
}

/* Is the staging tree visible through the HAL? Probes the first manifest file
 * because a directory itself is not stat-able on every backend (the Windows
 * stub opens paths with fopen, which refuses directories). */
inline bool stageRootPresent() {
	if (spd::compat::ASSET_MANIFEST_COUNT <= 0) return false;
	const std::string probe =
	    assetPath(spd::compat::ASSET_MANIFEST[0].path);
	return hal_files_exists(probe.c_str()) == 1;
}

/* ------------------------------------------------------------- bytes --- */

struct Blob {
	std::vector<std::uint8_t> bytes;
	std::int32_t manifestSize = 0;
};

/* Read one manifest entry through the HAL file API. */
inline Status readAsset(const char* name, Blob& out) {
	out.bytes.clear();
	out.manifestSize = 0;
	if (name == nullptr || name[0] == '\0') return Status::NotInManifest;

	const spd::compat::AssetEntry* entry = spd::compat::findAsset(name);
	if (entry == nullptr) {
		warnOnce(name, "asset is not in asset_manifest.h - staging tree is "
		               "stale or the name is wrong");
		return Status::NotInManifest;
	}
	out.manifestSize = entry->size;

	const std::string path = assetPath(name);
	const std::int32_t size = hal_files_size(path.c_str());
	if (size < 0) {
		warnOnce("missing-staging-root",
		         "staged assets are not present (binary assets are "
		         "git-ignored); run tools/stage_assets.py - textures and "
		         "audio stay unloaded until then");
		return Status::MissingFile;
	}
	if (size != entry->size) {
		warnOnce(name, "staged file size differs from asset_manifest.h - "
		               "rerun tools/stage_assets.py");
		return Status::SizeMismatch;
	}

	out.bytes.resize(static_cast<std::size_t>(size));
	const std::int32_t got =
	    hal_files_read(path.c_str(), out.bytes.data(), size);
	if (got != size) {
		out.bytes.clear();
		return (got < 0) ? Status::MissingFile : Status::ShortRead;
	}
	return Status::Ok;
}

/* Existence check without reading the whole file. */
inline bool assetExists(const char* name) {
	if (name == nullptr || spd::compat::findAsset(name) == nullptr) {
		return false;
	}
	return hal_files_exists(assetPath(name).c_str()) == 1;
}

/* --------------------------------------------------------------- PNG --- */

/* Decoded image, pixels 0xAARRGGBB (the noosa::Bitmap convention). */
struct Image {
	int width = 0;
	int height = 0;
	std::vector<std::uint32_t> pixels;
};

inline std::uint32_t readBe32(const std::uint8_t* p) {
	return (static_cast<std::uint32_t>(p[0]) << 24) |
	       (static_cast<std::uint32_t>(p[1]) << 16) |
	       (static_cast<std::uint32_t>(p[2]) << 8) |
	       static_cast<std::uint32_t>(p[3]);
}

/* Hard cap on decoded pixels: a hostile header must not overflow int or ask
 * for gigabytes on the RP2350 (520 KB of RAM). 4096x4096 RGBA is 64 MB and is
 * already far beyond anything the game ships. */
inline constexpr std::int64_t kMaxPixels = 4096LL * 4096LL;

/* zlib-inflate `comp` into `out`. Returns false when no decoder is built in. */
inline bool inflateZlib(const std::uint8_t* comp, std::size_t compLen,
                        std::vector<std::uint8_t>& out) {
#if defined(SPD_HAVE_MINIZ)
	std::size_t outLen = 0;
	void* heap = tinfl_decompress_mem_to_heap(
	    comp, compLen, &outLen, TINFL_FLAG_PARSE_ZLIB_HEADER);
	if (heap == nullptr) return false;
	const std::uint8_t* bytes = static_cast<const std::uint8_t*>(heap);
	out.assign(bytes, bytes + outLen);
	mz_free(heap);
	return true;
#else
	(void)comp;
	(void)compLen;
	(void)out;
	warnOnce("no-png-decoder",
	         "no deflate implementation in this build (SPD_HAVE_MINIZ is "
	         "off): PNG assets cannot be decoded, textures stay unloaded");
	return false;
#endif
}

inline int paeth(int a, int b, int c) {
	const int p = a + b - c;
	const int pa = (p > a) ? p - a : a - p;
	const int pb = (p > b) ? p - b : b - p;
	const int pc = (p > c) ? p - c : c - p;
	if (pa <= pb && pa <= pc) return a;
	if (pb <= pc) return b;
	return c;
}

/* One sample of an unfiltered scanline. 8-bit samples are plain bytes; 1/2/4-bit
 * samples are packed MSB-first (PNG's big-endian bit order), which is only ever
 * used by the single-channel grey and palette colour types. */
inline int pngSample(const std::uint8_t* row, int x, int bitDepth) {
	if (bitDepth == 8) return row[x];
	const int perByte = 8 / bitDepth;
	const int shift = 8 - bitDepth * (x % perByte + 1);
	return (row[x / perByte] >> shift) & ((1 << bitDepth) - 1);
}

/* Undo one scanline filter in place. `bpp` is bytes per pixel (1 for palette
 * and grey, 3 for RGB, 4 for RGBA), `prev` the already-unfiltered previous row
 * or null for the first one. */
inline void unfilterRow(std::uint8_t filter, std::uint8_t* row,
                        const std::uint8_t* prev, std::size_t len,
                        std::size_t bpp) {
	switch (filter) {
	case 0:  /* none */
		break;
	case 1:  /* sub */
		for (std::size_t i = bpp; i < len; ++i) {
			row[i] = static_cast<std::uint8_t>(row[i] + row[i - bpp]);
		}
		break;
	case 2:  /* up */
		if (prev != nullptr) {
			for (std::size_t i = 0; i < len; ++i) {
				row[i] = static_cast<std::uint8_t>(row[i] + prev[i]);
			}
		}
		break;
	case 3:  /* average */
		for (std::size_t i = 0; i < len; ++i) {
			const int left = (i >= bpp) ? row[i - bpp] : 0;
			const int up = (prev != nullptr) ? prev[i] : 0;
			row[i] = static_cast<std::uint8_t>(row[i] + ((left + up) >> 1));
		}
		break;
	case 4:  /* paeth */
		for (std::size_t i = 0; i < len; ++i) {
			const int left = (i >= bpp) ? row[i - bpp] : 0;
			const int up = (prev != nullptr) ? prev[i] : 0;
			const int upLeft =
			    (prev != nullptr && i >= bpp) ? prev[i - bpp] : 0;
			row[i] = static_cast<std::uint8_t>(
			    row[i] + paeth(left, up, upLeft));
		}
		break;
	default:
		break;  /* the caller validated 1..4? no: reject in pngDecode */
	}
}

/* Decode a PNG file image from memory. Returns false on any refusal; Image is
 * left empty then. */
inline bool pngDecode(const std::uint8_t* data, std::size_t len, Image& out) {
	out = Image();
	if (data == nullptr || len < 8) return false;
	static const std::uint8_t kSignature[8] = {
	    0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A};
	if (std::memcmp(data, kSignature, 8) != 0) return false;

	int width = 0;
	int height = 0;
	int bitDepth = 0;
	int colorType = -1;
	int interlace = 0;
	bool haveHeader = false;
	std::vector<std::uint8_t> palette;   /* RGB triples */
	std::vector<std::uint8_t> paletteAlpha;
	bool hasKeyTrns = false;
	std::uint16_t trnsGray = 0;
	std::uint16_t trnsR = 0;
	std::uint16_t trnsG = 0;
	std::uint16_t trnsB = 0;
	std::vector<std::uint8_t> compressed;

	std::size_t pos = 8;
	while (pos + 12 <= len) {
		const std::uint32_t chunkLen = readBe32(data + pos);
		const std::uint8_t* type = data + pos + 4;
		const std::size_t body = pos + 8;
		if (chunkLen > len - body || body + chunkLen + 4 > len) return false;

		if (std::memcmp(type, "IHDR", 4) == 0) {
			if (chunkLen < 13) return false;
			width = static_cast<int>(readBe32(data + body));
			height = static_cast<int>(readBe32(data + body + 4));
			bitDepth = data[body + 8];
			colorType = data[body + 9];
			interlace = data[body + 12];
			haveHeader = true;
		} else if (std::memcmp(type, "PLTE", 4) == 0) {
			if (chunkLen % 3 != 0 || chunkLen == 0 || chunkLen > 768) {
				return false;
			}
			palette.assign(data + body, data + body + chunkLen);
		} else if (std::memcmp(type, "tRNS", 4) == 0) {
			if (colorType == 3) {
				paletteAlpha.assign(data + body, data + body + chunkLen);
			} else if (colorType == 0 && chunkLen >= 2) {
				hasKeyTrns = true;
				trnsGray = static_cast<std::uint16_t>(
				    (static_cast<std::uint16_t>(data[body]) << 8) |
				    static_cast<std::uint16_t>(data[body + 1]));
			} else if (colorType == 2 && chunkLen >= 6) {
				hasKeyTrns = true;
				trnsR = static_cast<std::uint16_t>(
				    (static_cast<std::uint16_t>(data[body]) << 8) |
				    static_cast<std::uint16_t>(data[body + 1]));
				trnsG = static_cast<std::uint16_t>(
				    (static_cast<std::uint16_t>(data[body + 2]) << 8) |
				    static_cast<std::uint16_t>(data[body + 3]));
				trnsB = static_cast<std::uint16_t>(
				    (static_cast<std::uint16_t>(data[body + 4]) << 8) |
				    static_cast<std::uint16_t>(data[body + 5]));
			}
		} else if (std::memcmp(type, "IDAT", 4) == 0) {
			compressed.insert(compressed.end(), data + body,
			                  data + body + chunkLen);
		} else if (std::memcmp(type, "IEND", 4) == 0) {
			break;
		}
		pos = body + chunkLen + 4;  /* body + payload + CRC */
	}

	if (!haveHeader || compressed.empty()) return false;
	if (width <= 0 || height <= 0) return false;
	if (interlace != 0) return false;
	if (colorType != 0 && colorType != 2 && colorType != 3 && colorType != 6) {
		return false;
	}
	if (bitDepth != 1 && bitDepth != 2 && bitDepth != 4 && bitDepth != 8) {
		return false;
	}
	// Packed samples exist only for the single-channel types; RGB/RGBA are
	// 8-bit here (16-bit PNGs are refused above).
	if (bitDepth != 8 && colorType != 0 && colorType != 3) return false;
	if (colorType == 3 && palette.empty()) return false;
	const std::int64_t pixels =
	    static_cast<std::int64_t>(width) * static_cast<std::int64_t>(height);
	if (pixels > kMaxPixels) return false;

	const int channels = (colorType == 0) ? 1
	                     : (colorType == 2) ? 3
	                     : (colorType == 3) ? 1
	                                       : 4;
	const int bitsPerPixel = channels * bitDepth;
	// PNG packs rows at the sample depth; a row is ceil(bits / 8) bytes.
	const std::size_t rowBytes =
	    (static_cast<std::size_t>(width) *
	         static_cast<std::size_t>(bitsPerPixel) + 7u) / 8u;
	// Filters work on whole bytes, so bpp is the byte-rounded pixel size
	// (1 for every packed 1/2/4-bit format).
	const std::size_t bpp =
	    static_cast<std::size_t>((bitsPerPixel + 7) / 8);
	const std::size_t expected =
	    static_cast<std::size_t>(height) * (rowBytes + 1);

	std::vector<std::uint8_t> raw;
	if (!inflateZlib(compressed.data(), compressed.size(), raw)) {
		return false;
	}
	if (raw.size() < expected) return false;

	out.width = width;
	out.height = height;
	out.pixels.assign(static_cast<std::size_t>(pixels), 0u);

	const int maxSample = (1 << bitDepth) - 1;
	const std::uint8_t* prev = nullptr;
	for (int y = 0; y < height; ++y) {
		const std::size_t rowStart =
		    static_cast<std::size_t>(y) * (rowBytes + 1);
		const std::uint8_t filter = raw[rowStart];
		if (filter > 4) {
			out = Image();
			return false;
		}
		std::uint8_t* row = raw.data() + rowStart + 1;
		unfilterRow(filter, row, prev, rowBytes, bpp);
		prev = row;

		for (int x = 0; x < width; ++x) {
			const std::uint8_t* p = row + static_cast<std::size_t>(x) *
			                                static_cast<std::size_t>(channels);
			std::uint32_t argb = 0;
			if (colorType == 0) {
				const int rawGrey = pngSample(row, x, bitDepth);
				if (hasKeyTrns && rawGrey == static_cast<int>(trnsGray)) {
					argb = 0u;
				} else {
					int grey = rawGrey;
					if (bitDepth < 8) {
						// PNG sample-depth expansion: 1 -> 255, 2-bit -> *85,
						// 4-bit -> *17.
						grey = grey * 255 / maxSample;
					}
					argb = 0xFF000000u |
					       (static_cast<std::uint32_t>(grey) << 16) |
					       (static_cast<std::uint32_t>(grey) << 8) | grey;
				}
			} else if (colorType == 2) {
				if (hasKeyTrns && p[0] == trnsR && p[1] == trnsG &&
				    p[2] == trnsB) {
					argb = 0u;
				} else {
					argb = 0xFF000000u |
					       (static_cast<std::uint32_t>(p[0]) << 16) |
					       (static_cast<std::uint32_t>(p[1]) << 8) | p[2];
				}
			} else if (colorType == 3) {
				// Palette indices are raw samples, never scaled.
				const std::size_t index =
				    static_cast<std::size_t>(pngSample(row, x, bitDepth));
				if (index * 3 + 2 >= palette.size()) {
					out = Image();
					return false;
				}
				std::uint32_t alpha = 0xFFu;
				if (index < paletteAlpha.size()) alpha = paletteAlpha[index];
				argb = (alpha << 24) |
				       (static_cast<std::uint32_t>(palette[index * 3]) << 16) |
				       (static_cast<std::uint32_t>(palette[index * 3 + 1]) << 8) |
				       palette[index * 3 + 2];
			} else {
				argb = (static_cast<std::uint32_t>(p[3]) << 24) |
				       (static_cast<std::uint32_t>(p[0]) << 16) |
				       (static_cast<std::uint32_t>(p[1]) << 8) | p[2];
			}
			out.pixels[static_cast<std::size_t>(y) *
			               static_cast<std::size_t>(width) +
			           static_cast<std::size_t>(x)] = argb;
		}
	}
	return true;
}

/* Manifest entry -> HAL bytes -> decoded PNG, in one call. */
inline Status loadPng(const char* name, Image& out) {
	out = Image();
	Blob blob;
	const Status read = readAsset(name, blob);
	if (read != Status::Ok) return read;
	if (!pngDecode(blob.bytes.data(), blob.bytes.size(), out)) {
		warnOnce(name, "PNG asset could not be decoded (unsupported or "
		               "corrupt) - the caller gets a null bitmap");
		return Status::DecodeError;
	}
	return Status::Ok;
}

}  // namespace asset
}  // namespace hal
}  // namespace spd

#endif /* SPD_HAL_ASSET_IO_H */
