// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalSpinner
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   FungalSpinner.java (74 lines)
//
// A Spinner variant that grows Regrowth instead of webs, takes less damage
// the more grass surrounds it, and does not poison on a bite.
//
// PORTED:
//   * the instance initializer (:35-43): HP 40, defenseSkill 16, EXP 7,
//     maxLvl -2;
//   * applyWebToCell()'s Regrowth seed (:45-48), as a Blob::seed + Actor::add;
//   * damage()'s grass-count damage scaling (:50-63);
//   * attackProc() returning the damage unchanged (:65-68);
//   * the Regrowth immunity (:70-72).
//
// SEAMS / LIMITATIONS:
//   * applyWebToCell() is a C++ SHADOW, not an override: frozen Spinner.h
//     declares it non-virtual, so Spinner::shootWeb() still calls Spinner's
//     own Web-seeding version on a FungalSpinner. This file's override runs
//     only when a caller names it directly (the divergence is a frozen-header
//     limitation, documented rather than papered over).
//   * GameScene's blob-sprite half of GameScene.add(Blob) is rendering only;
//     the Actor::add half is ported (Spinner's precedent).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Spinner.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class FungalSpinner : public Spinner {
public:
	FungalSpinner();

	const char* javaClassName() const override;

	// Java: @Override protected void applyWebToCell(int cell) (:45-48).
	// C++ SHADOW of the non-virtual Spinner::applyWebToCell; see the header
	// note.
	void applyWebToCell(int32_t cell);

	// Java: @Override public void damage(int dmg, Object src) (:50-63)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public int attackProc(Char enemy, int damage) (:65-68)
	int32_t attackProc(Char* enemy, int32_t damage) override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
