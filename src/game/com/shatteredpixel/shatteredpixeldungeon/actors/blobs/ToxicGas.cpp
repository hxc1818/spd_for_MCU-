// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// ToxicGas (SPN v4.0.3), implementation. ToxicGas.h owns the scope and the
// guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";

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

// Messages class chain: ToxicGas -> Blob -> Actor -> java.lang.Object.
// Blob.h has no messageClass() seam and is not edited by this batch.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kToxicGasClass{kName, &kBlobClass};

}  // namespace

// Java: @Override protected void evolve() (:36-56).
void ToxicGas::evolve() {
	Blob::evolve();

	levels::Level& level = currentLevel("ToxicGas::evolve");
	const int32_t damage = 1 + Dungeon::scalingDepth() / 5;
	const int32_t width = level.width();

	Char* ch;
	int32_t cell;

	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			cell = i + j * width;
			if (javaGet(cur, cell, "ToxicGas::evolve") > 0 &&
			    (ch = Actor::findChar(cell)) != nullptr) {
				// Java: !ch.isImmune(this.getClass()) and
				// ch.damage(damage, this). DamageSource carries the class
				// name of this blob, which is exactly src.getClass().
				if (!ch->isImmune(Char::DamageSource(kName))) {
					ch->damage(damage, Char::DamageSource(kName));
				}
			}
		}
	}
}

// Java: @Override public void use( BlobEmitter emitter ) (:58-63).
void ToxicGas::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"ToxicGas::use: emitter is null (Java NPE'd at emitter.pour, "
			"ToxicGas.java:62)");
	}
	// Java: emitter.pour( Speck.factory( Speck.TOXIC ), 0.4f );
	spd::throwJavaException(
		"UnsupportedOperationException",
		"ToxicGas::use: com.shatteredpixel.shatteredpixeldungeon.effects."
		"BlobEmitter::pour and effects.Speck are not ported (ToxicGas.java:"
		"62)");
}

// Java: @Override public String tileDesc() (:65-68).
spd::String ToxicGas::tileDesc() {
	return messages::Messages::get(&kToxicGasClass, "desc");
}

// Java: @Override public void onDeath() (:70-77). ToxicGas implements
// Hero.Doom, whose interface is not ported; the body's three calls need
// unported classes, so it refuses loudly instead of dropping the death
// handling.
void ToxicGas::onDeath() {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"ToxicGas::onDeath: Hero.Doom is not ported, and the body needs "
		"Badges.validateDeathFromGas, Dungeon.fail and GLog.n "
		"(ToxicGas.java:73-76)");
}

const char* ToxicGas::javaClassName() const {
	return kName;
}

bool ToxicGas::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas",
	ToxicGas);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
