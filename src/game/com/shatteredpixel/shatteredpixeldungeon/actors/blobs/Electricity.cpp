// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Electricity (SPN v4.0.3), implementation. Electricity.h owns the scope and
// the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";
// Paralysis IS ported; this is its registry/message identity.
const char* const kParalysisName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
// Wand and MagesStaff ARE ported; these are the `instanceof` identities the
// heap branch asks about.
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kMagesStaffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff";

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

// Java boolean[] access (water) throws AIOOBE out of range.
bool boolAt(const watabou::utils::BoolArray& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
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

// Messages class chain: Electricity -> Blob -> Actor -> java.lang.Object.
// Blob.h has no messageClass() seam and is not edited by this batch.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kElectricityClass{kName, &kBlobClass};

}  // namespace

// Java's instance initializer (:42-45): acts after mobs, so they get a
// chance to resist paralysis.
Electricity::Electricity() {
	actPriority_ = Actor::MOB_PRIO - 1;
}

// Java: @Override protected void evolve() (:49-103). Unlike the gases it does
// NOT call super.evolve(): it spreads over water and shocks in one update.
void Electricity::evolve() {
	levels::Level& level = currentLevel("Electricity::evolve");
	water = &level.water;
	const int32_t width = level.width();

	int32_t cell;

	// spread first..
	for (int32_t i = area.left - 1; i <= area.right; i++) {
		for (int32_t j = area.top - 1; j <= area.bottom; j++) {
			cell = i + j * width;
			if (javaGet(cur, cell, "Electricity::evolve") > 0) {
				spreadFromCell(cell, javaGet(cur, cell, "Electricity::evolve"));
			}
		}
	}

	// ..then decrement/shock
	for (int32_t i = area.left - 1; i <= area.right; i++) {
		for (int32_t j = area.top - 1; j <= area.bottom; j++) {
			cell = i + j * width;
			if (javaGet(cur, cell, "Electricity::evolve") > 0) {
				Char* const ch = Actor::findChar(cell);
				// Java: ch != null && !ch.isImmune(this.getClass())
				if (ch != nullptr &&
				    !ch->isImmune(Char::DamageSource(kName))) {
					if (ch->buff(kParalysisName) == nullptr) {
						// Java: Buff.prolong(ch, Paralysis.class, cur[cell]);
						buffs::Buff::prolong<buffs::Paralysis>(
							ch->shared_from_this(), kParalysisName,
							static_cast<float>(javaGet(
								cur, cell, "Electricity::evolve")));
					}
					if (javaGet(cur, cell, "Electricity::evolve") % 2 == 1) {
						// Java: ch.damage(Math.round(Random.Float(
						//     2 + Dungeon.scalingDepth() / 5f)), this);
						const int32_t dmg = spd::Math::round(
							watabou::utils::Random::Float(
								2.0f + static_cast<float>(
									       Dungeon::scalingDepth()) /
									       5.0f));
						ch->damage(dmg, Char::DamageSource(kName));
						if (!ch->isAlive() && ch == Dungeon::heroChar()) {
							// Java: Dungeon.fail(this);
							//       GLog.n(Messages.get(this, "ondeath"));
							Dungeon::fail(spd::findClass(kName));
							utils::GLog::n(messages::Messages::get(
								&kElectricityClass, "ondeath"));
						}
					}
				}

				const spd::Ref<items::Heap> h = level.heaps.get(cell);
				if (h != nullptr) {
					const spd::Ref<items::Item> toShock = h->peek();
					// Java's `instanceof` is false for null.
					if (toShock != nullptr &&
					    toShock->isInstanceOf(kWandName)) {
						static_cast<items::wands::Wand*>(toShock.get())
							->gainCharge(0.333f);
					} else if (toShock != nullptr &&
					           toShock->isInstanceOf(kMagesStaffName)) {
						static_cast<items::weapon::melee::MagesStaff*>(
							toShock.get())
							->gainCharge(0.333f);
					}
				}

				// Java: off[cell] = cur[cell] - 1; volume += off[cell];
				volume += javaSet(off, cell,
				                  javaGet(cur, cell, "Electricity::evolve") - 1,
				                  "Electricity::evolve");
			} else {
				javaSet(off, cell, 0, "Electricity::evolve");
			}
		}
	}

	// Linker anchor, not a call: see kLinkParalysis.
	(void)kLinkParalysis;
}

// Java: private void spreadFromCell( int cell, int power ) (:105-116).
void Electricity::spreadFromCell(int32_t cell, int32_t power) {
	levels::Level& level = currentLevel("Electricity::spreadFromCell");
	const int32_t width = level.width();

	if (javaGet(cur, cell, "Electricity::spreadFromCell") == 0) {
		if (width == 0) {
			// Java: cell % width throws ArithmeticException.
			spd::throwJavaException(
				"ArithmeticException",
				"Electricity::spreadFromCell: level width is 0");
		}
		area.unionWith(cell % width, cell / width);
	}
	const int32_t old = javaGet(cur, cell, "Electricity::spreadFromCell");
	javaSet(cur, cell, old > power ? old : power, "Electricity::spreadFromCell");

	for (const int32_t c : watabou::utils::PathFinder::NEIGHBOURS4) {
		const int32_t n = cell + c;
		// Java: if (water[cell + c] && cur[cell + c] < power)
		if (boolAt(*water, n, "Electricity::spreadFromCell") &&
		    javaGet(cur, n, "Electricity::spreadFromCell") < power) {
			spreadFromCell(n, power);
		}
	}
}

// Java: @Override public void use( BlobEmitter emitter ) (:118-122).
void Electricity::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.start(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"Electricity::use: emitter is null (Java NPE'd at emitter.start, "
			"Electricity.java:121)");
	}
	// Java: emitter.start( SparkParticle.FACTORY, 0.05f, 0 );
	emitter->start(effects::particles::SparkParticle::FACTORY, 0.05f, 0);
}

// Java: @Override public String tileDesc() (:124-127).
spd::String Electricity::tileDesc() {
	return messages::Messages::get(&kElectricityClass, "desc");
}

const char* Electricity::javaClassName() const {
	return kName;
}

bool Electricity::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity",
	Electricity);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
