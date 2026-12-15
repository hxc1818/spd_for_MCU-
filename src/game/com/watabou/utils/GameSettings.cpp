// SPD C++17 port -- com.watabou.utils.GameSettings. See GameSettings.h.
#include "game/com/watabou/utils/GameSettings.h"

#include <cerrno>
#include <cstdlib>

#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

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
}

void GameSettings::put(const std::string& key, int64_t value) {
	store()[key] = std::to_string(value);
}

void GameSettings::put(const std::string& key, bool value) {
	store()[key] = value ? "true" : "false";
}

void GameSettings::put(const std::string& key, const std::string& value) {
	store()[key] = value;
}

void GameSettings::clearAll() {
	store().clear();
}

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
