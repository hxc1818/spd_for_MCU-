/* rp2350 HAL backend - the Files group.
 * Copyright (C) 2026 the spd_mcu authors. GPLv3+ (same as Shattered Pixel Dungeon).
 *
 * The RP2350 has no filesystem of its own. This backend serves hal.h's path API
 * from a bounded RAM filesystem with the exact same semantics as pc_sdl2
 * (relative paths under one writable root, absolute paths passed through,
 * either slash accepted, whole-file + chunked access, directory helpers).
 *
 * STORAGE SEAM: an SD-card/FatFS driver plugs in behind these entry points
 * later; until it does, persistent_root() returns null and hal_files_root()
 * reports the RAM root. The fallback is loud once at init - a save written here
 * does NOT survive a reboot, which must never be discovered silently.
 *
 * No exceptions, no RTTI, no stdio: fixed tables plus malloc/realloc. The
 * allocations are a documented PICO-13 exception: file I/O only (open/close/
 * write), never a per-frame or per-sample path. See pico_hal.h for the sites,
 * their bytes and lifetimes.
 */
#include "hal/rp2350/pico_hal.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "hal/rp2350/board_pins.h"

namespace {

const int kMaxFiles = 32;
const int kMaxDirs = 24;
const int kPathCap = 192;

struct RamFile {
	int used;
	char path[kPathCap];
	uint8_t* data;
	int32_t size;
	int32_t cap;
};

RamFile g_files[kMaxFiles];
char g_dirs[kMaxDirs][kPathCap];
int g_dir_count = 0;

/* Writable root of the RAM filesystem. Relative HAL paths resolve under it. */
char g_root[kPathCap] = "spd_mcu";
int g_init = 0;

/* Normalise one path into `out`:
 *   - backslashes become forward slashes, repeated slashes collapse
 *   - "." components vanish, ".." pops one component
 *   - a trailing slash is dropped (except for "/")
 * Relative paths are prefixed with the writable root. */
bool canonical(const char* path, char* out, size_t cap) {
	/* Empty is invalid: path[1] below would read past the NUL. */
	if (path == nullptr || path[0] == '\0' || out == nullptr || cap == 0) {
		return false;
	}

	char tmp[kPathCap * 2];
	size_t n = 0;
	bool absolute = (path[0] == '/' || path[0] == '\\');
	size_t start = 0;

	if (absolute) {
		tmp[n++] = '/';
	} else if (path[1] == ':') {
		/* "X:..." is absolute per hal.h; keep the drive text verbatim. */
		absolute = true;
		tmp[n++] = path[0];
		tmp[n++] = ':';
		start = 2;
	} else {
		n = std::strlen(g_root);
		if (n >= sizeof(tmp)) return false;
		std::memcpy(tmp, g_root, n);
	}
	for (const char* c = path + start; *c != '\0'; ++c) {
		char ch = (*c == '\\') ? '/' : *c;
		if (ch == '/') {
			if (n == 0 || tmp[n - 1] == '/') continue;  /* collapse */
			tmp[n++] = '/';
		} else {
			if (n + 1 >= sizeof(tmp)) return false;
			tmp[n++] = ch;
		}
	}
	if (n == 0) {
		if (cap < 2) return false;
		std::strcpy(out, "/");
		return true;
	}
	if (tmp[n - 1] == '/' && n > 1) --n;
	tmp[n] = '\0';

	/* Resolve "." and ".." components in place. */
	char resolved[kPathCap * 2];
	size_t r = 0;
	size_t i = 0;
	if (tmp[0] == '/') {
		resolved[r++] = '/';
		i = 1;
	}
	while (i < n) {
		size_t end = i;
		while (end < n && tmp[end] != '/') ++end;
		const size_t partLen = end - i;
		if (partLen == 0 || (partLen == 1 && tmp[i] == '.')) {
			/* skip */
		} else if (partLen == 2 && tmp[i] == '.' && tmp[i + 1] == '.') {
			while (r > 0 && resolved[r - 1] != '/') --r;
			if (r > 0) --r;  /* drop the separator too */
		} else {
			if (r > 0 && resolved[r - 1] != '/') resolved[r++] = '/';
			if (r + partLen >= sizeof(resolved)) return false;
			std::memcpy(resolved + r, tmp + i, partLen);
			r += partLen;
		}
		i = end + 1;
	}
	if (r == 0) resolved[r++] = '/';
	resolved[r] = '\0';

	if (r + 1 > cap) return false;
	std::memcpy(out, resolved, r + 1);
	return true;
}

int find_file(const char* canon) {
	for (int i = 0; i < kMaxFiles; ++i) {
		if (g_files[i].used && std::strcmp(g_files[i].path, canon) == 0) {
			return i;
		}
	}
	return -1;
}

int find_dir(const char* canon) {
	for (int i = 0; i < g_dir_count; ++i) {
		if (std::strcmp(g_dirs[i], canon) == 0) return i;
	}
	return -1;
}

bool has_children(const char* canon) {
	const size_t len = std::strlen(canon);
	for (int i = 0; i < kMaxFiles; ++i) {
		if (!g_files[i].used) continue;
		if (std::strncmp(g_files[i].path, canon, len) == 0 &&
		    g_files[i].path[len] == '/') {
			return true;
		}
	}
	for (int i = 0; i < g_dir_count; ++i) {
		if (std::strncmp(g_dirs[i], canon, len) == 0 &&
		    g_dirs[i][len] == '/') {
			return true;
		}
	}
	return false;
}

bool path_taken(const char* canon) {
	return find_file(canon) >= 0 || find_dir(canon) >= 0 || has_children(canon);
}

RamFile* ensure_file(const char* canon) {
	int index = find_file(canon);
	if (index >= 0) return &g_files[index];
	for (int i = 0; i < kMaxFiles; ++i) {
		if (!g_files[i].used) {
			std::memset(&g_files[i], 0, sizeof(g_files[i]));
			g_files[i].used = 1;
			std::strncpy(g_files[i].path, canon, kPathCap - 1);
			return &g_files[i];
		}
	}
	return nullptr;
}

/* Grow one file's data geometrically (256 B, then doubling). PICO-13
 * exception: file I/O only, lifetime = the file slot until remove/shutdown,
 * freed by drop_file(). No aggregate cap - callers size the content. */
bool reserve(RamFile* file, int32_t want) {
	if (want <= file->cap) return true;
	int32_t next = (file->cap > 0) ? file->cap : 256;
	while (next < want) next *= 2;
	uint8_t* grown = (uint8_t*)std::realloc(file->data, (size_t)next);
	if (grown == nullptr) return false;
	file->data = grown;
	file->cap = next;
	return true;
}

void drop_file(int index) {
	if (index < 0) return;
	std::free(g_files[index].data);
	std::memset(&g_files[index], 0, sizeof(g_files[index]));
}

}  /* namespace */

struct HalFile {
	RamFile* file;
	int32_t pos;
	int writable;
	int append;
};

const char* spd::pico::persistent_root(void) {
	/* No SD/FatFS driver yet: the RAM root is not persistent. */
	return nullptr;
}

int hal_files_init(void) {
	if (g_init) return HAL_OK;
	g_init = 1;
	/* The writable root always exists after init (hal.h). */
	if (find_dir(g_root) < 0 && g_dir_count < kMaxDirs) {
		std::strncpy(g_dirs[g_dir_count], g_root, kPathCap - 1);
		g_dirs[g_dir_count][kPathCap - 1] = '\0';
		++g_dir_count;
	}
	if (!SPD_BOARD_SD_WIRED) {
		std::fprintf(stderr,
		             "[rp2350] SD pins are unassigned in the board pin map - "
		             "storage is RAM-backed (no SD/FatFS driver yet): "
		             "saves do not survive a reboot\n");
	} else {
		std::fprintf(stderr,
		             "[rp2350] SD pins are assigned but no SD/FatFS driver is "
		             "linked yet - storage is RAM-backed: "
		             "saves do not survive a reboot\n");
	}
	return HAL_OK;
}

void hal_files_shutdown(void) {
	for (int i = 0; i < kMaxFiles; ++i) drop_file(i);
	g_dir_count = 0;
	g_init = 0;
}

const char* hal_files_root(void) {
	return g_root;
}

int hal_files_exists(const char* path) {
	char canon[kPathCap];
	if (!canonical(path, canon, sizeof(canon))) return 0;
	return path_taken(canon) ? 1 : 0;
}

int32_t hal_files_size(const char* path) {
	char canon[kPathCap];
	if (!canonical(path, canon, sizeof(canon))) return HAL_ERR_INVAL;
	const int index = find_file(canon);
	if (index < 0) return HAL_ERR_NOENT;
	return g_files[index].size;
}

int32_t hal_files_read(const char* path, void* buf, int32_t cap) {
	if (buf == nullptr || cap < 0) return HAL_ERR_INVAL;
	char canon[kPathCap];
	if (!canonical(path, canon, sizeof(canon))) return HAL_ERR_INVAL;
	const int index = find_file(canon);
	if (index < 0) return HAL_ERR_NOENT;
	const RamFile& file = g_files[index];
	const int32_t n = (file.size < cap) ? file.size : cap;
	if (n > 0) std::memcpy(buf, file.data, (size_t)n);
	return n;
}

int32_t hal_files_write(const char* path, const void* buf, int32_t len) {
	if ((buf == nullptr && len > 0) || len < 0) return HAL_ERR_INVAL;
	char canon[kPathCap];
	if (!canonical(path, canon, sizeof(canon))) return HAL_ERR_INVAL;
	RamFile* file = ensure_file(canon);
	if (file == nullptr) return HAL_ERR_NOSPACE;
	if (!reserve(file, len)) return HAL_ERR_NOMEM;
	if (len > 0) std::memcpy(file->data, buf, (size_t)len);
	file->size = len;
	return len;
}

HalFile* hal_files_open(const char* path, const char* mode) {
	if (path == nullptr || mode == nullptr || mode[0] == '\0') return nullptr;
	char canon[kPathCap];
	if (!canonical(path, canon, sizeof(canon))) return nullptr;

	const bool read = std::strchr(mode, 'r') != nullptr;
	const bool write = std::strchr(mode, 'w') != nullptr ||
	                   std::strchr(mode, 'a') != nullptr ||
	                   std::strchr(mode, '+') != nullptr;
	int index = find_file(canon);
	if (read && index < 0) return nullptr;
	if (std::strchr(mode, 'w') != nullptr) {
		if (index < 0) {
			RamFile* created = ensure_file(canon);
			if (created == nullptr) return nullptr;
			index = (int)(created - g_files);
		}
		g_files[index].size = 0;
	}
	if (index < 0) {
		RamFile* created = ensure_file(canon);
		if (created == nullptr) return nullptr;
		index = (int)(created - g_files);
	}
	/* PICO-13 exception: 16 B on the 32-bit target, one per open handle,
	 * lifetime open..hal_files_close(). File I/O only. */
	HalFile* handle = (HalFile*)std::malloc(sizeof(HalFile));
	if (handle == nullptr) return nullptr;
	handle->file = &g_files[index];
	handle->writable = write ? 1 : 0;
	handle->append = std::strchr(mode, 'a') != nullptr ? 1 : 0;
	handle->pos = handle->append ? handle->file->size : 0;
	return handle;
}

int32_t hal_files_read_at(HalFile* f, void* buf, int32_t len) {
	if (f == nullptr || buf == nullptr || len < 0) return HAL_ERR_INVAL;
	const RamFile* file = f->file;
	if (f->pos >= file->size) return 0;
	int32_t n = file->size - f->pos;
	if (n > len) n = len;
	std::memcpy(buf, file->data + f->pos, (size_t)n);
	f->pos += n;
	return n;
}

int32_t hal_files_write_at(HalFile* f, const void* buf, int32_t len) {
	if (f == nullptr || (buf == nullptr && len > 0) || len < 0) {
		return HAL_ERR_INVAL;
	}
	if (!f->writable) return HAL_ERR_IO;
	if (len > 0x7fffffff - f->pos) return HAL_ERR_INVAL;
	const int32_t end = f->pos + len;
	if (!reserve(f->file, end)) return HAL_ERR_NOMEM;
	if (len > 0) std::memcpy(f->file->data + f->pos, buf, (size_t)len);
	f->pos = end;
	if (end > f->file->size) f->file->size = end;
	return len;
}

int64_t hal_files_seek(HalFile* f, int64_t offset, int whence) {
	if (f == nullptr) return HAL_ERR_INVAL;
	int64_t base = 0;
	if (whence == 1) base = f->pos;
	else if (whence == 2) base = f->file->size;
	const int64_t target = base + offset;
	if (target < 0 || target > 0x7fffffffLL) return HAL_ERR_INVAL;
	f->pos = (int32_t)target;
	return target;
}

int64_t hal_files_tell(HalFile* f) {
	if (f == nullptr) return HAL_ERR_INVAL;
	return f->pos;
}

int hal_files_flush(HalFile* f) {
	return (f == nullptr) ? HAL_ERR_INVAL : HAL_OK;  /* RAM: nothing to sync */
}

int hal_files_close(HalFile* f) {
	if (f == nullptr) return HAL_OK;
	std::free(f);
	return HAL_OK;
}

int hal_files_mkdir(const char* path) {
	char canon[kPathCap];
	if (!canonical(path, canon, sizeof(canon))) return HAL_ERR_INVAL;
	if (path_taken(canon)) return HAL_ERR_EXISTS;
	if (g_dir_count >= kMaxDirs) return HAL_ERR_NOSPACE;
	std::strncpy(g_dirs[g_dir_count], canon, kPathCap - 1);
	g_dirs[g_dir_count][kPathCap - 1] = '\0';
	++g_dir_count;
	return HAL_OK;
}

int hal_files_mkdirs(const char* path) {
	char canon[kPathCap];
	if (!canonical(path, canon, sizeof(canon))) return HAL_ERR_INVAL;
	/* Every prefix of a canonical path is a directory. */
	for (size_t i = 1; i <= std::strlen(canon); ++i) {
		if (canon[i] != '/' && canon[i] != '\0') continue;
		char prefix[kPathCap];
		std::memcpy(prefix, canon, i);
		prefix[i] = '\0';
		if (!path_taken(prefix) && g_dir_count < kMaxDirs) {
			std::strncpy(g_dirs[g_dir_count], prefix, kPathCap - 1);
			g_dirs[g_dir_count][kPathCap - 1] = '\0';
			++g_dir_count;
		}
	}
	return HAL_OK;
}

int hal_files_remove(const char* path) {
	char canon[kPathCap];
	if (!canonical(path, canon, sizeof(canon))) return HAL_ERR_INVAL;
	const int index = find_file(canon);
	if (index < 0) return HAL_ERR_NOENT;
	drop_file(index);
	return HAL_OK;
}

int hal_files_rmdir(const char* path) {
	char canon[kPathCap];
	if (!canonical(path, canon, sizeof(canon))) return HAL_ERR_INVAL;
	const int index = find_dir(canon);
	if (index < 0) return HAL_ERR_NOENT;
	if (has_children(canon)) return HAL_ERR_IO;  /* must be empty */
	for (int i = index; i < g_dir_count - 1; ++i) {
		std::memcpy(g_dirs[i], g_dirs[i + 1], kPathCap);
	}
	--g_dir_count;
	return HAL_OK;
}

int hal_files_rename(const char* from, const char* to) {
	char a[kPathCap];
	char b[kPathCap];
	if (!canonical(from, a, sizeof(a)) || !canonical(to, b, sizeof(b))) {
		return HAL_ERR_INVAL;
	}
	const int index = find_file(a);
	if (index < 0) return HAL_ERR_NOENT;
	if (path_taken(b)) return HAL_ERR_EXISTS;
	std::strncpy(g_files[index].path, b, kPathCap - 1);
	g_files[index].path[kPathCap - 1] = '\0';
	return HAL_OK;
}

int hal_files_list(const char* dir, HalDirVisitor visit, void* user) {
	if (visit == nullptr) return HAL_ERR_INVAL;
	char canon[kPathCap];
	if (!canonical(dir, canon, sizeof(canon))) return HAL_ERR_INVAL;
	if (!path_taken(canon)) return HAL_ERR_NOENT;

	const size_t len = std::strlen(canon);
	/* strip a trailing separator so "<dir>/child" testing is uniform */
	if (len > 1 && canon[len - 1] == '/') canon[len - 1] = '\0';
	const size_t baseLen = std::strlen(canon);
	const bool root = (baseLen == 1 && canon[0] == '/');
	const size_t prefixLen = root ? 1 : baseLen + 1;

	/* Files directly under the directory (same rule as pc_sdl2's list:
	 * immediate children only, no recursion). */
	for (int i = 0; i < kMaxFiles; ++i) {
		if (!g_files[i].used) continue;
		if (std::strncmp(g_files[i].path, canon, baseLen) != 0) continue;
		if (!root && g_files[i].path[baseLen] != '/') continue;
		const char* rest = g_files[i].path + prefixLen;
		if (rest[0] == '\0' || std::strchr(rest, '/') != nullptr) continue;
		HalDirEntry entry;
		std::memset(&entry, 0, sizeof(entry));
		std::strncpy(entry.name, rest, sizeof(entry.name) - 1);
		entry.is_dir = 0;
		entry.size = (uint32_t)g_files[i].size;
		if (visit(user, &entry) != 0) return HAL_OK;
	}
	/* Immediate subdirectories. Writing a file never creates its parents in
	 * this backend (fopen semantics in pc_sdl2 are the same), so the explicit
	 * directory table is the complete answer. */
	for (int i = 0; i < g_dir_count; ++i) {
		if (std::strncmp(g_dirs[i], canon, baseLen) != 0) continue;
		if (!root && g_dirs[i][baseLen] != '/') continue;
		const char* rest = g_dirs[i] + prefixLen;
		if (rest[0] == '\0' || std::strchr(rest, '/') != nullptr) continue;
		HalDirEntry entry;
		std::memset(&entry, 0, sizeof(entry));
		std::strncpy(entry.name, rest, sizeof(entry.name) - 1);
		entry.is_dir = 1;
		if (visit(user, &entry) != 0) return HAL_OK;
	}
	return HAL_OK;
}
