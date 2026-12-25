// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// CorrosiveGas (SPN v4.0.3), implementation. CorrosiveGas.h owns the scope
// and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/CorrosiveGas.h"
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corrosion.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";
// Corrosion IS ported; this is its registry/message identity.
const char* const kCorrosionName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion";

// Java: private static final String STRENGTH = "strength"; (:77) /
// private static final String SOURCE = "source"; (:78). Save keys.
const char* const STRENGTH = "strength";
const char* const SOURCE = "source";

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

// Buff::affect<Corrosion>() reaches Corrosion through the registry, and the
// blob only names it as a string plus the template argument. A static
// library would drop Corrosion.cpp.obj (and its SPD_REGISTER_CLASS
// initializer) unless some TU references one of its symbols; set() below does,
// and this never-called thunk keeps the dependency explicit for the day that
// call moves. The volatile read in evolve() stops the optimiser from
// discarding it -- GrippingTrap's kLinkCripple pattern.
spd::Ref<buffs::Corrosion> (*volatile const kLinkCorrosion)() = []() {
	return spd::makeRef<buffs::Corrosion>();
};

// Messages class chain: CorrosiveGas -> Blob -> Actor -> java.lang.Object.
// Blob.h has no messageClass() seam and is not edited by this batch.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kCorrosiveGasClass{kName, &kBlobClass};

}  // namespace

// Java: @Override protected void evolve() (:42-63).
void CorrosiveGas::evolve() {
	Blob::evolve();

	if (volume == 0) {
		strength = 0;
		source = nullptr;
	} else {
		levels::Level& level = currentLevel("CorrosiveGas::evolve");
		const int32_t width = level.width();

		Char* ch;
		int32_t cell;

		for (int32_t i = area.left; i < area.right; i++) {
			for (int32_t j = area.top; j < area.bottom; j++) {
				cell = i + j * width;
				if (javaGet(cur, cell, "CorrosiveGas::evolve") > 0 &&
				    (ch = Actor::findChar(cell)) != nullptr) {
					// Java: if (!ch.isImmune(this.getClass()))
					//     Buff.affect(ch, Corrosion.class)
					//         .set(2f, strength, source);
					// DamageSource carries this blob's class name, exactly
					// src.getClass(); the char is Ref-owned, so its shared
					// reference is the one Buff::affect needs.
					if (!ch->isImmune(Char::DamageSource(kName))) {
						buffs::Buff::affect<buffs::Corrosion>(
							ch->shared_from_this(), kCorrosionName)
							->set(2.0f, strength, source);
					}
				}
			}
		}
	}

	// Linker anchor, not a call: see kLinkCorrosion.
	(void)kLinkCorrosion;
}

// Java: public CorrosiveGas setStrength( int str ) (:65-67).
CorrosiveGas& CorrosiveGas::setStrength(int32_t str) {
	return setStrength(str, nullptr);
}

// Java: public CorrosiveGas setStrength( int str, Class source ) (:69-75) --
// only a stronger setting wins, and it replaces the source too.
CorrosiveGas& CorrosiveGas::setStrength(int32_t str, const spd::Class* source) {
	if (str > strength) {
		strength = str;
		this->source = source;
	}
	return *this;
}

// Java: @Override public void storeInBundle( Bundle bundle ) (:87-92).
void CorrosiveGas::storeInBundle(spd::Bundle& bundle) const {
	Blob::storeInBundle(bundle);
	bundle.putInt(STRENGTH, strength);
	bundle.putClass(SOURCE, source);
}

// Java: @Override public void restoreFromBundle( Bundle bundle ) (:80-85).
void CorrosiveGas::restoreFromBundle(spd::Bundle& bundle) {
	Blob::restoreFromBundle(bundle);
	strength = bundle.getInt(STRENGTH);
	source = bundle.getClass(SOURCE);
}

// Java: @Override public void use( BlobEmitter emitter ) (:94-99).
void CorrosiveGas::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"CorrosiveGas::use: emitter is null (Java NPE'd at emitter.pour, "
			"CorrosiveGas.java:98)");
	}
	// Java: emitter.pour( Speck.factory(Speck.CORROSION), 0.4f );
	emitter->pour(effects::Speck::factory(effects::Speck::CORROSION), 0.4f);
}

// Java: @Override public String tileDesc() (:101-104).
spd::String CorrosiveGas::tileDesc() {
	return messages::Messages::get(&kCorrosiveGasClass, "desc");
}

const char* CorrosiveGas::javaClassName() const {
	return kName;
}

bool CorrosiveGas::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas",
	CorrosiveGas);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
