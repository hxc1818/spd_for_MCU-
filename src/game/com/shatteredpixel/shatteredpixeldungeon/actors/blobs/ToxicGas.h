// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// ToxicGas (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   ToxicGas.java (78 lines): the damaging gas blob.
//
// PORTED:
//   * evolve() (:36-56) -- the base diffusion followed by the per-cell toxin
//     damage: `damage = 1 + Dungeon.scalingDepth()/5`, one hit per occupied
//     cell, skipped for immune chars. Java's `this` damage source is the
//     port's Char::DamageSource carrying this class's dotted name.
//   * tileDesc() (:65-68) -- the "desc" message.
//
// GUARDED (loud, never a silent state change):
//   * use(BlobEmitter) (:58-63): effects.BlobEmitter and effects.Speck are
//     NOT ported (Speck.factory(Speck.TOXIC)).
//   * onDeath() (:70-77): ToxicGas implements Hero.Doom, but the Doom
//     interface is not ported and the body needs Badges.validateDeathFromGas,
//     Dungeon.fail and GLog.n -- all unported. The method keeps Java's shape
//     and refuses at the first of them.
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

// Java: public class ToxicGas extends Blob implements Hero.Doom (:34).
// Hero.Doom is unported, so the port keeps the onDeath() callback as an
// ordinary member instead of inheriting an interface that does not exist.
class ToxicGas : public Blob {
public:
	// Java: @Override public void use( BlobEmitter emitter ) (:58-63).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:65-68).
	spd::String tileDesc() override;

	// Java: @Override public void onDeath() (:70-77).
	void onDeath();

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:36-56).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
