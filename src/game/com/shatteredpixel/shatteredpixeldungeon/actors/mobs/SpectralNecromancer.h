// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.SpectralNecromancer
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   SpectralNecromancer.java (165 lines)
//
// A Necromancer variant that summons Wraiths instead of a skeleton and tracks
// their actor ids, so it can take its own minions down with it when it dies.
// It also force-drops a ScrollOfRemoveCurse on death.
//
// PORTED IN FULL (logic identical): the instance initializer (:42-44), act's
// summon-cancel (:48-57), rollToDropLoot's level gate and random drop cell
// (:59-70), die's owned-wraith cleanup (:72-82), the wraith_ids save key and
// both bundle directions (:84-101), and summonMinion's push/blocker/summon
// logic (:103-164).
//
// SEAMS / LIMITATIONS (documented at each site in the .cpp):
//   * SpectralNecromancerSprite, Pushing, CharSprite and the finishSummoning
//     animation are unported: skipped while the headless sprite is null and
//     refused loudly if a sprite exists.
//   * Badges/Dungeon.fail/GLog: the hero-killed tail of the blocker branch
//     refuses.
//   * Dungeon.level.drop() is a loud stub in this build; Level::drop and the
//     heap sprite tail are still called in Java's order, so the refusal names
//     the real missing classes.
//   * Wraith is referenced directly (Wraith::spawnAt), so its translation unit
//     and registration are linked without an extra anchor.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Necromancer.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class SpectralNecromancer : public Necromancer {
public:
	SpectralNecromancer();

	const char* javaClassName() const override;

	// Java: @Override protected boolean act() (:48-57)
	bool act() override;

	// Java: @Override public void rollToDropLoot() (:59-70)
	void rollToDropLoot() override;

	// Java: @Override public void die(Object cause) (:72-82). The cause is
	// gone with Char's (Char.h); the cleanup does not depend on it.
	void die() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:86-92)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:94-101)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public void summonMinion() (:103-164)
	void summonMinion() override;

	// Java: private ArrayList<Integer> wraithIDs = new ArrayList<>(); (:46).
	// Public for the test, which observes the saved ids and the cleanup.
	spd::ArrayList<int32_t> wraithIDs;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
