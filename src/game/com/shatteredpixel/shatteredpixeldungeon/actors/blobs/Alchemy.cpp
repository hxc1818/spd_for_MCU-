// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Alchemy (SPN v4.0.3), implementation. Alchemy.h owns the scope and guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Alchemy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"

#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Alchemy";

// Java dereferences Dungeon.level directly (NPE when null). The port keeps
// that failure loud instead of dereferencing a null Ref -- Blob.cpp's helper.
levels::Level& currentLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java array access throws ArrayIndexOutOfBoundsException; every access Java
// performed unchecked goes through these helpers, Blob.cpp style.
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

// Returns the stored value so `volume += (off[cell] = cur[cell])` keeps
// Java's assignment-expression shape.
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

}  // namespace

// Java's instance initializer (:31-33).
Alchemy::Alchemy() {
	alwaysVisible = true;
}

// Java: @Override public Notes.Landmark landmark() (:37-40)
//   return Notes.Landmark.ALCHEMY;
// Notes is unported; the dotted enum constant is the Mob::landmark()
// convention (Foliage.cpp).
const char* Alchemy::landmark() {
	return "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	       ".ALCHEMY";
}

// Java: @Override protected void evolve() (:42-55). Unlike Blob::evolve() this
// neither diffuses nor decays: it copies the field and re-sums the volume.
void Alchemy::evolve() {
	levels::Level& level = currentLevel("Alchemy::evolve");
	const int32_t width = level.width();

	int32_t cell;
	for (int32_t i = area.top - 1; i <= area.bottom; i++) {
		for (int32_t j = area.left - 1; j <= area.right; j++) {
			cell = j + i * width;
			if (level.insideMap(cell)) {
				// Java: off[cell] = cur[cell]; volume += off[cell];
				volume += javaSet(off, cell,
				                  javaGet(cur, cell, "Alchemy::evolve"),
				                  "Alchemy::evolve");
			}
		}
	}
}

// Java: @Override public void use( BlobEmitter emitter ) (:57-61)
//   super.use( emitter );
//   emitter.start( Speck.factory( Speck.BUBBLE ), 0.33f, 0 );
void Alchemy::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.start(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"Alchemy::use: emitter is null (Java NPE'd at emitter.start, "
			"Alchemy.java:60)");
	}
	// Java: emitter.start( Speck.factory( Speck.BUBBLE ), 0.33f, 0 );
	emitter->start(effects::Speck::factory(effects::Speck::BUBBLE), 0.33f, 0);
}

const char* Alchemy::javaClassName() const {
	return kName;
}

bool Alchemy::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Alchemy", Alchemy);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
