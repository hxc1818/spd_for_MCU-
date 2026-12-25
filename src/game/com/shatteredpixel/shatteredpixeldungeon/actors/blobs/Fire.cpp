// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Fire (SPN v4.0.3), implementation. Fire.h owns the scope and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
// Freezing IS ported, but evolve() only needs the Blob surface from it, so
// the interaction is looked up by this exact registry name (see Fire.h).
const char* const kFreezingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";

// Freezing is named here only as a string, so this TU would otherwise
// reference no out-of-line Freezing symbol. A static library then drops
// Freezing.cpp.obj and its SPD_REGISTER_CLASS initializer never runs, which is
// exactly the ClassNotFoundException the registry lookup throws. This
// never-called thunk supplies the missing reference: constructing a Freezing
// names Freezing::Freezing(). The volatile read in evolve() stops the
// optimiser from discarding it -- GrippingTrap's kLinkCripple pattern.
spd::Ref<Freezing> (*volatile const kLinkFreezing)() = []() {
	return spd::makeRef<Freezing>();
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

// Returns the stored value so `volume += (off[cell] = fire)` keeps Java's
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

bool flamableAt(const watabou::utils::BoolArray& a, int32_t i) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Fire::evolve: flamable index %d, length %d", i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// The Messages class chain Fire.java's `Messages.get(this, "desc")` walks:
// Fire -> Blob -> Actor -> java.lang.Object. Blob.h has no messageClass()
// seam and is not edited by this batch, so the chain lives here.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kFireClass{kName, &kBlobClass};

}  // namespace

// Java: @Override protected void evolve() (:38-97).
void Fire::evolve() {
	levels::Level& level = currentLevel("Fire::evolve");
	const watabou::utils::BoolArray& flamable = level.flamable;
	const int32_t width = level.width();

	int32_t cell;
	int32_t fire;

	// Java: Freezing freeze = (Freezing)Dungeon.level.blobs.get(
	// Freezing.class); -- the cast is unnecessary in the port: every entry
	// of level.blobs is a Blob, and the base surface (volume/cur/clear) is
	// all evolve() uses.
	spd::Ref<Blob> freeze;
	if (const spd::Class* const freezingClass = spd::findClass(kFreezingName)) {
		freeze = level.blobs.get(freezingClass);
	}

	// Linker anchor, not a call: see kLinkFreezing.
	(void)kLinkFreezing;

	bool observe = false;

	for (int32_t i = area.left - 1; i <= area.right; i++) {
		for (int32_t j = area.top - 1; j <= area.bottom; j++) {
			cell = i + j * width;
			if (javaGet(cur, cell, "Fire::evolve") > 0) {
				if (freeze != nullptr && freeze->volume > 0 &&
				    javaGet(freeze->cur, cell, "Fire::evolve(freeze)") > 0) {
					freeze->clear(cell);
					javaSet(off, cell, 0, "Fire::evolve(freeze)");
					javaSet(cur, cell, 0, "Fire::evolve(freeze)");
					continue;
				}

				burn(cell);

				fire = javaGet(cur, cell, "Fire::evolve") - 1;
				if (fire <= 0 && flamableAt(flamable, cell)) {
					level.destroy(cell);

					observe = true;
					scenes::GameScene::updateMap(cell);
				}
			} else if (freeze == nullptr || freeze->volume <= 0 ||
			           javaGet(freeze->cur, cell, "Fire::evolve(freeze)") <=
			               0) {
				if (flamableAt(flamable, cell) &&
				    (javaGet(cur, cell - 1, "Fire::evolve") > 0 ||
				     javaGet(cur, cell + 1, "Fire::evolve") > 0 ||
				     javaGet(cur, cell - width, "Fire::evolve") > 0 ||
				     javaGet(cur, cell + width, "Fire::evolve") > 0)) {
					fire = 4;
					burn(cell);
					area.unionWith(i, j);
				} else {
					fire = 0;
				}
			} else {
				fire = 0;
			}

			// Java: volume += (off[cell] = fire);
			volume += javaSet(off, cell, fire, "Fire::evolve");
		}
	}

	if (observe) {
		Dungeon::observe();
	}
}

// Java: public static void burn( int pos ) (:99-114).
void Fire::burn(int32_t pos) {
	levels::Level& level = currentLevel("Fire::burn");

	Char* const ch = Actor::findChar(pos);
	// Java: !ch.isImmune(Fire.class). The port's DamageSource carries the
	// class name; for a bare token only an exact match is answerable
	// (Char.cpp documents that).
	if (ch != nullptr && !ch->isImmune(Char::DamageSource(kName))) {
		// Java: Buff.affect( ch, Burning.class ).reignite( ch );
		if (ch->weak_from_this().expired()) {
			spd::throwJavaException(
				"IllegalStateException",
				"Fire::burn: target char has no shared owner");
		}
		const spd::Ref<Char> target =
			std::static_pointer_cast<Char>(ch->shared_from_this());
		buffs::Buff::affect<buffs::Burning>(target, kBurningName)
			->reignite(*ch);
	}

	const spd::Ref<items::Heap> heap = level.heaps.get(pos);
	if (heap != nullptr) {
		heap->burn();
	}

	const spd::Ref<plants::Plant> plant = level.plants.get(pos);
	if (plant != nullptr) {
		plant->wither();
	}
}

// Java: @Override public void use( BlobEmitter emitter ) (:116-120).
void Fire::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"Fire::use: emitter is null (Java NPE'd at emitter.pour, "
			"Fire.java:119)");
	}
	// Java: emitter.pour( FlameParticle.FACTORY, 0.03f );
	emitter->pour(effects::particles::FlameParticle::FACTORY, 0.03f);
}

// Java: @Override public String tileDesc() (:122-125).
spd::String Fire::tileDesc() {
	return messages::Messages::get(&kFireClass, "desc");
}

const char* Fire::javaClassName() const {
	return kName;
}

bool Fire::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire", Fire);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
