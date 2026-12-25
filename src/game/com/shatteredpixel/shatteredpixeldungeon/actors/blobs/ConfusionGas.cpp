// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// ConfusionGas (SPN v4.0.3), implementation. ConfusionGas.h owns the scope
// and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ConfusionGas.h"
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vertigo.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ConfusionGas";
// Vertigo IS ported; this is its registry/message identity.
const char* const kVertigoName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";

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

// Buff::prolong<Vertigo>() reaches Vertigo through the registry, and the blob
// only names it as a string plus the template argument. A static library
// would drop Vertigo.cpp.obj (and its SPD_REGISTER_CLASS initializer) unless
// some TU references one of its symbols; this never-called thunk supplies the
// missing reference: constructing a Vertigo names Vertigo::Vertigo(). The
// volatile read in evolve() stops the optimiser from discarding it --
// GrippingTrap's kLinkCripple pattern.
spd::Ref<buffs::Vertigo> (*volatile const kLinkVertigo)() = []() {
	return spd::makeRef<buffs::Vertigo>();
};

// Messages class chain: ConfusionGas -> Blob -> Actor -> java.lang.Object.
// Blob.h has no messageClass() seam and is not edited by this batch.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kConfusionGasClass{kName, &kBlobClass};

}  // namespace

// Java: @Override protected void evolve() (:35-52).
void ConfusionGas::evolve() {
	Blob::evolve();

	levels::Level& level = currentLevel("ConfusionGas::evolve");
	const int32_t width = level.width();

	Char* ch;
	int32_t cell;

	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			cell = i + j * width;
			if (javaGet(cur, cell, "ConfusionGas::evolve") > 0 &&
			    (ch = Actor::findChar(cell)) != nullptr) {
				// Java: if (!ch.isImmune(this.getClass()))
				//     Buff.prolong(ch, Vertigo.class, 2);
				// DamageSource carries this blob's class name, exactly
				// src.getClass(); the char is Ref-owned, so its shared
				// reference is the one Buff::prolong needs.
				if (!ch->isImmune(Char::DamageSource(kName))) {
					buffs::Buff::prolong<buffs::Vertigo>(
						ch->shared_from_this(), kVertigoName, 2.0f);
				}
			}
		}
	}

	// Linker anchor, not a call: see kLinkVertigo.
	(void)kLinkVertigo;
}

// Java: @Override public void use( BlobEmitter emitter ) (:54-59).
void ConfusionGas::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"ConfusionGas::use: emitter is null (Java NPE'd at emitter.pour, "
			"ConfusionGas.java:58)");
	}
	// Java: emitter.pour( Speck.factory( Speck.CONFUSION, true ), 0.4f );
	emitter->pour(effects::Speck::factory(effects::Speck::CONFUSION, true),
	              0.4f);
}

// Java: @Override public String tileDesc() (:61-64).
spd::String ConfusionGas::tileDesc() {
	return messages::Messages::get(&kConfusionGasClass, "desc");
}

const char* ConfusionGas::javaClassName() const {
	return kName;
}

bool ConfusionGas::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ConfusionGas",
	ConfusionGas);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
