// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.journal.Journal
// (SPN v4.0.3). See Journal.h for the scope and the documented stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Journal.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace journal {

namespace {

// FileUtils is not ported: refuse loudly rather than pretend a file I/O.
[[noreturn]] void unportedFileIo(const char* method) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Journal::%s() needs com.watabou.utils.FileUtils, which is not ported "
		"yet", method);
}

}  // namespace

bool Journal::saveNeeded = false;
bool Journal::loaded = false;

void Journal::loadGlobal() {
	if (loaded) {
		return;
	}
	// Java: bundle = FileUtils.bundleFromFile(JOURNAL_FILE) with an
	// IOException fallback to an empty Bundle.
	unportedFileIo("loadGlobal");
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
	spd::Bundle bundle;
	if (!saveGlobalToBundle(bundle, force)) {
		return;
	}
	// Java: FileUtils.bundleToFile(JOURNAL_FILE, bundle), then
	// saveNeeded = false on success. The port clears saveNeeded in
	// saveGlobalToBundle() and refuses the write itself.
	unportedFileIo("saveGlobal");
}

bool Journal::saveGlobalToBundle(spd::Bundle& bundle, bool force) {
	if (!force && !saveNeeded) {
		return false;
	}
	Catalog::store(bundle);
	Bestiary::store(bundle);
	Document::store(bundle);
	// The data is serialised; the file write is the unported part. Clearing
	// the flag matches Java's post-write state so a caller that writes the
	// bytes itself sees the same latch.
	saveNeeded = false;
	return true;
}

}  // namespace journal
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
