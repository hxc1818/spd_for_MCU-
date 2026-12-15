// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// VaultFlameTraps (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   VaultFlameTraps.java (185 lines): the dwarven-vault flame-trap field --
//   both the blob logic and the cooldown logic that re-seeds it.
//
// PORTED:
//   * act() (:54-73) -- the per-cell cooldown countdown and the re-seed when a
//     cooldown expires (the arrays are nullable in Java, empty vectors here);
//   * evolve() (:78-133) -- per-cell decay, the char hit (Burning reignite,
//     heap burn, plant wither), the hero's Quest hazard bookkeeping and the
//     SFX-rate bookkeeping;
//   * seed(Level, cell, amount) (:135-147) -- the lazily allocated arrays;
//   * the "after_trigger_cds"/"cur_cooldowns"/"triggers" save keys
//     (:149-171);
//   * tileDesc() (:180-183) through a file-local message chain.
//
// GUARDED (loud, never a silent state change):
//   * use(BlobEmitter) (:173-178): effects.BlobEmitter and ElmoParticle are
//     NOT ported. Blob::use still stores the pointer; a null emitter is
//     Java's NPE, a non-null one refuses the bound/pour.
//   * CellEmitter and Sample audio (:91, :117, :130): VFX/audio only, skipped
//     with a comment. The SFX timestamp bookkeeping is kept because Game's
//     realTime clock is ported.
//   * Notes/journal state: none in this class.
//
// CROSS-BATCH NOTES:
//   * Imp.Quest.hazardFreebies is ported in this same batch (Imp.h).
//   * Statistics.questScores[3] is Java's unchecked array access; the port
//     keeps the ArrayIndexOutOfBoundsException loud.
//   * VaultLaser/VaultMirror/VaultSentry/VaultTokenDoor are not referenced by
//     this file, so no vault seam is needed.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

class VaultFlameTraps : public Blob {
public:
	// Java: public int[] afterTriggerCooldowns; (:48). Java's null is the
	// EMPTY vector (Blob.h's representation convention).
	std::vector<int32_t> afterTriggerCooldowns;
	// Java: public int[] curCooldowns; (:49)
	std::vector<int32_t> curCooldowns;
	// Java: public int[] triggersAfterCooldown; (:50)
	std::vector<int32_t> triggersAfterCooldown;

	// Java: @Override public boolean act() (:54-73).
	bool act() override;

	// Java: @Override public void seed(Level level, int cell, int amount)
	// (:135-147).
	void seed(levels::Level& level, int32_t cell, int32_t amount) override;

	// Java: @Override public void storeInBundle(Bundle) (:153-161) /
	// restoreFromBundle(Bundle) (:163-171).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public void use( BlobEmitter emitter ) (:173-178).
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:180-183).
	spd::String tileDesc() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:78-133).
	void evolve() override;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
