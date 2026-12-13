// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.messages.Messages
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/messages/
//   Messages.java (225 lines)
// for the headless buff/char batch. The ported surface is exactly what those
// classes call:
//
//   * get(key) / get(key, args...)          (:119-121)
//   * get(Bundlable, k) / get(Bundlable, k, args...)
//     (:123-125, via getClass().getName(); the port's Bundlable::javaClassName()
//     IS getClass().getName(), so the object form needs no extra machinery)
//   * decimalFormat("#.##", double)          (:180-185)
//   * NO_TEXT_FOUND                          (:52)
//
// NOT PORTED (documented, none has a ported call site):
//   * setup()/Languages/locale()/lang()     (:54-111) -- the I18NBundle file
//     list, language selection and Arabic-numerals hack all need libGDX file
//     access; replaced by the backend seam below.
//   * get(Class, k, ...)                     (:127) -- no ported call site holds
//     a Class object; every ported call goes through the key or object forms.
//   * capitalize/titleCase/upperCase/lowerCase (:187-224) -- the only consumer
//     in the ported set is Char::add's announce block (Char.java:1240), which
//     is itself a fatal stub behind the unported-sprite gate.
//   * the public format(String, Object...)   (:169-176) as a standalone entry
//     point: no ported call site formats without immediately passing the
//     result through get(); the engine itself is ported (see below).
//
// ===========================================================================
// SEAM: the translation bundles. Java holds nine libGDX I18NBundles
// (Messages.java:66-76) loaded from assets; getFromBundle (:151-161) walks
// them and sniffs libGDX's missing-key marker out of the result. A headless
// port has no assets, so the bundles collapse into one function pointer:
//
//   typedef spd::String (*GetFn)(const char* key);
//   Messages::setBackend(fn);        // nullptr restores the default
//
//   * the key handed to the backend is FULLY RESOLVED: the class part already
//     stripped of its "com.shatteredpixel.shatteredpixeldungeon." prefix,
//     '.' + local key appended, and ASCII-lowercased (exactly Java :128-135's
//     `key.toLowerCase(Locale.ENGLISH)`, which java_string.h's toLowerCase
//     reproduces for the ASCII these keys are made of);
//   * the backend returns the translation, or an EMPTY string for "not in
//     any bundle" (Java's getFromBundle returns null there);
//   * a missing key yields NO_TEXT_FOUND, never an empty string, so callers
//     can distinguish "missing" from "translated to empty" only if the
//     backend wants them to. A translation that is genuinely the empty
//     string is therefore indistinguishable from missing here -- an
//     observable difference from Java (:156-158 keeps it), but one no real
//     translation exercises, and it is documented rather than papered over.
//
// DEFAULT backend: returns the KEY unchanged. This models "no translations
// are wired": it is never empty, so with the default installed no lookup can
// ever miss (and the fallback below stays dormant), and the getters remain
// usable headless -- Buff::name() on the default backend is
// "actors.buffs.TestBuff.name" rather than "!!!NO TEXT FOUND!!!", which is
// exactly what a deterministic test wants.
//
// ===========================================================================
// SUPERCLASS WALK -- NOT PORTED (documented divergence, Java :140-148).
//   On a miss, Java retries the lookup with c.getSuperclass() and only
//   returns NO_TEXT_FOUND when the class hierarchy is exhausted, so
//   FlavourBuff-descendants inherit "buffs.flavourbuff.desc" when their own
//   class has no entry. The port has no class metadata to walk (the registry
//   is keyed by name and carries no inheritance graph), so a miss returns
//   NO_TEXT_FOUND directly. With the DEFAULT backend this path is
//   unreachable (the default never misses); it becomes live the day a real
//   translations backend is installed, at which point the walker should be
//   added here.
//
// ===========================================================================
// ARGS FORMATTING. Java's get-with-args path (:137) is
//   String.format(locale(), value, args)
// The port's compat layer declares that engine (compat/java_format.h:
// FormatArg + String::format) but its implementation TU has not landed in
// this tree yet -- calling it today would not link. Messages.cpp therefore
// carries a private engine with the same argument model (FormatArg) and a
// Java-parity subset for the conversions the game's message properties
// actually contain (grepped over core/src/main/assets/messages/**):
//   %s x6231, %d x3818, %,d x192, %.Nf x24, plus literal %% and the
//   "%n$s" positional form some translations use to reorder words.
// Behavior notes, each pinned to Java:
//   * the catchable IllegalFormatException family (unknown conversion,
//     missing argument, trailing '%', conversion/type mismatch) is what Java's
//     Messages.format CATCHES (:170-175) -- the port reproduces the
//     observable behaviour with spd::javaLog (report, carry on) and returns
//     the format string unformatted, exactly like Java;
//   * %f and friends are a PORT GAP, not a Java error: Java formats them
//     happily. The engine aborts loudly naming the verb, so no silent
//     template ever reaches a save or a test oracle. Extend the verb table
//     (or switch to the compat layer's String::format) when a ported call
//     site actually formats a float;
//   * String.valueOf(double) for a double arg under %s is the same port gap
//     and aborts the same way.
// The whole engine is deleted in favour of compat/java_format.h the day that
// TU lands; the argument type is already the same so the swap is local.
//
// ===========================================================================
// decimalFormat("#.##", double) (:180-185). Java builds a DecimalFormat per
// pattern (cached per locale -- a perf detail, not ported) and formats the
// number. DecimalFormat is specified as HALF_EVEN rounding, but its actual
// OpenJDK 8 behaviour composes with FloatingDecimal's shortest-repr digit
// production (DigitList.java); the composite, verified against a local JDK
// with 70+ probe values (2.675->"2.67", 2.125->"2.12", 0.005->"0.01",
// -1e-9->"-0", 999.995->"1000", subnormals->"0"), is:
//
//     round the EXACT decimal expansion of the double at the
//     2-fraction-digit position; ties round to even, and a tie only
//     exists when the expansion ends exactly at the dropped 5.
//
// Messages.cpp implements that directly over the exact expansion
// (mantissa * 5^k string bignum), no shortest-repr machinery needed. Only
// the "#.##" pattern is implemented; any other pattern is a loud fatal
// stub, because java.text.DecimalFormat's pattern language is a project of
// its own and nothing ported calls it. DISPLAY-ONLY: the output feeds buff
// descriptions and icons, never a bundle.
#pragma once

#include <cstddef>

#include "compat/Bundle.h"
#include "compat/java_format.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace messages {

class Messages {
public:
	// Java: public static final String NO_TEXT_FOUND (:52).
	static const char* const NO_TEXT_FOUND;

	// -----------------------------------------------------------------
	// SEAM: the nine I18NBundles collapsed into one lookup. See the header
	// comment for the exact contract (resolved+lowercased key in, text or
	// "" out). Installing nullptr restores the default (key passthrough).
	// -----------------------------------------------------------------
	typedef spd::String (*GetFn)(const char* key);
	static void setBackend(GetFn fn);

	// -----------------------------------------------------------------
	// Resource grabbing (:119-149).
	//
	// Key form: Java get(String key) is get(null, key) (:120), so a miss has
	// no superclass to walk and is NO_TEXT_FOUND directly (:143-147).
	//
	// Object form: Java get(Object o, ...) (:123-125) reads o.getClass();
	// the port takes the Bundlable whose javaClassName() IS that name. The
	// key is built exactly like Java :128-135: strip the game's package
	// prefix (String.replace, literal), append "." + k, lowercase.
	// -----------------------------------------------------------------
	static spd::String get(const char* key);
	template <class... Args>
	static spd::String get(const char* key, const Args&... args);

	static spd::String get(const spd::Bundlable& b, const char* k);
	template <class... Args>
	static spd::String get(const spd::Bundlable& b, const char* k,
	                       const Args&... args);

	// -----------------------------------------------------------------
	// Java: public static String decimalFormat(String, double) (:180-185).
	// See the header comment for the rounding derivation; only "#.##" is
	// ported, anything else is a loud fatal. The float call sites widen to
	// double exactly like Java's.
	// -----------------------------------------------------------------
	static spd::String decimalFormat(const char* format, double number);

private:
	// Bridges for the variadic templates above: pack the args (same
	// FormatArg model compat/java_format.h uses) and hand them to the
	// engine in Messages.cpp. A miss returns NO_TEXT_FOUND raw and unformatted,
	// exactly like Java's :143-147 path (the args are never substituted into
	// NO_TEXT_FOUND).
	static spd::String getArgs(const char* key, const spd::FormatArg* args,
	                           std::size_t count);
	static spd::String getArgs(const spd::Bundlable& b, const char* k,
	                           const spd::FormatArg* args, std::size_t count);
};

template <class... Args>
spd::String Messages::get(const char* key, const Args&... args) {
	const std::initializer_list<spd::FormatArg> packed = {
		spd::FormatArg(args)...};
	return getArgs(key, packed.begin(), packed.size());
}

template <class... Args>
spd::String Messages::get(const spd::Bundlable& b, const char* k,
                          const Args&... args) {
	const std::initializer_list<spd::FormatArg> packed = {
		spd::FormatArg(args)...};
	return getArgs(b, k, packed.begin(), packed.size());
}

}  // namespace messages
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
