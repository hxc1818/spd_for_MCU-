// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Inferno (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   Inferno.java (98 lines): the raging-fire blob.
//
// PORTED:
//   * evolve() (:32-84) -- the base diffusion, then for every cell of the
//     area grown by one: clear Fire and Freezing, bow out on a Blizzard cell
//     (clearing it and zeroing this cell's cur/off), burn the cell, destroy a
//     flamable tile (with GameScene.updateMap + Dungeon.observe), and re-seed
//     Fire(4) into a flamable neighbour of a live cell when that cell has no
//     fire yet.
//   * tileDesc() (:93-96) -- the "desc" message.
//
// GUARDED (loud, never a silent state change):
//   * use(BlobEmitter) (:86-91): effects.BlobEmitter, effects.Speck and
//     Speck.INFERNO are NOT ported (emitter.pour).
//
// CROSS-BLOB INTERACTIONS: Fire, Freezing and Blizzard ARE ported. evolve()
// needs the Blob base surface (volume, cur, clear), the static Fire::burn and
// Blob::seed, so each blob is also looked up by its dotted registry name --
// the same seam Fire.cpp uses for Freezing. The kLinkFire/kLinkFreezing/
// kLinkBlizzard thunks keep those translation units (and their
// SPD_REGISTER_CLASS initializers) in a static archive.
//
// GameScene.add(Blob) is not in the M1 GameScene port: its scheduler half is
// Actor::add and its sprite half is rendering-only (DM200.cpp's addGas note).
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

class Inferno : public Blob {
public:
	// Java: @Override public void use( BlobEmitter emitter ) (:86-91).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:93-96).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:32-84).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
