// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// StenchGas (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   StenchGas.java (79 lines): the fetid gas blob.
//
// PORTED:
//   * evolve() (:38-66) -- the base diffusion followed by
//     `Buff.prolong(ch, Paralysis.class, Paralysis.DURATION / 5)` on every
//     occupied, non-immune cell. The FetidRat quest-score penalty
//     (`Statistics.questScores[0] -= 100`) is ported for the hero check; it
//     can only fire once a FetidRat exists in level.mobs.
//   * tileDesc() (:75-78) -- the "desc" message.
//
// GUARDED (loud, never a silent state change):
//   * use(BlobEmitter) (:68-73): effects.BlobEmitter and effects.Speck are
//     NOT ported (Speck.factory(Speck.STENCH)).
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

class StenchGas : public Blob {
public:
	// Java: @Override public void use( BlobEmitter emitter ) (:68-73).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:75-78).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:38-66).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
