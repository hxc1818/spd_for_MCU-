// SPD C++17 port -- com.watabou.utils.GameSettings. See GameSettings.h.
#include "game/com/watabou/utils/GameSettings.h"

#include <cerrno>
#include <cstdlib>
#include <string>

#include "hal/hal.h"
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

namespace {

bool& persistenceEnabled() {
	static bool enabled = false;
	return enabled;
}

std::string& prefsFile() {
	static std::string path = GameSettings::DEFAULT_PREFS_FILE;
	return path;
}

std::string escapeField(const std::string& s) {
	std::string out;
	out.reserve(s.size());
	for (char c : s) {
		switch (c) {
		case '\\': out += "\\\\"; break;
		case '\n': out += "\\n"; break;
		case '\r': out += "\\r"; break;
		case '=': out += "\\="; break;
		default: out.push_back(c); break;
		}
	}
	return out;
}

std::string unescapeField(const std::string& s) {
	std::string out;
	out.reserve(s.size());
	for (std::size_t i = 0; i < s.size(); ++i) {
		if (s[i] == '\\' && i + 1 < s.size()) {
			const char next = s[++i];
			switch (next) {
			case '\\': out.push_back('\\'); break;
			case 'n': out.push_back('\n'); break;
			case 'r': out.push_back('\r'); break;
			case '=': out.push_back('='); break;
			default: out.push_back(next); break;
			}
		} else {
			out.push_back(s[i]);
		}
	}
	return out;
}

}  // namespace

std::map<std::string, std::string>& GameSettings::store() {
	// Java: private static Preferences prefs; lazily initialised. One store for
	// the process, like the single preferences file.
	static std::map<std::string, std::string> values;
	return values;
}

bool GameSettings::contains(const std::string& key) {
	return store().find(key) != store().end();
}

bool GameSettings::tryParseInt(const std::string& text, int& out) {
	// Integer.parseInt: the WHOLE string must be a decimal int in range.
	if (text.empty()) return false;
	errno = 0;
	char* end = nullptr;
	const long parsed = std::strtol(text.c_str(), &end, 10);
	if (errno == ERANGE || end == text.c_str() || *end != '\0') return false;
	if (parsed < INT32_MIN || parsed > INT32_MAX) return false;
	out = static_cast<int>(parsed);
	return true;
}

bool GameSettings::tryParseLong(const std::string& text, int64_t& out) {
	if (text.empty()) return false;
	errno = 0;
	char* end = nullptr;
	const long long parsed = std::strtoll(text.c_str(), &end, 10);
	if (errno == ERANGE || end == text.c_str() || *end != '\0') return false;
	out = static_cast<int64_t>(parsed);
	return true;
}

int GameSettings::getInt(const std::string& key, int defValue) {
	return getInt(key, defValue, INT32_MIN, INT32_MAX);
}

int GameSettings::getInt(const std::string& key, int defValue, int minValue,
                         int maxValue) {
	const auto it = store().find(key);
	int i = defValue;
	if (it != store().end()) {
		if (!tryParseInt(it->second, i)) {
			// Java catch: report, put(key, defValue), return defValue -- no
			// clamp on this path.
			put(key, defValue);
			return defValue;
		}
	}
	if (i < minValue || i > maxValue) {
		// Java: int val = (int)GameMath.gate(min, i, max); put(key, val);
		const int val = static_cast<int>(
		    GameMath::gate(static_cast<float>(minValue), static_cast<float>(i),
		                   static_cast<float>(maxValue)));
		put(key, val);
		return val;
	}
	return i;
}

int64_t GameSettings::getLong(const std::string& key, int64_t defValue) {
	return getLong(key, defValue, INT64_MIN, INT64_MAX);
}

int64_t GameSettings::getLong(const std::string& key, int64_t defValue,
                              int64_t minValue, int64_t maxValue) {
	const auto it = store().find(key);
	int64_t i = defValue;
	if (it != store().end()) {
		if (!tryParseLong(it->second, i)) {
			put(key, defValue);
			return defValue;
		}
	}
	if (i < minValue || i > maxValue) {
		// Java keeps GameMath.gate's float precision here too.
		const int64_t val = static_cast<int64_t>(
		    GameMath::gate(static_cast<float>(minValue), static_cast<float>(i),
		                   static_cast<float>(maxValue)));
		put(key, val);
		return val;
	}
	return i;
}

bool GameSettings::getBoolean(const std::string& key, bool defValue) {
	const auto it = store().find(key);
	if (it == store().end()) return defValue;
	// Boolean.parseBoolean: true iff the text is "true", ignoring case.
	const std::string& text = it->second;
	if (text.size() == 4) {
		char lower[5];
		for (int i = 0; i < 4; ++i) {
			const char c = text[static_cast<std::size_t>(i)];
			lower[i] = (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
		}
		lower[4] = '\0';
		if (std::string(lower) == "true") return true;
	}
	return false;
}

std::string GameSettings::getString(const std::string& key,
                                    const std::string& defValue) {
	return getString(key, defValue, INT32_MAX);
}

std::string GameSettings::getString(const std::string& key,
                                    const std::string& defValue,
                                    int maxLength) {
	const auto it = store().find(key);
	const std::string s = it == store().end() ? defValue : it->second;
	if (static_cast<int>(s.size()) > maxLength) {
		put(key, defValue);
		return defValue;
	}
	return s;
}

void GameSettings::put(const std::string& key, int value) {
	// libGDX stores every preference as a string in settings.xml.
	store()[key] = std::to_string(value);
	if (persistenceEnabled()) save();
}

void GameSettings::put(const std::string& key, int64_t value) {
	store()[key] = std::to_string(value);
	if (persistenceEnabled()) save();
}

void GameSettings::put(const std::string& key, bool value) {
	store()[key] = value ? "true" : "false";
	if (persistenceEnabled()) save();
}

void GameSettings::put(const std::string& key, const std::string& value) {
	store()[key] = value;
	if (persistenceEnabled()) save();
}

void GameSettings::clearAll() {
	store().clear();
}

void GameSettings::setPersistenceEnabled(bool enabled) {
	persistenceEnabled() = enabled;
}

void GameSettings::save() {
	const std::string& path = prefsFile();
	if (path.empty()) return;
	std::string out;
	for (const auto& entry : store()) {
		out += escapeField(entry.first);
		out.push_back('=');
		out += escapeField(entry.second);
		out.push_back('\n');
	}
	(void)hal_files_write(path.c_str(), out.data(),
	                      static_cast<int32_t>(out.size()));
}

void GameSettings::load(const char* file) {
	prefsFile() = (file != nullptr && file[0] != '\0')
	                  ? std::string(file)
	                  : std::string(DEFAULT_PREFS_FILE);
	persistenceEnabled() = true;
	store().clear();

	const int32_t sz = hal_files_size(prefsFile().c_str());
	if (sz <= 0 || sz > 1024 * 1024) return;

	std::string buf(static_cast<std::size_t>(sz), '\0');
	const int32_t readBytes =
	    hal_files_read(prefsFile().c_str(), &buf[0], sz);
	if (readBytes <= 0) return;
	buf.resize(static_cast<std::size_t>(readBytes));

	std::size_t lineStart = 0;
	while (lineStart < buf.size()) {
		const std::size_t nl = buf.find('\n', lineStart);
		std::size_t lineEnd = (nl == std::string::npos) ? buf.size() : nl;
		if (lineEnd > lineStart && buf[lineEnd - 1] == '\r') {
			--lineEnd;
		}
		if (lineEnd > lineStart) {
			bool escaped = false;
			std::size_t sep = std::string::npos;
			for (std::size_t i = lineStart; i < lineEnd; ++i) {
				if (escaped) {
					escaped = false;
				} else if (buf[i] == '\\') {
					escaped = true;
				} else if (buf[i] == '=') {
					sep = i;
					break;
				}
			}
			if (sep != std::string::npos) {
				const std::string key =
				    unescapeField(buf.substr(lineStart, sep - lineStart));
				const std::string val =
				    unescapeField(buf.substr(sep + 1, lineEnd - (sep + 1)));
				store()[key] = val;
			}
		}
		if (nl == std::string::npos) break;
		lineStart = nl + 1;
	}
}

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
