// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Web (SPN v4.0.3), implementation. Web.h owns the scope and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Web.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/WebParticle.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Web";

// Buff.prolong(ch, Roots.class, Roots.DURATION): the dotted name Java's
// Class literal carries in the port.
const char* const kRootsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";

// Roots is named here only as a string (Buff::prolong takes the dotted name)
// and through the compile-time Roots::DURATION, so this TU would otherwise
// reference no out-of-line Roots symbol. A static library then drops
// Roots.cpp.obj and its SPD_REGISTER_CLASS initializer never runs, which is
// exactly the ClassNotFoundException the registry lookup throws. This
// never-called thunk supplies the missing reference: constructing a Roots
// names Roots::Roots(). The volatile read in affectChar() stops the optimiser
// from discarding it -- [[maybe_unused]] alone, or even `(void)kLinkRoots`,
// is dropped at -O2 (verified with clang -O2).
spd::Ref<actors::buffs::Roots> (*volatile const kLinkRoots)() = []() {
	return spd::makeRef<actors::buffs::Roots>();
};

// Java dereferences Dungeon.level directly (NPE when null). The port keeps
// that failure loud instead of dereferencing a null Ref -- the same helper
// Blob.cpp uses.
levels::Level& currentLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java array access throws ArrayIndexOutOfBoundsException. The port cannot
// index out of bounds silently (undefined behaviour), so every access Java
// performed unchecked goes through these helpers, Blob.cpp style.
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

// Returns the stored value so `volume += (off[cell] = value)` keeps Java's
// assignment-expression shape.
int32_t javaSet(std::vector<int32_t>& a, int32_t i, int32_t value,
                const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
	return value;
}

// Java's boolean[] is spd::BoolArray (std::vector<uint8_t>); a Java boolean
// write/read on a bad index throws, so reproduce that loudly.
void booleanSet(watabou::utils::BoolArray& a, int32_t i, uint8_t value,
                const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
}

// The Messages class chain Web.java's `Messages.get(this, "desc")` walks:
// Web -> Blob -> Actor -> java.lang.Object. Blob.h has no messageClass()
// seam, so the chain lives here (Fire.cpp does the same).
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kWebClass{kName, &kBlobClass};

}  // namespace

// Java's instance initializer (:36-39): acts before the hero.
Web::Web() {
	actPriority_ = HERO_PRIO + 1;
}

// Java: @Override protected void evolve() (:41-59).
//
// The bounds are Java's half-open [left, right) x [top, bottom) and are read
// every iteration exactly like Java (the area is not mutated here, but the
// expression shape is kept). Unlike Blob::evolve() this never diffuses to
// neighbours: a web only decays where it already is.
void Web::evolve() {
	levels::Level& level = currentLevel("Web::evolve");
	const int32_t width = level.width();

	int32_t cell;
	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			cell = i + j * width;
			const int32_t current = javaGet(cur, cell, "Web::evolve");
			const int32_t value = current > 0 ? current - 1 : 0;
			volume += javaSet(off, cell, value, "Web::evolve");

			if (value == 0 && current > 0) {
				cellsToFlagUpdate.add(cell);
			}
		}
	}
}

// Java: @Override public void seed( Level level, int cell, int amount )
// (:61-65). The level call is the frozen Level.cpp seam documented in Web.h.
void Web::seed(levels::Level& level, int32_t cell, int32_t amount) {
	Blob::seed(level, cell, amount);
	level.updateCellFlags(cell);
}

// Java: @Override public void clear(int cell) (:79-84).
void Web::clear(int32_t cell) {
	Blob::clear(cell);
	if (cur.empty()) {  // Java: if (cur == null) return;
		return;
	}
	currentLevel("Web::clear").updateCellFlags(cell);
}

// Java: @Override public void fullyClear() (:86-90).
void Web::fullyClear() {
	Blob::fullyClear();
	currentLevel("Web::fullyClear").buildFlagMaps();
}

// Java: @Override public void onBuildFlagMaps( Level l ) (:92-99).
void Web::onBuildFlagMaps(levels::Level& l) {
	if (volume > 0) {
		for (int32_t i = 0; i < l.length(); i++) {
			onUpdateCellFlags(l, i);
		}
	}
}

// Java: @Override public void onUpdateCellFlags( Level l, int cell )
// (:101-108). openSpace is updated as part of updating flags in Level.
void Web::onUpdateCellFlags(levels::Level& l, int32_t cell) {
	if (volume > 0 &&
	    javaGet(cur, cell, "Web::onUpdateCellFlags") > 0) {
		booleanSet(l.solid, cell, 1, "Web::onUpdateCellFlags(solid)");
		booleanSet(l.flamable, cell, 1, "Web::onUpdateCellFlags(flamable)");
	}
}

// Java: public static void affectChar( Char ch ) (:67-70).
//   Buff.prolong( ch, Roots.class, Roots.DURATION );
void Web::affectChar(Char& ch) {
	// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A char
	// without a shared owner cannot yield one (shared_from_this would hit
	// bad_weak_ptr and terminate), so refuse first.
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Web::affectChar(): %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char> (Web.java:69)",
			ch.javaClassName());
	}
	buffs::Buff::prolong<buffs::Roots>(ch.shared_from_this(), kRootsName,
	                                  buffs::Roots::DURATION);

	// Linker anchor, not a call: see kLinkRoots. The volatile load is what
	// keeps Roots.cpp.obj (and its registration) in the link.
	(void)kLinkRoots;
}

// Java: @Override public void use( BlobEmitter emitter ) (:72-77).
void Web::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"Web::use: emitter is null (Java NPE'd at emitter.pour, "
			"Web.java:76)");
	}
	// Java: emitter.pour( WebParticle.FACTORY, 0.25f );
	emitter->pour(effects::particles::WebParticle::FACTORY, 0.25f);
}

// Java: @Override public String tileDesc() (:110-113).
spd::String Web::tileDesc() {
	return messages::Messages::get(&kWebClass, "desc");
}

const char* Web::javaClassName() const {
	return kName;
}

bool Web::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Web", Web);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
