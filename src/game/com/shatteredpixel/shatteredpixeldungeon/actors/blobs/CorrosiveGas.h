// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// CorrosiveGas (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   CorrosiveGas.java (105 lines): the caustic gas blob.
//
// PORTED:
//   * evolve() (:42-63) -- the base diffusion followed by
//     `Buff.affect(ch, Corrosion.class).set(2f, strength, source)` on every
//     occupied, non-immune cell; the volume == 0 branch resets strength and
//     source. Corrosion IS ported, so the effect is real.
//   * setStrength(int) / setStrength(int, Class) (:65-75) -- Java's fluent
//     `return this` is a reference in C++ (the same shape Rect/Point use).
//   * storeInBundle()/restoreFromBundle() (:77-92) -- the exact save keys
//     "strength" and "source".
//   * tileDesc() (:101-104) -- the "desc" message.
//
// GUARDED (loud, never a silent state change):
//   * use(BlobEmitter) (:94-99): effects.BlobEmitter and effects.Speck are
//     NOT ported (Speck.factory(Speck.CORROSION)).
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

class CorrosiveGas : public Blob {
public:
	// Java: public CorrosiveGas setStrength( int str ) (:65-67).
	CorrosiveGas& setStrength(int32_t str);

	// Java: public CorrosiveGas setStrength( int str, Class source ) (:69-75).
	CorrosiveGas& setStrength(int32_t str, const spd::Class* source);

	// Java: @Override public void storeInBundle( Bundle bundle ) (:87-92) /
	// restoreFromBundle( Bundle bundle ) (:80-85).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public void use( BlobEmitter emitter ) (:94-99).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:101-104).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:42-63).
	void evolve() override;

private:
	// Java: private int strength = 0; (:37)
	int32_t strength = 0;

	// Java: private Class source; (:40) -- null unless setStrength() was
	// given one. A registry Class pointer, exactly like Corrosion's source.
	const spd::Class* source = nullptr;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
