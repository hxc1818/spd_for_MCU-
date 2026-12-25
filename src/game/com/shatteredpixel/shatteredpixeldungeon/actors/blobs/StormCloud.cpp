// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// StormCloud (SPN v4.0.3), implementation. StormCloud.h owns the scope and
// the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/StormCloud.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StormCloud";
// Fire IS ported, but evolve() only needs the Blob surface from it, so the
// interaction is looked up by this exact registry name (see StormCloud.h).
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

// Fire is named here only as a string, so this TU would otherwise reference
// no out-of-line Fire symbol. A static library then drops Fire.cpp.obj and its
// SPD_REGISTER_CLASS initializer never runs, which is exactly the
// ClassNotFoundException the registry lookup throws. This never-called thunk
// supplies the missing reference: constructing a Fire names Fire::Fire(). The
// volatile read in evolve() stops the optimiser from discarding it --
// GrippingTrap's kLinkCripple pattern.
spd::Ref<Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<Fire>();
};

// Java dereferences Dungeon.level directly (NPE when null); keep it loud.
levels::Level& currentLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java array access throws ArrayIndexOutOfBoundsException; guard it.
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

// Messages class chain: StormCloud -> Blob -> Actor -> java.lang.Object.
// Blob.h has no messageClass() seam and is not edited by this batch.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kStormCloudClass{kName, &kBlobClass};

}  // namespace

// Java: @Override protected void evolve() (:33-59).
void StormCloud::evolve() {
	Blob::evolve();

	levels::Level& level = currentLevel("StormCloud::evolve");
	const int32_t width = level.width();

	// Java: Fire fire = (Fire)Dungeon.level.blobs.get( Fire.class );
	// The cast is unnecessary in the port: every entry of level.blobs is a
	// Blob and the base surface is all evolve() uses.
	spd::Ref<Blob> fire;
	if (const spd::Class* const fireClass = spd::findClass(kFireName)) {
		fire = level.blobs.get(fireClass);
	}

	// Linker anchor, not a call: see kLinkFire.
	(void)kLinkFire;

	int32_t cell;

	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			cell = i + j * width;
			if (javaGet(cur, cell, "StormCloud::evolve") > 0) {
				level.setCellToWater(true, cell);
				if (fire != nullptr) {
					fire->clear(cell);
				}

				// fiery enemies take damage as if they are in toxic gas
				Char* const ch = Actor::findChar(cell);
				if (ch != nullptr &&
				    !ch->isImmune(Char::DamageSource(kName)) &&
				    Char::hasProp(ch, Char::Property::FIERY)) {
					ch->damage(1 + Dungeon::scalingDepth() / 5,
					           Char::DamageSource(kName));
				}
			}
		}
	}
}

// Java: @Override public void use( BlobEmitter emitter ) (:61-65).
void StormCloud::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"StormCloud::use: emitter is null (Java NPE'd at emitter.pour, "
			"StormCloud.java:64)");
	}
	// Java: emitter.pour( Speck.factory( Speck.STORM ), 0.4f );
	emitter->pour(effects::Speck::factory(effects::Speck::STORM), 0.4f);
}

// Java: @Override public String tileDesc() (:67-70).
spd::String StormCloud::tileDesc() {
	return messages::Messages::get(&kStormCloudClass, "desc");
}

const char* StormCloud::javaClassName() const {
	return kName;
}

bool StormCloud::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StormCloud",
	StormCloud);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
