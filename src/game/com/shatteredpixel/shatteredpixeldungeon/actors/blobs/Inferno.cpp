// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Inferno (SPN v4.0.3), implementation. Inferno.h owns the scope and the
// guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Inferno.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blizzard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Inferno";
// Fire, Freezing and Blizzard ARE ported, but evolve() only needs the Blob
// surface from them (plus Fire::burn), so each is looked up by this exact
// registry name (see Inferno.h).
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kFreezingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kBlizzardName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blizzard";

// Fire, Freezing and Blizzard are named here only as strings. A static
// library then drops the .cpp.obj of a blob nothing references, and its
// SPD_REGISTER_CLASS initializer never runs -- exactly the
// ClassNotFoundException the registry lookup throws. These never-called
// thunks supply the missing references: constructing one names its
// constructor. The volatile reads in evolve() stop the optimiser from
// discarding them -- GrippingTrap's kLinkCripple pattern.
spd::Ref<Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<Fire>();
};
spd::Ref<Freezing> (*volatile const kLinkFreezing)() = []() {
	return spd::makeRef<Freezing>();
};
spd::Ref<Blizzard> (*volatile const kLinkBlizzard)() = []() {
	return spd::makeRef<Blizzard>();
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

// Java boolean[] access (flamable) throws AIOOBE out of range.
bool boolAt(const watabou::utils::BoolArray& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// Messages class chain: Inferno -> Blob -> Actor -> java.lang.Object.
// Blob.h has no messageClass() seam and is not edited by this batch.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kInfernoClass{kName, &kBlobClass};

}  // namespace

// Java: @Override protected void evolve() (:32-84).
void Inferno::evolve() {
	Blob::evolve();

	levels::Level& level = currentLevel("Inferno::evolve");
	const int32_t width = level.width();

	int32_t cell;
	bool observe = false;

	// Java casts each registry entry to its concrete type; the port only
	// needs the Blob surface, so the casts are unnecessary (Fire.cpp's seam).
	const spd::Class* const fireClass = spd::findClass(kFireName);
	spd::Ref<Blob> fire;
	if (fireClass != nullptr) {
		fire = level.blobs.get(fireClass);
	}
	spd::Ref<Blob> freeze;
	if (const spd::Class* const freezingClass = spd::findClass(kFreezingName)) {
		freeze = level.blobs.get(freezingClass);
	}
	spd::Ref<Blob> bliz;
	if (const spd::Class* const blizzardClass = spd::findClass(kBlizzardName)) {
		bliz = level.blobs.get(blizzardClass);
	}

	// Linker anchors, not calls: see kLinkFire/kLinkFreezing/kLinkBlizzard.
	(void)kLinkFire;
	(void)kLinkFreezing;
	(void)kLinkBlizzard;

	for (int32_t i = area.left - 1; i <= area.right; i++) {
		for (int32_t j = area.top - 1; j <= area.bottom; j++) {
			cell = i + j * width;
			if (javaGet(cur, cell, "Inferno::evolve") > 0) {
				if (fire != nullptr) {
					fire->clear(cell);
				}
				if (freeze != nullptr) {
					freeze->clear(cell);
				}

				if (bliz != nullptr && bliz->volume > 0 &&
				    javaGet(bliz->cur, cell, "Inferno::evolve(blizzard)") >
				        0) {
					bliz->clear(cell);
					// Java: off[cell] = cur[cell] = 0;
					javaSet(off, cell, 0, "Inferno::evolve");
					javaSet(cur, cell, 0, "Inferno::evolve");
					continue;
				}

				Fire::burn(cell);

				if (boolAt(level.flamable, cell, "Inferno::evolve")) {
					level.destroy(cell);

					observe = true;
					scenes::GameScene::updateMap(cell);
				}
			} else if (boolAt(level.flamable, cell, "Inferno::evolve") &&
			           (javaGet(cur, cell - 1, "Inferno::evolve") > 0 ||
			            javaGet(cur, cell + 1, "Inferno::evolve") > 0 ||
			            javaGet(cur, cell - width, "Inferno::evolve") > 0 ||
			            javaGet(cur, cell + width, "Inferno::evolve") > 0)) {
				// Java: if (fire == null || fire.cur == null ||
				//             fire.cur[cell] == 0)
				if (fire == nullptr || fire->cur.empty() ||
				    javaGet(fire->cur, cell, "Inferno::evolve(fire)") == 0) {
					if (fireClass == nullptr) {
						// Java: Fire.class is never null; a missing
						// registration is the port's NPE equivalent.
						spd::throwJavaException(
							"NullPointerException",
							"Inferno::evolve: Fire is not registered "
							"(Blob.seed would NPE on a null class)");
					}
					// Java: GameScene.add(Fire.seed(cell, 4, Fire.class));
					// GameScene::add(Blob) is not in the M1 port: Actor::add
					// is its scheduler half, the sprite half is rendering-only
					// (DM200.cpp's addGas note).
					scenes::GameScene::add(Blob::seed(cell, 4, fireClass));
				}
			}
		}
	}

	if (observe) {
		Dungeon::observe();
	}
}

// Java: @Override public void use( BlobEmitter emitter ) (:86-91).
void Inferno::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"Inferno::use: emitter is null (Java NPE'd at emitter.pour, "
			"Inferno.java:90)");
	}
	// Java: emitter.pour( Speck.factory( Speck.INFERNO, true ), 0.4f );
	emitter->pour(effects::Speck::factory(effects::Speck::INFERNO, true),
	              0.4f);
}

// Java: @Override public String tileDesc() (:93-96).
spd::String Inferno::tileDesc() {
	return messages::Messages::get(&kInfernoClass, "desc");
}

const char* Inferno::javaClassName() const {
	return kName;
}

bool Inferno::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Inferno", Inferno);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
