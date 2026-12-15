// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DelayedRockFall
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   DelayedRockFall.java (114 lines)
//
// A FlavourBuff used by enemy rock attacks to remember which cells will be
// hit after some number of turns. When it acts it walks every remembered
// cell: a char standing there gets affectChar(), an empty cell gets
// affectCell(); both are no-ops here and overridden by subclasses (the
// GnollGeomancer$GnollRockFall of this batch is the ported one). Then it
// detaches.
//
// PORTED:
//   * setRockPositions(List<Integer>) -- the int[] copy;
//   * act() -- the per-cell char/cell dispatch, the PixelScene shake and the
//     detach + super.act() tail (Sample/Assets audio is unported);
//   * affectChar/affectCell -- the empty base bodies;
//   * the "positions" save key, with std::nullopt standing for Java's null
//     int[].
//
// SEAMS:
//   * CellEmitter/Speck/EarthParticle in act()/fx() and Sample's ROCKS sound
//     are unported VFX/SFX with no game-state effect: they are skipped. The
//     rockEmitters cache they fill is therefore not represented either.
//   * fx(boolean) is a no-op for the same reason.
//
// DM300's FallingRockBuff is a separate FlavourBuff-based inline in DM300.h
// (that file predates this port and is frozen); it is NOT a subclass of this
// class in the C++ tree, unlike Java.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class DelayedRockFall : public buffs::FlavourBuff {
public:
	// Java: public void setRockPositions( List<Integer> rockPositions )
	// (:46-53)
	void setRockPositions(const std::vector<int32_t>& positions);

	// Java: @Override public boolean act() (:55-73)
	bool act() override;

	// Java: public void affectChar( Char ch ) (:75-77) -- does nothing by
	// default.
	virtual void affectChar(Char* ch);

	// Java: public void affectCell( int cell ) (:79-81) -- does nothing by
	// default.
	virtual void affectCell(int32_t cell);

	// Java: @Override public void fx(boolean on) (:83-98) -- visual only.
	void fx(bool on) override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:102-106)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:108-112)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti identity (see Buff.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java: private int[] rockPositions; (:43). std::nullopt is Java's null
	// array (before setRockPositions or a restore with no key). Public so
	// subclasses and the unit test can read it (the Goo convention).
	std::optional<std::vector<int32_t>> rockPositions;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
