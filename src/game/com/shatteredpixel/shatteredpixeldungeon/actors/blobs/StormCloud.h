// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// StormCloud (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   StormCloud.java (72 lines): the rain blob.
//
// PORTED:
//   * evolve() (:33-59) -- the base diffusion followed by the per-cell rain:
//     the cell becomes water (Level.setCellToWater(true, cell)), any Fire blob
//     on it is cleared, and a FIERY, non-immune char takes
//     1 + scalingDepth/5 damage.
//   * tileDesc() (:67-70) -- the "desc" message.
//
// GUARDED (loud, never a silent state change):
//   * use(BlobEmitter) (:61-65): effects.BlobEmitter and effects.Speck are
//     NOT ported (Speck.factory(Speck.STORM)).
//
// CROSS-BLOB INTERACTION: Fire IS ported, and the interaction only needs the
// Blob base surface (volume, cur, clear), so Fire is looked up by its dotted
// registry name and talked to as a Blob -- the same seam Fire.cpp uses for
// Freezing. A kLinkFire thunk keeps Fire.cpp in a static archive.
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

class StormCloud : public Blob {
public:
	// Java: @Override public void use( BlobEmitter emitter ) (:61-65).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:67-70).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:33-59).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
