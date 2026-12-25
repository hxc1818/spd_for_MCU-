// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// SmokeScreen (SPN v4.0.3), implementation. SmokeScreen.h owns the scope and
// the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/SmokeScreen.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SmokeScreen";

// Messages class chain: SmokeScreen -> Blob -> Actor -> java.lang.Object.
// Blob.h has no messageClass() seam and is not edited by this batch.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kSmokeScreenClass{kName, &kBlobClass};

}  // namespace

// Java: @Override public void use( BlobEmitter emitter ) (:30-34).
void SmokeScreen::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"SmokeScreen::use: emitter is null (Java NPE'd at emitter.pour, "
			"SmokeScreen.java:33)");
	}
	// Java: emitter.pour( Speck.factory( Speck.SMOKE ), 0.1f );
	emitter->pour(effects::Speck::factory(effects::Speck::SMOKE), 0.1f);
}

// Java: @Override public String tileDesc() (:36-39).
spd::String SmokeScreen::tileDesc() {
	return messages::Messages::get(&kSmokeScreenClass, "desc");
}

const char* SmokeScreen::javaClassName() const {
	return kName;
}

bool SmokeScreen::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SmokeScreen",
	SmokeScreen);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
