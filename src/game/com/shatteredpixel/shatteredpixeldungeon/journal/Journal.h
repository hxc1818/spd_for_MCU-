// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.journal.Journal
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/journal/
//   Journal.java (92 lines)
//
// PORTED
//   * the JOURNAL_FILE constant, the `loaded` latch, saveNeeded, unload()
//     (which clears Catalog, Bestiary, Document and both flags), and the
//     bundle-level halves of loadGlobal()/saveGlobal().
//
// LOUD STUB
//   * loadGlobal() and saveGlobal(bool) need com.watabou.utils.FileUtils,
//     which is not ported; they abort with its name instead of pretending a
//     file was read or written.
//
// PORT ADDITIONS (headless seams, documented)
//   * loadGlobal(spd::Bundle&): the representable part of loadGlobal() once a
//     caller has parsed the file.
//   * saveGlobalToBundle(spd::Bundle&, bool force): builds the bundle and
//     clears saveNeeded exactly when Java's successful file write would; the
//     caller owns the bytes. Returns whether anything was written.
//
// saveNeeded is package-private in Java. C++ has no package-private, so it is
// public here and documented as journal-internal.
#pragma once

#include "compat/Bundle.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace journal {

class Journal {
public:
	// Java: public static final String JOURNAL_FILE = "journal.dat"; (:32)
	static constexpr const char* JOURNAL_FILE = "journal.dat";

	// Java: static boolean saveNeeded = false; (:66). Package-private; the
	// port makes it public with a comment (see the header note).
	static bool saveNeeded;

	// Java: public static void loadGlobal() (:36-54). LOUD STUB: FileUtils.
	static void loadGlobal();
	// PORT ADDITION: loadGlobal() with the file already parsed.
	static void loadGlobal(spd::Bundle& bundle);

	// Java: public static void unload() (:57-64).
	static void unload();

	// Java: public static void saveGlobal() (:68-70) /
	// saveGlobal(boolean force) (:72-90). LOUD STUB at the file write.
	static void saveGlobal();
	static void saveGlobal(bool force);

	// PORT ADDITION: the bundle-building part of saveGlobal(boolean). Returns
	// true when a bundle was written (and saveNeeded cleared), false when
	// Java would have returned early.
	static bool saveGlobalToBundle(spd::Bundle& bundle, bool force);

private:
	// Java: private static boolean loaded = false; (:34)
	static bool loaded;
};

}  // namespace journal
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
