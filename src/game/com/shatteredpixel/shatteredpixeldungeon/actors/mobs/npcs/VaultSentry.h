// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultSentry
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/VaultSentry.java (310 lines)
//
// WHAT THIS IS: the dwarven-vault scan sentry -- an IMMOVABLE NPC that sweeps a
// cone (ConeAOE) along a cycling list of direction groups, hurts every ALLY
// char inside the cone, remembers who it zapped last turn (so repeats take
// less damage) and can warn the hero one turn ahead.
//
// PORTED:
//   * the instance initialiser (:50-54): spriteClass = SentrySprite.VaultScan
//     and the IMMOVABLE property;
//   * act() (:79-221): the Bestiary bookkeeping, the fieldOfView resize and
//     refresh, the cone scan (damage, recentZaps bookkeeping, hero score and
//     danger tails) and the warning scan;
//   * isImmune/isInvulnerable = true (:223-231), reset() (:233-236) and
//     interact() (:238-241);
//   * storeInBundle/restoreFromBundle (:243-308) with Java's exact keys,
//     including the "scan_dirs_"+i array family and recentZaps.
//
// SEAM/DEVIATION NOTES (documented at each site in the .cpp):
//   * Bestiary is unported: skipped without a hero, refused with one.
//   * CharSprite/Lightning/SparkParticle/Emitter/Sample/Assets are unported:
//     every visual/audio call is skipped while both sprites are null (the
//     headless state) and refuses loudly if a sprite ever exists.
//   * DM100$LightningBolt is a Java marker class with no C++ class; the damage
//     source is its dotted name.
//   * Imp.Quest is unported, so hazardFreebies cannot be non-zero in this
//     build and Statistics.questScores[3] takes Java's else branch.
//   * Badges/Dungeon.fail/GLog (the dead-hero tail) refuse loudly.
//   * GameScene.checkedCell is not ported: skipped with no scene, refused
//     when a scene exists. GameScene.targetedCell is wired (a no-op without
//     a scene). Hero.interrupt() is ported.
//
// The class registers itself by hand in VaultSentry.cpp, so the generated save
// registry drops its stub.
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

class VaultSentry : public NPC {
public:
	// Java (:56-77). Java's int[][] is std::vector<std::vector<int32_t>>; the
	// empty outer vector is Java's null.
	//
	// Java: public float scanWidth;
	float scanWidth = 0.0f;
	// Java: public float scanLength;
	float scanLength = 0.0f;
	// Java: public int[][] scanDirs;
	std::vector<std::vector<int32_t>> scanDirs;
	// Java: public int scanDirIdx;
	int32_t scanDirIdx = 0;

	// Java: public int curCooldown = 1; (defaults to scanning every turn)
	int32_t curCooldown = 1;
	// Java: public int afterScanCooldown = 1;
	int32_t afterScanCooldown = 1;

	// Java: public int scansAfterCooldown = 1;
	int32_t scansAfterCooldown = 1;
	// Java: private int scansMade = 0; -- private in Java; public here so the
	// save round-trip test can read it (the Sheep::lifespan rule).
	int32_t scansMade = 0;

	// Java: public boolean giveWarning = false;
	bool giveWarning = false;

	// Java: private boolean seen = false; -- private in Java, exposed for the
	// same test reason as scansMade.
	bool seen = false;

	// Java: private ArrayList<Integer> recentZaps = new ArrayList<>();
	// ArrayList<Integer> is std::vector<int32_t>; exposed for the save
	// round-trip test.
	std::vector<int32_t> recentZaps;

	VaultSentry();
	~VaultSentry() override = default;

	// Java: @Override protected boolean act() (:79-221)
	bool act() override;

	// Java: @Override public boolean isImmune(Class effect) (:223-226).
	// Two C++ overloads: Buff and DamageSource (see VaultLaser.h).
	bool isImmune(const buffs::Buff& effect) const override;
	bool isImmune(const Char::DamageSource& effect) const override;

	// Java: @Override public boolean isInvulnerable(Class effect) (:228-231)
	bool isInvulnerable(const char* effect) override;

	// Java: @Override public boolean reset() (:233-236)
	bool reset() override;

	// Java: @Override public boolean interact(Char c) (:238-241) -- true.
	// Overrides NPC's fresh seam.
	bool interact(Char* c) override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:259-281)
	void storeInBundle(spd::Bundle& bundle) const override;
	// Java: @Override public void restoreFromBundle(Bundle bundle) (:283-308)
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;

protected:
	// Java: Char.throwItems() (:211-226), reached from act() every turn
	// because this mob is IMMOVABLE. Char::throwItems() is a loud stub, so the
	// representable state (no heap on the cell) is reproduced here instead.
	void throwItems() override;

private:
	// Java: private static long SFXLastPlayed = 0; (:72). The collective audio
	// throttle; the audio path that reads/writes it is not ported
	// (ShatteredPixelDungeon.realTime has no C++ counterpart). Kept for
	// parity.
	static int64_t SFXLastPlayed;

	// Java's scanDirs[scanDirIdx]. A null array NPEs and an out-of-range index
	// AIOOBEs in Java; the empty outer vector cannot tell null from a
	// zero-length array, so the null case is reported for it.
	const std::vector<int32_t>& scanDirsAt(int32_t index) const;
};

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
