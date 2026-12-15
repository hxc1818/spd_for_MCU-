// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Alchemy (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   Alchemy.java (63 lines): the alchemy-pot bubble field. It is a pure
//   "always visible" marker blob: evolve() copies cur into off (no diffusion,
//   no decay) and re-sums the volume, and nothing else touches the world.
//
// PORTED:
//   * the instance initializer (:31-33): alwaysVisible = true;
//   * the `pos` field (:35) -- declared and saved by nothing, kept verbatim;
//   * landmark() (:37-40) -- Notes.Landmark.ALCHEMY as the dotted enum name
//     (the Mob::landmark() convention; Notes is unported);
//   * evolve() (:42-55) -- the whole update.
//
// GUARDED (loud, never a silent state change):
//   * use(BlobEmitter) (:57-61): effects.BlobEmitter and Speck are NOT
//     ported. Blob::use still stores the emitter pointer; a null emitter is
//     Java's NPE, a non-null one refuses the Speck start.
//
// Alchemy does not override tileDesc(), so Blob::tileDesc() (Java's null,
// the empty String here) is Java's exact answer and no message chain is
// needed.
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

class Alchemy : public Blob {
public:
	// Java's instance initializer (:31-33).
	Alchemy();

	// Java: @Override public Notes.Landmark landmark() (:37-40).
	const char* landmark() override;

	// Java: @Override public void use( BlobEmitter emitter ) (:57-61).
	void use(effects::BlobEmitter* emitter) override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java: protected int pos; (:35). Unused by Java itself; kept so a later
	// diff against Alchemy.java stays line-for-line.
	int32_t pos = 0;

protected:
	// Java: @Override protected void evolve() (:42-55).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
