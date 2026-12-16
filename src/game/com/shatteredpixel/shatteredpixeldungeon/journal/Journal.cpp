// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.journal.Journal
// (SPN v4.0.3). See Journal.h for the scope and the documented stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Journal.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/watabou/utils/FileUtils.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace journal {

namespace {

// Java resolves journal.dat through FileUtils' default root, which the host
// configures at startup. The headless harness may not configure it at all, and
// FileUtils deliberately treats a null default as an uncaught NPE -- the very
// crash this seam must not produce. The port has a single writable HAL
// namespace (FileUtils.h), so the natural default is Local with an empty base
// path: relative names resolve under the HAL root. Setting it here keeps a
// caller that only booted a scene safe; the HAL root remains the real location.
void ensureFileDefaults() {
	watabou::utils::FileUtils::setDefaultFileProperties(
	    watabou::utils::FileUtils::FileType::Local, spd::String(""));
}

}  // namespace

bool Journal::saveNeeded = false;
bool Journal::loaded = false;

void Journal::loadGlobal() {
	if (loaded) {
		return;
	}

	ensureFileDefaults();

	// Java (:36-54): a read failure (no file yet, unreadable storage) is an
	// IOException caught into a new empty Bundle, never a fatal error. The
	// restore calls below simply find no keys in that case.
	spd::Bundle bundle;
	watabou::utils::FileUtils::bundleFromFile(JOURNAL_FILE, bundle);
	loadGlobal(bundle);
}

void Journal::loadGlobal(spd::Bundle& bundle) {
	if (loaded) {
		return;
	}
	Catalog::restore(bundle);
	Bestiary::restore(bundle);
	Document::restore(bundle);
	loaded = true;
}

void Journal::unload() {
	Catalog::unload();
	Bestiary::unload();
	Document::unload();
	loaded = false;
	saveNeeded = false;
}

void Journal::saveGlobal() {
	saveGlobal(false);
}

void Journal::saveGlobal(bool force) {
	if (!force && !saveNeeded) {
		return;
	}

	spd::Bundle bundle;
	Catalog::store(bundle);
	Bestiary::store(bundle);
	Document::store(bundle);

	ensureFileDefaults();

	// Java (:72-90): saveNeeded is cleared only after a successful write; an
	// IOException is reported and the pending save stays pending.
	if (watabou::utils::FileUtils::bundleToFile(JOURNAL_FILE, bundle)) {
		saveNeeded = false;
	} else {
		spd::javaLog("Journal::saveGlobal: could not write %s", JOURNAL_FILE);
	}
}

bool Journal::saveGlobalToBundle(spd::Bundle& bundle, bool force) {
	if (!force && !saveNeeded) {
		return false;
	}
	Catalog::store(bundle);
	Bestiary::store(bundle);
	Document::store(bundle);
	// The caller owns the bytes (saveGlobal() writes them). Clearing the flag
	// matches Java's post-write state so a caller that writes the bundle
	// itself sees the same latch.
	saveNeeded = false;
	return true;
}

}  // namespace journal
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
