// SPD C++17 port -- com.watabou.utils.GameSettings (SPN v4.0.3)
//
// Faithful port of
//   SPD-classes/src/main/java/com/watabou/utils/GameSettings.java
//
// WHAT THIS IS: the typed front end over libGDX's Preferences store. Every
// setting in the game goes through these static get/put helpers; the subclasses
// (SPDSettings) only name keys and defaults.
//
// PORT NOTES
//   * libGDX Preferences is backed by a platform file (settings.xml). There is
//     no Preferences type in the C++ port, so this class owns an in-memory
//     store of the SAME shape as the XML file: every value is a String, and
//     the typed getters parse it exactly like XmlPreferences does
//     (Integer.parseInt / Long.parseLong / Boolean.parseBoolean). A later wave
//     can bind the store to a file under hal_files_root() without touching any
//     caller: only load/save would be added here.
//   * Java catches the parse exception, reports it and writes the default back.
//     With exceptions disabled the parsers here detect the bad value and do the
//     same write-back (see getInt/getLong/getString), so the stored state ends
//     up identical to Java's.
//   * GameMath.gate is float-based in Java and this port keeps it, including
//     the precision loss at Integer.MIN_VALUE/MAX_VALUE -- matching Java is the
//     point.
//   * set(Preferences) has no C++ counterpart (no Preferences type); use the
//     put overloads, or clearAll() for tests.
#pragma once

#include <cstdint>
#include <map>
#include <type_traits>
#include <string>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class GameSettings {
public:
	// Java: public static final String DEFAULT_PREFS_FILE = "settings.xml";
	static constexpr const char* DEFAULT_PREFS_FILE = "settings.xml";

	// Java: public static boolean contains( String key )
	static bool contains(const std::string& key);

	// Java: getInt( String key, int defValue ) -- delegates to the 4-arg form
	// with Integer.MIN_VALUE..MAX_VALUE.
	static int getInt(const std::string& key, int defValue);
	// Java: getInt( String key, int defValue, int min, int max ). A stored
	// value outside [min,max] is gated and written back.
	static int getInt(const std::string& key, int defValue, int min, int max);

	// Java: getLong( String key, long defValue ) / (key, defValue, min, max).
	static int64_t getLong(const std::string& key, int64_t defValue);
	static int64_t getLong(const std::string& key, int64_t defValue,
	                       int64_t min, int64_t max);

	// Java: public static boolean getBoolean( String key, boolean defValue )
	static bool getBoolean(const std::string& key, bool defValue);

	// Java: getString( String key, String defValue ) -- maxLength MAX_VALUE.
	static std::string getString(const std::string& key,
	                             const std::string& defValue);
	// Java: getString( String key, String defValue, int maxLength ). An
	// over-long stored string is replaced by defValue and defValue returned.
	static std::string getString(const std::string& key,
	                             const std::string& defValue, int maxLength);

	// Java: the four put( String key, T value ) overloads. Each one stores the
	// value and (in Java) flushes the preferences file; the in-memory store has
	// nothing to flush.
	static void put(const std::string& key, int value);
	template <typename T,
	          typename std::enable_if<std::is_same<T, int32_t>::value &&
	                                      !std::is_same<int32_t, int>::value,
	                                  int>::type = 0>
	static void put(const std::string& key, T value) {
		put(key, static_cast<int>(value));
	}
	static void put(const std::string& key, int64_t value);
	static void put(const std::string& key, bool value);
	static void put(const std::string& key, const std::string& value);

	// Port-only: drop every stored value (tests, and a future "reset options").
	static void clearAll();

	// Loads preferences from `file` (under hal_files_root()) and enables
	// auto-flush on subsequent put() calls. Safe if the file does not exist yet.
	static void load(const char* file = DEFAULT_PREFS_FILE);
	// Flushes the current in-memory map to the configured preferences file.
	static void save();
	// Enables/disables auto-flush on put() (defaults to false so headless unit
	// tests never touch the filesystem unless they explicitly opt in).
	static void setPersistenceEnabled(bool enabled);

private:
	// Java: private static Preferences get(). The store is process-wide.
	static std::map<std::string, std::string>& store();

	// String-backed parse helpers matching libGDX XmlPreferences. Return false
	// where Java's Integer.parseInt/Long.parseLong throw (caught by
	// GameSettings, which then writes the default back).
	static bool tryParseInt(const std::string& text, int& out);
	static bool tryParseLong(const std::string& text, int64_t& out);
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
