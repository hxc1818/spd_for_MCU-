/* pc_sdl2 backend — the Files group of hal.h.
 *
 * Path model (see hal.h):
 *   - Relative paths resolve under a single writable root, so save files land
 *     somewhere predictable and never next to the executable (which may be
 *     read-only, e.g. /usr/bin).
 *   - EXCEPTION for asset reads: a relative path under "assets/" is first
 *     looked up against the process working directory, then under the
 *     writable root. A repo checkout keeps its art in ./assets/generated and a
 *     plain spd_pc.exe run from the repo root must see it; an installed build
 *     has no ./assets, so it falls through to the writable root. Writes never
 *     use the working-directory branch, so saves cannot leak into a checkout.
 *   - Absolute paths ('/...' or 'X:...') are passed through untouched, which is
 *     what the asset bake tools and the tests need.
 *   - Either slash is accepted on input; both are normalised to '/' before
 *     hitting the host API.
 *
 * Portability is C stdio + a thin dirent/Win32 list. No SDL, no exceptions.
 */
#include "hal/hal.h"
#include "hal/pc_sdl2/hal_pc_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#ifdef _WIN32
#  include <direct.h>
#  include <windows.h>
#else
#  include <dirent.h>
#  include <unistd.h>
#endif

long hal_pc_bytes_written = 0;

namespace {

const char* kAppDirName = "spd_mcu";

char g_root[1024];
int  g_init = 0;

bool is_absolute(const char* p) {
	if (!p || !*p) return false;
	if (p[0] == '/' || p[0] == '\\') return true;
	if (p[1] == ':') {
		char c = p[0];
		if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) return true;
	}
	return false;
}

/* Copy `src` into `dst`, turning '\\' into '/'. Returns false if it would not
 * fit (callers treat that as HAL_ERR_INVAL rather than truncating silently). */
bool copy_slashed(char* dst, size_t cap, const char* src) {
	if (!src) return false;
	size_t i = 0;
	for (; src[i]; ++i) {
		if (i + 1 >= cap) return false;
		dst[i] = (src[i] == '\\') ? '/' : src[i];
	}
	dst[i] = 0;
	return true;
}

/* Resolve a HAL path into a host path under the writable root. */
bool resolve(const char* path, char* out, size_t cap) {
	if (!path || !*path) return false;
	if (is_absolute(path)) return copy_slashed(out, cap, path);
	int n = snprintf(out, cap, "%s/%s", g_root, path);
	if (n < 0 || (size_t)n >= cap) return false;
	for (char* c = out; *c; ++c) {
		if (*c == '\\') *c = '/';
	}
	return true;
}

/* True for "assets/..." (ASCII case-insensitive): the asset staging tree. */
bool is_asset_path(const char* path) {
	static const char kPrefix[] = "assets/";
	if (!path) return false;
	for (size_t i = 0; kPrefix[i]; ++i) {
		char c = path[i];
		if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
		if (c != kPrefix[i]) return false;
	}
	return true;
}

/* Resolve a path for READING. Relative asset paths prefer the working
 * directory (the repo layout: ./assets/generated) and fall back to the
 * writable root (the installed layout). Everything else, and every write,
 * uses resolve().
 *
 * The working-directory branch returns the path unchanged: the host API
 * resolves a relative path against the process cwd, so no getcwd() (and no
 * platform-specific header) is needed. It is only taken when the entry really
 * exists there, so a checkout without staged art still falls through. */
bool resolve_read(const char* path, char* out, size_t cap) {
	if (path && !is_absolute(path) && is_asset_path(path)) {
		char host[1536];
		if (copy_slashed(host, sizeof(host), path)) {
			struct stat st;
			if (stat(host, &st) == 0) {
				size_t n = strlen(host);
				if (n < cap) {
					memcpy(out, host, n + 1);
					return true;
				}
			}
		}
	}
	return resolve(path, out, cap);
}

/* fopen() with the read/write split above: "r" without "+" is a read. */
FILE* open_host(const char* path, const char* mode) {
	char hp[1536];
	const bool readMode = mode != nullptr && mode[0] == 'r' &&
	                      strchr(mode, '+') == nullptr;
	const bool ok = readMode ? resolve_read(path, hp, sizeof(hp))
	                         : resolve(path, hp, sizeof(hp));
	if (!ok) return NULL;
	return fopen(hp, mode);
}

int mkdir_one(const char* host) {
#ifdef _WIN32
	return _mkdir(host) == 0 ? HAL_OK : HAL_ERR_IO;
#else
	return mkdir(host, 0755) == 0 ? HAL_OK : HAL_ERR_IO;
#endif
}

/* Recursively create every component of an absolute host path. */
void mkdirs_host(const char* host) {
	char buf[1536];
	if (!copy_slashed(buf, sizeof(buf), host)) return;
	for (char* c = buf + 1; *c; ++c) {
		if (*c == '/') {
			*c = 0;
			mkdir_one(buf);
			*c = '/';
		}
	}
	mkdir_one(buf);
}

/* Create the root once, creating parents as needed. */
void ensure_root(void) {
	if (g_root[0]) return;

#ifdef _WIN32
	const char* appdata = getenv("APPDATA");
	if (appdata && *appdata) {
		snprintf(g_root, sizeof(g_root), "%s/%s", appdata, kAppDirName);
	} else {
		const char* home = getenv("USERPROFILE");
		if (home && *home) {
			snprintf(g_root, sizeof(g_root), "%s/%s", home, kAppDirName);
		} else {
			snprintf(g_root, sizeof(g_root), "%s", kAppDirName);
		}
	}
#else
	const char* xdg = getenv("XDG_DATA_HOME");
	const char* home = getenv("HOME");
	if (xdg && *xdg) {
		snprintf(g_root, sizeof(g_root), "%s/%s", xdg, kAppDirName);
	} else if (home && *home) {
		snprintf(g_root, sizeof(g_root), "%s/.local/share/%s", home, kAppDirName);
	} else {
		snprintf(g_root, sizeof(g_root), "/tmp/%s", kAppDirName);
	}
#endif
	/* Normalise separators that snprintf may have picked up from the env. */
	for (char* c = g_root; *c; ++c) {
		if (*c == '\\') *c = '/';
	}
	mkdirs_host(g_root);
}

} /* namespace */

const char* hal_pc_files_root(void) {
	ensure_root();
	return g_root;
}

int hal_files_init(void) {
	ensure_root();
	g_init = 1;
	return HAL_OK;
}

void hal_files_shutdown(void) { g_init = 0; }

const char* hal_files_root(void) { return hal_pc_files_root(); }

int hal_files_exists(const char* path) {
	char hp[1536];
	if (!resolve_read(path, hp, sizeof(hp))) return 0;
	struct stat st;
	if (stat(hp, &st) == 0) return 1;
	return 0;
}

int32_t hal_files_size(const char* path) {
	char hp[1536];
	if (!resolve_read(path, hp, sizeof(hp))) return HAL_ERR_INVAL;
	struct stat st;
	if (stat(hp, &st) != 0) return HAL_ERR_NOENT;
	if (st.st_size > 0x7fffffffLL) return HAL_ERR_INVAL;
	return (int32_t)st.st_size;
}

int32_t hal_files_read(const char* path, void* buf, int32_t cap) {
	if (!buf || cap < 0) return HAL_ERR_INVAL;
	FILE* f = open_host(path, "rb");
	if (!f) return HAL_ERR_NOENT;
	size_t got = fread(buf, 1, (size_t)cap, f);
	int bad = ferror(f);
	fclose(f);
	if (bad) return HAL_ERR_IO;
	return (int32_t)got;
}

int32_t hal_files_write(const char* path, const void* buf, int32_t len) {
	if (!buf || len < 0) return HAL_ERR_INVAL;
	FILE* f = open_host(path, "wb");
	if (!f) return HAL_ERR_IO;
	size_t put = fwrite(buf, 1, (size_t)len, f);
	int bad = ferror(f);
	fclose(f);
	if (bad || put != (size_t)len) return HAL_ERR_IO;
	hal_pc_bytes_written += (long)put;
	return (int32_t)put;
}

struct HalFile {
	FILE* fp;
};

HalFile* hal_files_open(const char* path, const char* mode) {
	if (!path || !mode || !*mode) return NULL;
	FILE* f = open_host(path, mode);
	if (!f) return NULL;
	HalFile* h = (HalFile*)malloc(sizeof(HalFile));
	if (!h) {
		fclose(f);
		return NULL;
	}
	h->fp = f;
	return h;
}

int32_t hal_files_read_at(HalFile* f, void* buf, int32_t len) {
	if (!f || !buf || len < 0) return HAL_ERR_INVAL;
	size_t got = fread(buf, 1, (size_t)len, f->fp);
	if (ferror(f->fp)) return HAL_ERR_IO;
	return (int32_t)got;
}

int32_t hal_files_write_at(HalFile* f, const void* buf, int32_t len) {
	if (!f || !buf || len < 0) return HAL_ERR_INVAL;
	size_t put = fwrite(buf, 1, (size_t)len, f->fp);
	if (put != (size_t)len) return HAL_ERR_IO;
	hal_pc_bytes_written += (long)put;
	return (int32_t)put;
}

int64_t hal_files_seek(HalFile* f, int64_t offset, int whence) {
	if (!f) return HAL_ERR_INVAL;
	int w = 0;
	if (whence == 1) w = SEEK_CUR;
	else if (whence == 2) w = SEEK_END;
	else w = SEEK_SET;
	if (fseek(f->fp, (long)offset, w) != 0) return HAL_ERR_IO;
	return (int64_t)ftell(f->fp);
}

int64_t hal_files_tell(HalFile* f) {
	if (!f) return HAL_ERR_INVAL;
	return (int64_t)ftell(f->fp);
}

int hal_files_flush(HalFile* f) {
	if (!f) return HAL_ERR_INVAL;
	return fflush(f->fp) == 0 ? HAL_OK : HAL_ERR_IO;
}

int hal_files_close(HalFile* f) {
	if (!f) return HAL_OK;
	int rc = fclose(f->fp);
	free(f);
	return rc == 0 ? HAL_OK : HAL_ERR_IO;
}

int hal_files_mkdir(const char* path) {
	char hp[1536];
	if (!resolve(path, hp, sizeof(hp))) return HAL_ERR_INVAL;
	if (hal_files_exists(path)) return HAL_ERR_EXISTS;
	/* Make the parent first so a nested path still works; this is the one
	 * place where "one level" in the header is a lie, deliberately. */
	char parent[1536];
	if (!copy_slashed(parent, sizeof(parent), hp)) return HAL_ERR_INVAL;
	char* slash = strrchr(parent, '/');
	if (slash && slash != parent) {
		*slash = 0;
		mkdir_one(parent);
	}
	return mkdir_one(hp);
}

int hal_files_mkdirs(const char* path) {
	char hp[1536];
	if (!resolve(path, hp, sizeof(hp))) return HAL_ERR_INVAL;
	mkdirs_host(hp);
	return HAL_OK;
}

int hal_files_remove(const char* path) {
	char hp[1536];
	if (!resolve(path, hp, sizeof(hp))) return HAL_ERR_INVAL;
	if (!hal_files_exists(path)) return HAL_ERR_NOENT;
	return remove(hp) == 0 ? HAL_OK : HAL_ERR_IO;
}

int hal_files_rmdir(const char* path) {
	char hp[1536];
	if (!resolve(path, hp, sizeof(hp))) return HAL_ERR_INVAL;
#ifdef _WIN32
	return _rmdir(hp) == 0 ? HAL_OK : HAL_ERR_IO;
#else
	return rmdir(hp) == 0 ? HAL_OK : HAL_ERR_IO;
#endif
}

int hal_files_rename(const char* from, const char* to) {
	char a[1536], b[1536];
	if (!resolve(from, a, sizeof(a))) return HAL_ERR_INVAL;
	if (!resolve(to, b, sizeof(b))) return HAL_ERR_INVAL;
	/* rename() across filesystems fails; fall back to copy+unlink. */
	if (rename(a, b) == 0) return HAL_OK;

	int32_t n = hal_files_size(from);
	if (n < 0) return HAL_ERR_IO;
	char* buf = (char*)malloc((size_t)n ? (size_t)n : 1);
	if (!buf) return HAL_ERR_NOMEM;
	int32_t got = hal_files_read(from, buf, n);
	int rc = HAL_ERR_IO;
	if (got == n && hal_files_write(to, buf, n) == n) {
		hal_files_remove(from);
		rc = HAL_OK;
	}
	free(buf);
	return rc;
}

int hal_files_list(const char* dir, HalDirVisitor visit, void* user) {
	if (!visit) return HAL_ERR_INVAL;
	char hp[1536];
	if (!resolve_read(dir, hp, sizeof(hp))) return HAL_ERR_INVAL;

#ifdef _WIN32
	char pattern[1600];
	snprintf(pattern, sizeof(pattern), "%s/*", hp);
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA(pattern, &fd);
	if (h == INVALID_HANDLE_VALUE) return HAL_ERR_NOENT;
	do {
		if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
		HalDirEntry e;
		memset(&e, 0, sizeof(e));
		size_t n = strlen(fd.cFileName);
		if (n >= sizeof(e.name)) n = sizeof(e.name) - 1;
		memcpy(e.name, fd.cFileName, n);
		e.is_dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? 1 : 0;
		e.size = (uint32_t)fd.nFileSizeLow;
		if (visit(user, &e) != 0) break;
	} while (FindNextFileA(h, &fd));
	FindClose(h);
	return HAL_OK;
#else
	DIR* d = opendir(hp);
	if (!d) return HAL_ERR_NOENT;
	struct dirent* de;
	while ((de = readdir(d)) != NULL) {
		if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
		HalDirEntry e;
		memset(&e, 0, sizeof(e));
		size_t n = strlen(de->d_name);
		if (n >= sizeof(e.name)) n = sizeof(e.name) - 1;
		memcpy(e.name, de->d_name, n);
		char child[1800];
		snprintf(child, sizeof(child), "%s/%s", hp, de->d_name);
		struct stat st;
		if (stat(child, &st) == 0) {
			e.is_dir = S_ISDIR(st.st_mode) ? 1 : 0;
			e.size = (uint32_t)st.st_size;
		}
		if (visit(user, &e) != 0) break;
	}
	closedir(d);
	return HAL_OK;
#endif
}
