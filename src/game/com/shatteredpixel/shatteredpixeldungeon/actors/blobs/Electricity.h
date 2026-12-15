// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Electricity (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   Electricity.java (129 lines): the electrified-water blob.
//
// PORTED:
//   * the instance initializer (:42-45): `actPriority = MOB_PRIO - 1`, so the
//     blob acts after mobs and gives them a chance to resist paralysis.
//   * evolve() (:49-103) -- the two-pass update. The first pass spreads each
//     live cell through connected water (spreadFromCell recurses over
//     PathFinder.NEIGHBOURS4, raising the field to the source power). The
//     second pass shocks the occupied cell: Paralysis is prolonged by the
//     field power (only when absent), an odd field deals
//     round(Random.Float(2 + scalingDepth / 5f)) damage, wand/staff heaps gain
//     0.333 charge, and the cell decays by one into off/volume.
//   * spreadFromCell(int, int) (:105-116) -- the recursive water spread.
//   * tileDesc() (:124-127) -- the "desc" message.
//
// GUARDED (loud, never a silent state change):
//   * the dead-hero tail of evolve() (:78-81): Dungeon.fail(this) and
//     GLog.n(...) are NOT ported. Refused only when the damaged char really
//     died and it was the hero, exactly where Java touches them.
//   * use(BlobEmitter) (:118-122): effects.BlobEmitter and
//     effects.particles.SparkParticle are NOT ported (emitter.start).
//
// water is Java's `private boolean[] water` (:47): evolve assigns it from
// Dungeon.level.water and spreadFromCell reads it. The port keeps a pointer to
// the level array instead of copying it, preserving Java's reference
// semantics.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/watabou/utils/BArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

class Electricity : public Blob {
public:
	// Java's instance initializer (:42-45).
	Electricity();

	// Java: @Override public void use( BlobEmitter emitter ) (:118-122).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:124-127).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:49-103).
	void evolve() override;

private:
	// Java: private boolean[] water; (:47) -- a borrow of the level array.
	const spd::game::com::watabou::utils::BoolArray* water = nullptr;

	// Java: private void spreadFromCell( int cell, int power ) (:105-116).
	void spreadFromCell(int32_t cell, int32_t power);
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
