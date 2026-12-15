// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.features.HighGrass
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   features/HighGrass.java (158 lines)
//
// WHAT THIS IS: trampling a high-grass tile. The hero (Huntress especially)
// turns HIGH_GRASS into GRASS (or FURROWED_GRASS), Barkskin and Camouflage
// react, naturalism (Sandals of Nature) scales the seed/dew drop chances, and
// a Berry may drop for the Huntress's Nature's Bounty talent. freezeTrample
// stops an item dropped by the grass from trampling that same tile.
//
// PORTED:
//   * the freezeTrample early return and its reset at the end (Java's exact
//     placement, including the early-return path that leaves it set);
//   * the FURROWED_GRASS / HIGH_GRASS terrain split and the Huntress branch
//     (FURROWED_GRASS freeze, Barkskin::conditionallyAppend with Java's
//     lvl*points/3 formula);
//   * the naturalism level read (only when no Naturalism buff exists; the
//     buff's itemLevel()/isCursed() are not ported -- see GUARDED);
//   * the Nature's Bounty berry target-floor formula and its three 1/10,
//     1/30, 1/90 rolls (the drop itself reaches Level::drop, a loud stub);
//   * Camouflage::activate;
//   * the GameScene tail: updateMap(pos), and Dungeon::observe() when the
//     trampled cell is in the hero's FOV.
//
// GUARDED (unported dependency; refuses exactly where Java would use it):
//   * SandalsOfNature.Naturalism::itemLevel()/isCursed()/charge() -- Artifact.h
//     documents that ArtifactBuff leaves those unported. A present Naturalism
//     buff refuses; no buff means naturalismLevel 0, exactly Java's default.
//   * Blacksmith.Quest.Type() for the MiningLevel fungi reduction -- Blacksmith
//     is not ported (Wave 32A). A MiningLevel refuses; a non-mining level
//     short-circuits before the quest read, exactly like Java's &&.
//   * PetrifiedSeed.grassLootMultiplier()/stoneInsteadOfSeedChance() -- not
//     ported. The seed-loot branch refuses after computing lootChance, before
//     any further random draw.
//   * Level::drop for the Berry and the seed/dew drops -- Item and Heap are
//     unported in Level.cpp, so the call is the documented refusal.
//
// SKIPPED (pure VFX/audio, no headless state):
//   CellEmitter.get(pos).burst(LeafParticle.LEVEL_SPECIFIC, 4) -- effects are
//   not ported (Level.h's visuals note).
#pragma once

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class Level;

namespace features {

class HighGrass {
public:
	// Java: public static void trample(Level level, int pos) (:55-174)
	static void trample(Level& level, int pos);

private:
	// Java: private static boolean freezeTrample = false; (:53)
	// prevents items dropped from grass from trampling that same grass.
	static bool freezeTrample;
};

}  // namespace features
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
