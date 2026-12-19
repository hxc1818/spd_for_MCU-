// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// GooWarn (SPN v4.0.3), implementation. GooWarn.h owns the scope and the
// guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/GooWarn.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/GooParticle.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.GooWarn";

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

// Messages class chain: GooWarn -> Blob -> Actor -> java.lang.Object.
// Blob.h has no messageClass() seam and is not edited by this batch.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kGooWarnClass{kName, &kBlobClass};

}  // namespace

// Java's instance initializer (:35-38): act just before the Goo.
GooWarn::GooWarn() {
	actPriority_ = Actor::MOB_PRIO + 1;
}

// Java: @Override protected void evolve() (:42-58). No super.evolve(): this
// blob only fades out, it never diffuses.
void GooWarn::evolve() {
	levels::Level& level = currentLevel("GooWarn::evolve");
	const int32_t width = level.width();

	int32_t cell;

	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			cell = i + j * width;
			// Java: off[cell] = cur[cell] > 0 ? cur[cell] - 1 : 0;
			const int32_t curValue = javaGet(cur, cell, "GooWarn::evolve");
			javaSet(off, cell, curValue > 0 ? curValue - 1 : 0,
			        "GooWarn::evolve");

			const int32_t offValue = javaGet(off, cell, "GooWarn::evolve");
			if (offValue > 0) {
				volume += offValue;
			}
		}
	}
}

// Java: @Override public void seed( Level level, int cell, int amount )
// (:61-72).
void GooWarn::seed(levels::Level& level, int32_t cell, int32_t amount) {
	if (cur.empty()) {
		cur.assign(static_cast<size_t>(level.length()), 0);
	}
	if (off.empty()) {
		off.assign(cur.size(), 0);
	}

	// Java: int toAdd = amount - cur[cell];
	const int32_t toAdd = amount - javaGet(cur, cell, "GooWarn::seed");
	if (toAdd > 0) {
		// Java: cur[cell] += toAdd; volume += toAdd;
		javaSet(cur, cell, javaGet(cur, cell, "GooWarn::seed") + toAdd,
		        "GooWarn::seed");
		volume += toAdd;
	}

	const int32_t width = level.width();
	if (width == 0) {
		// Java: cell % width throws ArithmeticException.
		spd::throwJavaException("ArithmeticException",
		                        "GooWarn::seed: level width is 0");
	}
	area.unionWith(cell % width, cell / width);
}

// Java: @Override public void use( BlobEmitter emitter ) (:74-78).
void GooWarn::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"GooWarn::use: emitter is null (Java NPE'd at emitter.pour, "
			"GooWarn.java:77)");
	}
	// Java: emitter.pour( GooSprite.GooParticle.FACTORY, 0.03f );
	// GooParticle is effects::GooParticle in the port (see its header).
	emitter->pour(effects::GooParticle::FACTORY, 0.03f);
}

// Java: @Override public String tileDesc() (:80-83).
spd::String GooWarn::tileDesc() {
	return messages::Messages::get(&kGooWarnClass, "desc");
}

const char* GooWarn::javaClassName() const {
	return kName;
}

bool GooWarn::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.GooWarn", GooWarn);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
