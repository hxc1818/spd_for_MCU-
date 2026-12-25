// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Freezing (SPN v4.0.3), implementation. Freezing.h owns the scope and the
// guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SnowParticle.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/MagicalFireRoom.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
// Fire IS ported, but evolve()/affect() only need the Blob surface from it
// (volume, cur, clear), so both blobs are looked up by registry name -- the
// same seam Fire.cpp uses for Freezing.
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
// MagicalFireRoom$EternalFire is NOT ported; it extends Blob in Java, so the
// same by-name Blob seam handles it whenever a port exists.
const char* const kEternalFireName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"MagicalFireRoom$EternalFire";
// Frost and Chill ARE ported; these are their registry/message identities.
const char* const kFrostName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
const char* const kChillName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";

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

// Returns the stored value so `volume += (off[cell] = ...)` keeps Java's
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

// Java boolean[] access (water/heroFOV) throws AIOOBE out of range.
bool boolAt(const watabou::utils::BoolArray& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// Fire, Chill and Frost are reached through the registry and Buff::affect/
// prolong templates, and named here only as strings plus compile-time
// constants. A static library would drop Fire.cpp.obj / Chill.cpp.obj /
// Frost.cpp.obj (and their SPD_REGISTER_CLASS initializers) unless some TU
// references one of their symbols; these never-called thunks supply the
// missing references: constructing one names its constructor. The volatile
// reads below stop the optimiser from discarding them -- GrippingTrap's
// kLinkCripple pattern.
spd::Ref<Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<Fire>();
};
spd::Ref<buffs::Chill> (*volatile const kLinkChill)() = []() {
	return spd::makeRef<buffs::Chill>();
};
spd::Ref<buffs::Frost> (*volatile const kLinkFrost)() = []() {
	return spd::makeRef<buffs::Frost>();
};
// MagicalFireRoom$EternalFire is looked up by name in affect() below; its
// registration lives in MagicalFireRoom.cpp, which no test links otherwise.
spd::Ref<levels::rooms::special::MagicalFireRoom::EternalFire> (
	*volatile const kLinkEternalFire)() = []() {
	return spd::makeRef<levels::rooms::special::MagicalFireRoom::EternalFire>();
};

// Messages class chain: Freezing -> Blob -> Actor -> java.lang.Object.
// Blob.h has no messageClass() seam and is not edited by this batch.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kFreezingClass{kName, &kBlobClass};

}  // namespace

// Java: @Override protected void evolve() (:39-66). No super.evolve(): the
// freezing field has its own diffusion-free decay.
void Freezing::evolve() {
	levels::Level& level = currentLevel("Freezing::evolve");
	const int32_t width = level.width();

	int32_t cell;

	// Java: Fire fire = (Fire)Dungeon.level.blobs.get( Fire.class );
	// The cast is unnecessary in the port: every entry of level.blobs is a
	// Blob and the base surface is all evolve() uses.
	spd::Ref<Blob> fire;
	if (const spd::Class* const fireClass = spd::findClass(kFireName)) {
		fire = level.blobs.get(fireClass);
	}

	// Linker anchor, not a call: see kLinkFire.
	(void)kLinkFire;

	for (int32_t i = area.left - 1; i <= area.right; i++) {
		for (int32_t j = area.top - 1; j <= area.bottom; j++) {
			cell = i + j * width;
			if (javaGet(cur, cell, "Freezing::evolve") > 0) {
				if (fire != nullptr && fire->volume > 0 &&
				    javaGet(fire->cur, cell, "Freezing::evolve(fire)") > 0) {
					fire->clear(cell);
					javaSet(off, cell, 0, "Freezing::evolve(fire)");
					javaSet(cur, cell, 0, "Freezing::evolve(fire)");
					continue;
				}

				freeze(cell);

				volume += javaSet(
					off, cell,
					javaGet(cur, cell, "Freezing::evolve") - 1,
					"Freezing::evolve");
			} else {
				javaSet(off, cell, 0, "Freezing::evolve");
			}
		}
	}
}

// Java: public static void freeze( int cell ) (:68-94).
void Freezing::freeze(int32_t cell) {
	levels::Level& level = currentLevel("Freezing::freeze");

	Char* const ch = Actor::findChar(cell);
	if (ch != nullptr && !ch->isImmune(Char::DamageSource(kName))) {
		if (ch->buff(kFrostName) != nullptr) {
			// Java: Buff.affect(ch, Frost.class, 2f);
			buffs::Buff::affect<buffs::Frost>(ch->shared_from_this(),
			                                 kFrostName, 2.0f);
		} else {
			const spd::Ref<buffs::Buff> chill = ch->buff(kChillName);
			float turnsToAdd =
				boolAt(level.water, cell, "Freezing::freeze") ? 5.0f : 3.0f;
			if (chill != nullptr) {
				// Java: chillToCap /= ch.resist(Chill.class); -- the port's
				// resist takes the effect instance, so the exact Chill
				// buff in hand answers the isAssignableFrom question.
				float chillToCap = buffs::Chill::DURATION - chill->cooldown();
				chillToCap /= ch->resist(*chill);
				turnsToAdd = spd::Math::min(turnsToAdd, chillToCap);
			}
			if (turnsToAdd > 0.0f) {
				// Java: Buff.affect(ch, Chill.class, turnsToAdd);
				buffs::Buff::affect<buffs::Chill>(ch->shared_from_this(),
				                                 kChillName, turnsToAdd);
			}
			if (chill != nullptr &&
			    chill->cooldown() >= buffs::Chill::DURATION &&
			    !ch->isImmune(Char::DamageSource(kFrostName))) {
				// Java: Buff.affect(ch, Frost.class, Frost.DURATION);
				buffs::Buff::affect<buffs::Frost>(ch->shared_from_this(),
				                                 kFrostName,
				                                 buffs::Frost::DURATION);
			}
		}
	}

	const spd::Ref<items::Heap> heap = level.heaps.get(cell);
	if (heap != nullptr) {
		heap->freeze();
	}

	// Linker anchors, not calls: see kLinkChill/kLinkFrost.
	(void)kLinkChill;
	(void)kLinkFrost;
}

// Java: public static boolean affect( int cell ) (:108-140) -- the legacy
// single-cell entry point from before Freezing was a proper blob.
bool Freezing::affect(int32_t cell) {
	levels::Level& level = currentLevel("Freezing::affect");

	Char* const ch = Actor::findChar(cell);
	if (ch != nullptr) {
		if (boolAt(level.water, ch->pos, "Freezing::affect")) {
			// Java: Buff.prolong(ch, Frost.class, Frost.DURATION * 3);
			buffs::Buff::prolong<buffs::Frost>(
				ch->shared_from_this(), kFrostName,
				buffs::Frost::DURATION * 3.0f);
		} else {
			// Java: Buff.prolong(ch, Frost.class, Frost.DURATION);
			buffs::Buff::prolong<buffs::Frost>(
				ch->shared_from_this(), kFrostName, buffs::Frost::DURATION);
		}
	}

	if (const spd::Class* const fireClass = spd::findClass(kFireName)) {
		const spd::Ref<Blob> fire = level.blobs.get(fireClass);
		if (fire != nullptr && fire->volume > 0) {
			fire->clear(cell);
		}
	}

	// Linker anchor, not a call: see kLinkFire.
	(void)kLinkFire;
	(void)kLinkEternalFire;

	if (const spd::Class* const eternalFireClass =
	        spd::findClass(kEternalFireName)) {
		const spd::Ref<Blob> eternalFire = level.blobs.get(eternalFireClass);
		if (eternalFire != nullptr && eternalFire->volume > 0) {
			eternalFire->clear(cell);
		}
	}

	const spd::Ref<items::Heap> heap = level.heaps.get(cell);
	if (heap != nullptr) {
		heap->freeze();
	}

	if (boolAt(level.heroFOV, cell, "Freezing::affect")) {
		// Java: CellEmitter.get( cell ).start( SnowParticle.FACTORY, 0.2f, 6 );
		if (watabou::noosa::particles::Emitter* const e =
		        effects::CellEmitter::get(cell)) {
			e->start(effects::particles::SnowParticle::FACTORY, 0.2f, 6);
		}
	}
	return false;
}

// Java: @Override public void use( BlobEmitter emitter ) (:96-100).
void Freezing::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.start(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"Freezing::use: emitter is null (Java NPE'd at emitter.start, "
			"Freezing.java:99)");
	}
	// Java: emitter.start( SnowParticle.FACTORY, 0.05f, 0 );
	emitter->start(effects::particles::SnowParticle::FACTORY, 0.05f, 0);
}

// Java: @Override public String tileDesc() (:102-105).
spd::String Freezing::tileDesc() {
	return messages::Messages::get(&kFreezingClass, "desc");
}

const char* Freezing::javaClassName() const {
	return kName;
}

bool Freezing::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing",
	Freezing);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
