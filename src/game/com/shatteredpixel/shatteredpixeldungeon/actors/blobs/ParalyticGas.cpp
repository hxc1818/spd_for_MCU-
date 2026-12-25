// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// ParalyticGas (SPN v4.0.3), implementation. ParalyticGas.h owns the scope
// and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ParalyticGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ParalyticGas";
// Paralysis IS ported; this is its registry/message identity.
const char* const kParalysisName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";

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

// Messages class chain: ParalyticGas -> Blob -> Actor -> java.lang.Object.
// Blob.h has no messageClass() seam and is not edited by this batch.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kParalyticGasClass{kName, &kBlobClass};

}  // namespace

// Java's instance initializer (:35-38): acts after mobs, so they get a
// chance to resist paralysis.
ParalyticGas::ParalyticGas() {
	actPriority_ = Actor::MOB_PRIO - 1;
}

// Java: @Override protected void evolve() (:40-56).
void ParalyticGas::evolve() {
	Blob::evolve();

	levels::Level& level = currentLevel("ParalyticGas::evolve");
	const int32_t width = level.width();

	Char* ch;
	int32_t cell;

	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			cell = i + j * width;
			if (javaGet(cur, cell, "ParalyticGas::evolve") > 0 &&
			    (ch = Actor::findChar(cell)) != nullptr) {
				// Java: if (!ch.isImmune(this.getClass()))
				//     Buff.prolong(ch, Paralysis.class, Paralysis.DURATION);
				// DamageSource carries this blob's class name, exactly
				// src.getClass(); the char is Ref-owned, so its shared
				// reference is the one Buff::prolong needs.
				if (!ch->isImmune(Char::DamageSource(kName))) {
					buffs::Buff::prolong<buffs::Paralysis>(
						ch->shared_from_this(), kParalysisName,
						buffs::Paralysis::DURATION);
				}
			}
		}
	}
}

// Java: @Override public void use( BlobEmitter emitter ) (:58-63).
void ParalyticGas::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"ParalyticGas::use: emitter is null (Java NPE'd at emitter.pour, "
			"ParalyticGas.java:62)");
	}
	// Java: emitter.pour( Speck.factory( Speck.PARALYSIS ), 0.4f );
	emitter->pour(effects::Speck::factory(effects::Speck::PARALYSIS), 0.4f);
}

// Java: @Override public String tileDesc() (:65-68).
spd::String ParalyticGas::tileDesc() {
	return messages::Messages::get(&kParalyticGasClass, "desc");
}

const char* ParalyticGas::javaClassName() const {
	return kName;
}

bool ParalyticGas::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ParalyticGas",
	ParalyticGas);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
