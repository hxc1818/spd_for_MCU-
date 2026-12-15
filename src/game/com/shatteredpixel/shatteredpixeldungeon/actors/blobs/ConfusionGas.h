// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// ConfusionGas (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   ConfusionGas.java (65 lines): the vertigo gas blob.
//
// PORTED:
//   * evolve() (:35-52) -- the base diffusion followed by
//     `Buff.prolong(ch, Vertigo.class, 2)` on every occupied, non-immune cell.
//     Vertigo IS ported, so the effect is real.
//   * tileDesc() (:61-64) -- the "desc" message.
//
// GUARDED (loud, never a silent state change):
//   * use(BlobEmitter) (:54-59): effects.BlobEmitter and effects.Speck are
//     NOT ported (Speck.factory(Speck.CONFUSION, true)).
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

class ConfusionGas : public Blob {
public:
	// Java: @Override public void use( BlobEmitter emitter ) (:54-59).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:61-64).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:35-52).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
