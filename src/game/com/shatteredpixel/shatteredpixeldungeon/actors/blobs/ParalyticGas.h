// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// ParalyticGas (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   ParalyticGas.java (69 lines): the paralysis gas blob.
//
// PORTED:
//   * the instance initializer (:35-38): `actPriority = MOB_PRIO - 1`, so the
//     gas acts after mobs and gives them a chance to resist.
//   * evolve() (:40-56) -- the base diffusion followed by
//     `Buff.prolong(ch, Paralysis.class, Paralysis.DURATION)` on every
//     occupied, non-immune cell. Paralysis IS ported, so the effect is real.
//   * tileDesc() (:65-68) -- the "desc" message.
//
// GUARDED (loud, never a silent state change):
//   * use(BlobEmitter) (:58-63): effects.BlobEmitter and effects.Speck are
//     NOT ported (Speck.factory(Speck.PARALYSIS)).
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

class ParalyticGas : public Blob {
public:
	// Java's instance initializer (:35-38).
	ParalyticGas();

	// Java: @Override public void use( BlobEmitter emitter ) (:58-63).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:65-68).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:40-56).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
