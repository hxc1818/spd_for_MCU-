// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Blizzard (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   Blizzard.java (76 lines): the icy counterpart of Inferno.
//
// PORTED:
//   * evolve() (:31-62) -- the base diffusion, then for every live cell in
//     the (possibly grown) area: clear Fire and Freezing, bow out on an
//     Inferno cell (clearing it and zeroing this cell's cur/off), otherwise
//     call Freezing.freeze(cell) TWICE.
//   * tileDesc() (:70-73) -- the "desc" message.
//
// GUARDED (loud, never a silent state change):
//   * use(BlobEmitter) (:64-68): effects.BlobEmitter, effects.Speck and
//     Speck.BLIZZARD are NOT ported (emitter.pour).
//
// CROSS-BLOB INTERACTIONS: Fire, Freezing and Inferno ARE ported. evolve()
// only needs the Blob base surface from Fire/Inferno (volume, cur, clear) and
// the static Freezing::freeze, so all three are also looked up by their
// dotted registry names -- the same seam Fire.cpp uses for Freezing. The
// kLinkFire/kLinkFreezing/kLinkInferno thunks keep those translation units
// (and their SPD_REGISTER_CLASS initializers) in a static archive.
//
// The Blob.h seam note: Blob has no messageClass() virtual, so the "desc"
// lookup uses a file-local messages::MessageClass chain in the .cpp; Blob.h
// is deliberately not edited by this batch.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

class Blizzard : public Blob {
public:
	// Java: @Override public void use( BlobEmitter emitter ) (:64-68).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:70-73).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:31-62).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
