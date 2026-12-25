// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// StenchGas (SPN v4.0.3), implementation. StenchGas.h owns the scope and the
// guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/StenchGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StenchGas";
// Paralysis IS ported; this is its registry/message identity.
const char* const kParalysisName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
// FetidRat is NOT ported (registry stub only), so the port can only ask each
// mob for its exact Java class name. A FetidRat subclass would be missed; none
// can exist until FetidRat itself is ported.
const char* const kFetidRatName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FetidRat";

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

// Buff::prolong<Paralysis>() reaches Paralysis through the registry, and the
// blob only names it as a string plus the template argument. A static
// library would drop Paralysis.cpp.obj (and its SPD_REGISTER_CLASS
// initializer) unless some TU references one of its symbols; this
// never-called thunk supplies the missing reference: constructing a
// Paralysis names Paralysis::Paralysis(). The volatile read in evolve()
// stops the optimiser from discarding it -- GrippingTrap's kLinkCripple
// pattern.
spd::Ref<buffs::Paralysis> (*volatile const kLinkParalysis)() = []() {
	return spd::makeRef<buffs::Paralysis>();
};

// Messages class chain: StenchGas -> Blob -> Actor -> java.lang.Object.
// Blob.h has no messageClass() seam and is not edited by this batch.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kStenchGasClass{kName, &kBlobClass};

}  // namespace

// Java: @Override protected void evolve() (:38-66).
void StenchGas::evolve() {
	Blob::evolve();

	levels::Level& level = currentLevel("StenchGas::evolve");
	const int32_t width = level.width();

	Char* ch;
	int32_t cell;

	bool fetidRatSpawned = false;
	for (const spd::Ref<mobs::Mob>& m : level.mobs) {
		if (m != nullptr &&
		    std::strcmp(m->javaClassName(), kFetidRatName) == 0) {
			fetidRatSpawned = true;
			break;
		}
	}

	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			cell = i + j * width;
			if (javaGet(cur, cell, "StenchGas::evolve") > 0 &&
			    (ch = Actor::findChar(cell)) != nullptr) {
				// Java: if (!ch.isImmune(this.getClass()))
				if (!ch->isImmune(Char::DamageSource(kName))) {
					// Java: if (ch == Dungeon.hero &&
					//            ch.buff(Paralysis.class) == null &&
					//            fetidRatSpawned)
					//         Statistics.questScores[0] -= 100;
					if (ch == Dungeon::heroChar() &&
					    ch->buff(kParalysisName) == nullptr &&
					    fetidRatSpawned) {
						Statistics::questScores[0] -= 100;
					}
					// Java: Buff.prolong(ch, Paralysis.class,
					//                     Paralysis.DURATION / 5);
					buffs::Buff::prolong<buffs::Paralysis>(
						ch->shared_from_this(), kParalysisName,
						buffs::Paralysis::DURATION / 5.0f);
				}
			}
		}
	}

	// Linker anchor, not a call: see kLinkParalysis.
	(void)kLinkParalysis;
}

// Java: @Override public void use( BlobEmitter emitter ) (:68-73).
void StenchGas::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"StenchGas::use: emitter is null (Java NPE'd at emitter.pour, "
			"StenchGas.java:72)");
	}
	// Java: emitter.pour( Speck.factory(Speck.STENCH), 0.4f );
	emitter->pour(effects::Speck::factory(effects::Speck::STENCH), 0.4f);
}

// Java: @Override public String tileDesc() (:75-78).
spd::String StenchGas::tileDesc() {
	return messages::Messages::get(&kStenchGasClass, "desc");
}

const char* StenchGas::javaClassName() const {
	return kName;
}

bool StenchGas::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StenchGas",
	StenchGas);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
