// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Foliage (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   Foliage.java (105 lines): the garden overgrowth blob.
//
// PORTED:
//   * evolve() (:44-93) -- unlike Regrowth it does NOT call Blob.evolve():
//     each live cell copies cur into off (summing volume), an EMBERS cell
//     becomes GRASS unless a live Fire blob touches it (NEIGHBOURS9), and the
//     hero standing in the field gets a prolonged Shadows buff.
//   * landmark() (:39-42) -- Notes is unported, so the port returns the
//     dotted enum-constant name (Mob.h/DemonSpawner.cpp convention).
//   * tileDesc() (:101-104) -- the "desc" message.
//   * use(BlobEmitter) (:95-99) is GUARDED: effects.BlobEmitter and
//     effects.particles.ShaftParticle are NOT ported.
//
// CROSS-BLOB / CROSS-BUFF INTERACTIONS: Fire and Shadows ARE ported, but
// evolve() only names them through the registry (Fire) or the Buff factory
// template (Shadows), so the volatile thunks below keep their translation
// units in a static archive (StormCloud's kLinkFire pattern).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

class Foliage : public Blob {
public:
	// Java: @Override public Notes.Landmark landmark() (:39-42).
	const char* landmark() override;

	// Java: @Override public void use( BlobEmitter emitter ) (:95-99).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:101-104).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:44-93).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
