// SPD C++17 port -- port of
//   com.shatteredpixel.shatteredpixeldungeon.messages.Messages
//
// WHAT THIS IS: the text layer. Every user-visible string in the game comes
// from here: a key is looked up in the nine baked message bundles (see
// MessagesData.h and tools/bake_messages.py), in Assets.Messages order, and
// the first bundle that has it wins -- exactly Java's getFromBundle scan.
//
// KEY NORMALIZATION (Messages.get): with a class, the key is
//     <class binary name minus "com.shatteredpixel.shatteredpixeldungeon.">
//     + "." + k
//   lower-cased with Locale.ENGLISH. If that misses, the SUPERCLASS is tried
//   recursively, then NO_TEXT_FOUND. Without a class the key is just k.
//   There is no reflection/RTTI in the port, so a "class" is an explicit
//   MessageClass {binary name, superclass link}; see below.
//
// LANGUAGE SEAM: Messages.java reads SPDSettings.language() once and keeps a
// Languages enum. The port keeps only what the text layer needs -- the
// language CODE -- behind a pluggable function pointer:
//     Messages::setLanguageFn(fn);   // fn returns "en", "ru", ...
//   Default is English. A code with no baked tables falls back to English at
//   lookup time (English is always baked first); titleCase still uses the
//   REAL code, because Java switches to sentence case for every non-English
//   language whether or not its bundle exists.
//
// DOCUMENTED DEVIATIONS (all deliberate, all in the shared-compat spirit):
//   * Lower/upper/capitalize are ASCII-only (java_string.h policy); Java maps
//     the full Unicode range for the locale.
//   * String.length()/substring count code points, not UTF-16 units.
//   * A format-string error is FATAL: Java's Messages.format catches
//     IllegalFormatException, logs and returns the raw format; the port has
//     -fno-exceptions and treats an uncaught Java exception as fatal
//     (compat.h policy). A malformed format string is a bug, not a path.
//   * decimalFormat() defaults to the English '.' separator; per-language
//     symbols belong to the Languages layer, which is not ported here (an
//     overload takes the separator explicitly).
#pragma once

#include "compat/java_format.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/MessagesData.h"

#include <initializer_list>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace messages {

// No RTTI: what Messages.get needs from a Java Class is its binary name and
// its superclass, nothing else. Nested classes use Java's binary spelling
// ("...scenes.InterlevelScene$Mode"), and the chain ends at a null
// superclass (Object has none).
struct MessageClass {
	const char* name;
	const MessageClass* superclass;
};

class Messages {
public:
	static constexpr const char* NO_TEXT_FOUND = "!!!NO TEXT FOUND!!!";

	// Returns the current language code; the seam is read on every call, so
	// a test (or a settings change) can switch languages at any time.
	using LanguageFn = const char* (*)();
	static void setLanguageFn(LanguageFn fn);  // nullptr restores English
	static LanguageFn languageFn();

	static String languageCode();

	// -- lookup ------------------------------------------------------------
	// Raw merged-bundle lookup for an already-normalized key (no class
	// prefix, no lower-casing): first bundle in Assets.Messages order wins.
	// Returns false when no bundle has the key (also when the only match has
	// libGDX's "???key???" miss-marker shape, exactly like getFromBundle).
	static bool lookup(const String& key, String* out);

	static String get(const String& key);
	static String get(const MessageClass* c, const String& key);

	template <class... A>
	static String get(const String& key, const A&... a) {
		std::initializer_list<FormatArg> il = {FormatArg(a)...};
		return getImpl(nullptr, key, il.begin(), il.size());
	}
	template <class... A>
	static String get(const MessageClass* c, const String& key,
					  const A&... a) {
		std::initializer_list<FormatArg> il = {FormatArg(a)...};
		return getImpl(c, key, il.begin(), il.size());
	}

	// -- java.lang.String.format subset (java_format.h) ---------------------
	template <class... A>
	static String format(const String& fmt, const A&... a) {
		std::initializer_list<FormatArg> il = {FormatArg(a)...};
		return formatArgs(fmt, il.begin(), il.size());
	}

	// -- string utilities ---------------------------------------------------
	static String capitalize(const String& str);
	static String titleCase(const String& str);
	static String upperCase(const String& str);
	static String lowerCase(const String& str);

	// -- java.text.DecimalFormat subset -------------------------------------
	static String decimalFormat(const String& format, double number);
	static String decimalFormat(const String& format, double number,
								jchar decimalSeparator);

private:
	static String getImpl(const MessageClass* c, const String& key,
						  const FormatArg* args, size_t count);
};

}  // namespace messages
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

