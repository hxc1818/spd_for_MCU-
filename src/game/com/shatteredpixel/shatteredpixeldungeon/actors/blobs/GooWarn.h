// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// GooWarn (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   GooWarn.java (85 lines): the cosmetic Goo warning blob.
//
// PORTED:
//   * the instance initializer (:35-38): `actPriority = MOB_PRIO + 1`, so the
//     warning acts just before the Goo.
//   * evolve() (:42-58) -- NO super.evolve(): each cell of the area decays by
//     one into off, and off's positive values are summed into volume.
//   * seed(Level, int, int) (:61-72) -- the non-stacking seed: only raises a
//     cell to `amount` (never lowers it) and unions the cell into the area.
//   * tileDesc() (:80-83) -- the "desc" message.
//   * use(BlobEmitter) (:74-78): emitter.pour(GooParticle.FACTORY, 0.03f) --
//     Wave 60 ports GooParticle (effects/GooParticle.*), so the pour is real;
//     a null emitter is Java's NPE and refuses loudly.
//
// Java's `protected int pos;` (:40) is declared but never read; the port
// keeps the field for a faithful diff.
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

class GooWarn : public Blob {
public:
	// Java's instance initializer (:35-38).
	GooWarn();

	// Java: @Override public void seed( Level level, int cell, int amount )
	// (:61-72).
	void seed(levels::Level& level, int32_t cell, int32_t amount) override;

	// Java: @Override public void use( BlobEmitter emitter ) (:74-78).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:80-83).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: protected int pos; (:40) -- declared, never used by GooWarn.java.
	int32_t pos = 0;

	// Java: @Override protected void evolve() (:42-58).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
