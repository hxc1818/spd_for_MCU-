// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Freezing (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   Freezing.java (141 lines): the frigid-air blob.
//
// PORTED:
//   * evolve() (:39-66) -- the whole field update. Unlike the other gases it
//     does NOT call super.evolve(): it walks the area grown by one cell,
//     douses Fire on occupied cells, calls freeze(cell), decays each cell by
//     one and accumulates volume.
//   * freeze(int) (:68-94) -- the char effect (Frost refresh, Chill with the
//     water-dependent 5/3 turns and the Chill cap by resistance, the
//     Frost-at-cap promotion) and the Heap freeze.
//   * affect(int) (:108-140) -- the legacy single-cell entry point: Frost
//     prolong (x3 on water), Fire/EternalFire douse, Heap freeze and the
//     visibility result.
//   * tileDesc() (:102-105) -- the "desc" message.
//
// GUARDED (loud, never a silent state change):
//   * use(BlobEmitter) (:96-100): effects.BlobEmitter and
//     effects.particles.SnowParticle are NOT ported (emitter.start).
//   * affect()'s visible branch (:134-136): effects.CellEmitter and
//     SnowParticle are NOT ported; the branch refuses only when heroFOV is
//     true, exactly where Java would touch the emitter, and returns false
//     otherwise exactly like Java.
//
// CROSS-BLOB INTERACTIONS: Fire IS ported, but the interaction only needs the
// Blob base surface (volume, cur, clear), so both Fire and the unported
// MagicalFireRoom$EternalFire are looked up by their dotted registry names
// and talked to as Blob -- the same seam Fire.cpp already uses for Freezing.
// A future EternalFire port needs no edit here.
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

class Freezing : public Blob {
public:
	// Java: public static void freeze( int cell ) (:68-94).
	static void freeze(int32_t cell);

	// Java: public static boolean affect( int cell ) (:108-140).
	static bool affect(int32_t cell);

	// Java: @Override public void use( BlobEmitter emitter ) (:96-100).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:102-105).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:39-66).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
