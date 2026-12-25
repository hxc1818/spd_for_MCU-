// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Blizzard (SPN v4.0.3), implementation. Blizzard.h owns the scope and the
// guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blizzard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Inferno.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blizzard";
// Fire, Freezing and Inferno ARE ported, but evolve() only needs the Blob
// surface from Fire/Inferno (volume, cur, clear) plus Freezing::freeze, so
// each is looked up by this exact registry name (see Blizzard.h).
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kFreezingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kInfernoName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Inferno";

// Fire, Freezing and Inferno are named here only as strings (Freezing also by
// its static freeze()). A static library then drops the .cpp.obj of a blob
// nothing references, and its SPD_REGISTER_CLASS initializer never runs --
// exactly the ClassNotFoundException the registry lookup throws. These
// never-called thunks supply the missing references: constructing one names
// its constructor. The volatile reads in evolve() stop the optimiser from
// discarding them -- GrippingTrap's kLinkCripple pattern.
spd::Ref<Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<Fire>();
};
spd::Ref<Freezing> (*volatile const kLinkFreezing)() = []() {
	return spd::makeRef<Freezing>();
};
spd::Ref<Inferno> (*volatile const kLinkInferno)() = []() {
	return spd::makeRef<Inferno>();
};

// Java dereferences Dungeon.level directly (NPE when null); keep it loud.
levels::Level& currentLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java array access throws ArrayIndexOutOfBoundsException; the port cannot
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

void javaSet(std::vector<int32_t>& a, int32_t i, int32_t value,
             const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
}

// Messages class chain: Blizzard -> Blob -> Actor -> java.lang.Object.
// Blob.h has no messageClass() seam and is not edited by this batch.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kBlizzardClass{kName, &kBlobClass};

}  // namespace

// Java: @Override protected void evolve() (:31-62).
void Blizzard::evolve() {
	Blob::evolve();

	levels::Level& level = currentLevel("Blizzard::evolve");
	const int32_t width = level.width();

	int32_t cell;

	// Java casts each registry entry to its concrete type; the port only
	// needs the Blob surface, so the casts are unnecessary (Fire.cpp's seam).
	spd::Ref<Blob> fire;
	if (const spd::Class* const fireClass = spd::findClass(kFireName)) {
		fire = level.blobs.get(fireClass);
	}
	spd::Ref<Blob> freeze;
	if (const spd::Class* const freezingClass = spd::findClass(kFreezingName)) {
		freeze = level.blobs.get(freezingClass);
	}
	spd::Ref<Blob> inf;
	if (const spd::Class* const infernoClass = spd::findClass(kInfernoName)) {
		inf = level.blobs.get(infernoClass);
	}

	// Linker anchors, not calls: see kLinkFire/kLinkFreezing/kLinkInferno.
	(void)kLinkFire;
	(void)kLinkFreezing;
	(void)kLinkInferno;

	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			cell = i + j * width;
			if (javaGet(cur, cell, "Blizzard::evolve") > 0) {
				if (fire != nullptr) {
					fire->clear(cell);
				}
				if (freeze != nullptr) {
					freeze->clear(cell);
				}

				if (inf != nullptr && inf->volume > 0 &&
				    javaGet(inf->cur, cell, "Blizzard::evolve(inferno)") >
				        0) {
					inf->clear(cell);
					// Java: off[cell] = cur[cell] = 0;
					javaSet(off, cell, 0, "Blizzard::evolve");
					javaSet(cur, cell, 0, "Blizzard::evolve");
					continue;
				}

				Freezing::freeze(cell);
				Freezing::freeze(cell);
			}
		}
	}
}

// Java: @Override public void use( BlobEmitter emitter ) (:64-68).
void Blizzard::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"Blizzard::use: emitter is null (Java NPE'd at emitter.pour, "
			"Blizzard.java:67)");
	}
	// Java: emitter.pour( Speck.factory( Speck.BLIZZARD, true ), 0.4f );
	emitter->pour(effects::Speck::factory(effects::Speck::BLIZZARD, true),
	              0.4f);
}

// Java: @Override public String tileDesc() (:70-73).
spd::String Blizzard::tileDesc() {
	return messages::Messages::get(&kBlizzardClass, "desc");
}

const char* Blizzard::javaClassName() const {
	return kName;
}

bool Blizzard::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blizzard",
	Blizzard);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
