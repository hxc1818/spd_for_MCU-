// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// SmokeScreen (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   SmokeScreen.java (41 lines): the opaque smoke blob.
//
// PORTED:
//   * tileDesc() (:36-39) -- the "desc" message.
//
// GUARDED (loud, never a silent state change):
//   * use(BlobEmitter) (:30-34): effects.BlobEmitter and effects.Speck are
//     NOT ported (Speck.factory(Speck.SMOKE)).
//
// The Blob.h seam note: Blob has no messageClass() virtual, so the "desc"
// lookup uses a file-local messages::MessageClass chain in the .cpp; Blob.h
// is deliberately not edited by this batch.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

class SmokeScreen : public Blob {
public:
	// Java: @Override public void use( BlobEmitter emitter ) (:30-34).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:36-39).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
