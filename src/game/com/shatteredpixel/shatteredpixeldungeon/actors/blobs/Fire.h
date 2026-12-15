// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Fire (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   Fire.java (126 lines): the flammable-field blob.
//
// PORTED:
//   * evolve() (:38-97) -- the whole field update: the freezing
//     interaction, per-cell burning, decay by one, terrain destruction and
//     re-ignition of flammable neighbours with the area union.
//   * burn(int) (:99-114) -- the char/heap/plant ignite cascade, as far as
//     the ported world goes (see below).
//   * tileDesc() (:122-125) -- the "desc" message.
//
// GUARDED (loud, never a silent state change):
//   * burn()'s `Buff.affect(ch, Burning.class).reignite(ch)` (:102): the
//     Burning buff is NOT ported. Refused only when a non-immune char is
//     actually standing on the cell, exactly where Java would touch it.
//   * use(BlobEmitter) (:116-120): effects.BlobEmitter and
//     effects.particles.FlameParticle are NOT ported. The emitter pointer is
//     still stored by Blob::use, and a null emitter keeps Java's NPE.
//
// FREEZING: Freezing.java is not ported, but the interaction only needs the
// Blob base surface (volume, cur, clear), so evolve() looks the Freezing
// registry entry up by its dotted name and talks to it as a Blob. With no
// Freezing instance (the only representable state today) Java's `freeze ==
// null` branch is taken verbatim; a future Freezing port needs no edit here.
//
// The Blob.h seam note: Blob has no messageClass() virtual, so each concrete
// blob owns a file-local messages::MessageClass chain in its .cpp and
// tileDesc() resolves the "desc" key through it. Blob.h is deliberately not
// edited by this batch.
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

class Fire : public Blob {
public:
	// Java: public static void burn( int pos ) (:99-114).
	static void burn(int32_t pos);

	// Java: @Override public void use( BlobEmitter emitter ) (:116-120).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:122-125).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:38-97).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
