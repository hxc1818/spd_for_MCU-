// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Regrowth (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   Regrowth.java (81 lines): the overgrowth blob.
//
// PORTED:
//   * evolve() (:37-73) -- the base diffusion followed by the per-cell growth
//     when volume > 0: EMPTY/EMBERS/EMPTY_DECO become GRASS (or HIGH_GRASS at
//     cur > 9 with no char), GRASS/FURROWED_GRASS become HIGH_GRASS at
//     cur > 9 with no plant and no char, the terrain write goes through
//     Level.set + GameScene.updateMap, and a char on off > 1 gets Roots for
//     TICK. The final Dungeon.observe() is Java's.
//   * use(BlobEmitter) (:75-80) is GUARDED: effects.BlobEmitter and
//     effects.particles.LeafParticle are NOT ported.
//
// Regrowth.java has no tileMessageName/tileDesc override, so the port keeps
// Blob's default (the empty String stands for Java's null).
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

class Regrowth : public Blob {
public:
	// Java: @Override public void use( BlobEmitter emitter ) (:75-80).
	void use(effects::BlobEmitter* emitter) override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:37-73).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
