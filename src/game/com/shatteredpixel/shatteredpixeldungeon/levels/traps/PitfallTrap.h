// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.traps.PitfallTrap
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   PitfallTrap.java (175 lines)
//
// PORTED:
//   * the instance initializer (:45-48): color = RED, shape = DIAMOND;
//   * activate()'s depth/branch gate (Dungeon::bossLevel, depth > 25,
//     branch != 0), the DelayedPit append with its depth/branch capture,
//     and the NEIGHBOURS9 position collection
//     (!solid[pos+i] || passable[pos+i]) (:50-77);
//   * DelayedPit (:79-174): revivePersists, positions/depth/branch/
//     ignoreAllies, act()'s per-cell filters (insideMap, solid && !passable,
//     flying, immovable neutral, allied+ignoreAllies), the hero-vs-mob split,
//     the heap filter (not FOR_SALE/LOCKED_CHEST/CRYSTAL_CHEST), dropping
//     every item via Dungeon::dropToChasm and removing the heap, the
//     deferred Chasm::heroFall, detach() and `return !herofell`;
//   * setPositions(ArrayList<Integer>) and the save keys
//     "positions"/"depth"/"branch"/"ignore_allies".
//
// GUARDED (unported dependencies; the Java lines are named in the .cpp):
//   * GLog warnings in activate() (:54, :72, :74) are UI-only: documented
//     no-ops.
//   * CellEmitter/PitfallParticle bursts (:65, :103) are visual only:
//     documented no-ops.
//   * heap.sprite.kill()/drop() and GameScene.discard(heap) (:125-127):
//     ItemSprite::kill/drop are ported, but GameScene has no discard()
//     (DiscardedItemSprite recycling); the headless heap has a null sprite, so
//     the sprite calls are no-ops and a non-null sprite refuses loudly.
//
// The class registers itself by hand in PitfallTrap.cpp, as does its nested
// DelayedPit FlavourBuff, so the generated save registry drops their stubs.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class PitfallTrap : public Trap {
public:
	// Java's instance initializer (:45-48).
	PitfallTrap();

	// Java: @Override public void activate() (:50-77).
	void activate() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java: public static class DelayedPit extends FlavourBuff (:79-174).
	class DelayedPit : public actors::buffs::FlavourBuff {
	public:
		DelayedPit();

		// Java: public int[] positions = new int[0]; (:85)
		std::vector<int> positions;
		// Java: public int depth; (:86) / public int branch; (:87)
		int depth = 0;
		int branch = 0;
		// Java: public boolean ignoreAllies = false; (:89)
		bool ignoreAllies = false;

		bool act() override;

		// Java: public void setPositions(ArrayList<Integer> positions) (:143-148)
		void setPositions(spd::ArrayList<int32_t> positions);

		// Java: @Override public void storeInBundle/restoreFromBundle
		// (:156-172). Keys are Java's verbatim.
		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};
};

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
