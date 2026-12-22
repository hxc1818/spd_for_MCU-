// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultLaser
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/VaultLaser.java (234 lines)
//
// WHAT THIS IS: the dwarven-vault laser sentry -- an IMMOVABLE NPC that fires a
// straight beam along a cycling list of directions, burns flammable terrain on
// the beam's path and hurts every ALLY char it crosses.
//
// PORTED:
//   * the instance initialiser (:48-52): spriteClass = SentrySprite.VaultLaser
//     and the IMMOVABLE property;
//   * act() (:73-171): the Bestiary bookkeeping, the cooldown/shot pattern
//     (shotsAfterCooldown/shotsFired), the beam walk (terrain burn, ally
//     damage, the hero score/danger tail) and the warning beam;
//   * isImmune/isInvulnerable = true (:173-181), reset() (:183-186) and
//     interact() (:188-191);
//   * storeInBundle/restoreFromBundle (:193-232) with Java's exact keys and
//     the 3.3.X fallback.
//
// SEAMS (documented at each site in the .cpp):
//   * Eye$DeathGaze is a Java marker class with no C++ class; the damage
//     source is its dotted name.
//   * Imp.Quest is unported, so hazardFreebies cannot be non-zero in this
//     build and Statistics.questScores[3] takes Java's else branch.
//   * The beam visual, the sprite flash and the collective SFX throttle need
//     a linked sprite / a scene; they are skipped in the headless world
//     (sprite is null), exactly like Java's null checks.
//   * GameScene.targetedCell is wired (a no-op without a scene).
//
// The class registers itself by hand in VaultLaser.cpp, so the generated save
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

class VaultLaser : public NPC {
public:
	// Java (:54-71). Java's int[]/boolean defaults are kept; Java's null
	// int[] is the empty vector (see laserDirAt() for the null/AIOOBE split).
	//
	// Java: public int[] laserDirs;
	std::vector<int32_t> laserDirs;
	// Java: public int laserDirIdx;
	int32_t laserDirIdx = 0;

	// Java: public int curCooldown;
	int32_t curCooldown = 0;
	// Java: public int afterShotCooldown;
	int32_t afterShotCooldown = 0;

	// Java: public int shotsAfterCooldown = 1;
	int32_t shotsAfterCooldown = 1;
	// Java: private int shotsFired = 0; -- private in Java; public here so the
	// save round-trip test can read it (the Sheep::lifespan rule).
	int32_t shotsFired = 0;

	// Java: public boolean giveWarning = true;
	bool giveWarning = true;

	// Java: private boolean seen = false; -- private in Java, exposed for the
	// same test reason as shotsFired.
	bool seen = false;

	VaultLaser();
	~VaultLaser() override = default;

	// Java: @Override protected boolean act() (:73-171)
	bool act() override;

	// Java: @Override public boolean isImmune(Class effect) (:173-176).
	// Two C++ overloads: Char declares isImmune for a Buff and for a
	// DamageSource (-fno-rtti has no Class object). Both return true.
	bool isImmune(const buffs::Buff& effect) const override;
	bool isImmune(const Char::DamageSource& effect) const override;

	// Java: @Override public boolean isInvulnerable(Class effect) (:178-181)
	bool isInvulnerable(const char* effect) override;

	// Java: @Override public boolean reset() (:183-186)
	bool reset() override;

	// Java: @Override public boolean interact(Char c) (:188-191) -- true.
	// Overrides NPC's fresh seam.
	bool interact(Char* c) override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:204-214)
	void storeInBundle(spd::Bundle& bundle) const override;
	// Java: @Override public void restoreFromBundle(Bundle bundle) (:216-232)
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;

private:
	// Java: private static long SFXLastPlayed = 0; (:68). The collective audio
	// throttle, now driven by Game::realTime (the port of
	// ShatteredPixelDungeon.realTime).
	static int64_t SFXLastPlayed;

	// Java's laserDirs[laserDirIdx]. A null array NPEs and an out-of-range
	// index AIOOBEs in Java; the empty vector cannot tell null from a
	// zero-length array, so the null case is reported for it.
	int32_t laserDirAt(int32_t index) const;
};

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
