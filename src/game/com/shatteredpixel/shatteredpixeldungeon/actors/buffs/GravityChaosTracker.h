// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// GravityChaosTracker (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/GravityChaosTracker.java (176 lines): the Cursed Wand of Blast Wave's
//   chaos-gravity effect. It lives ~100 turns (left starts at a triangular
//   Random.NormalIntRange(30, 70) and is spent 1-2 at a time), and every turn
//   shoves every non-immovable char one random neighbour direction with
//   WandOfBlastWave.throwChar. Chars whose destination is occupied stay in
//   `blocked` and are retried next turn.
//
// PORTED: the whole push/blocked bookkeeping, the Hero interrupt, the
// NEIGHBOURS8 direction draw, the Sleep->Wander wake-up for mobs, left's
// decrement/spend and the "left"/"positive_only" save pair.
//
// SEAMS (documented at each site in the .cpp):
//   * the act() prelude waits on every char's sprite until its motion ends.
//     The port is single-threaded and Actor.h already drops the same sprite
//     wait, so it is skipped here too.
//   * GLog.w(Messages.get(CursedWand.class, "gravity_end")) and the degrade
//     sound are UI/audio only; they are skipped (the detach around them is
//     real).
//   * `ch instanceof Mob` uses the tree's asHero() seam (every non-Hero Char
//     in this build is a Mob, exactly as MagicalSleep.h documents).
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class GravityChaosTracker : public Buff {
public:
	// Java's instance initializer (:43-45): acts after other buffs, and
	// `left` starts at Random.NormalIntRange(30, 70) (:58).
	GravityChaosTracker();

	// Java: public int left = Random.NormalIntRange(30, 70); (:58)
	int32_t left = 0;
	// Java: public boolean positiveOnly; (:60)
	bool positiveOnly = false;

	// Java (:67-152).
	bool act() override;

	// Java (:154-164).
	spd::String desc() override;

	// Java (:166-176).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: int idx; (:62) -- the current neighbour direction, not saved.
	int32_t idx = 0;
	// Java: ArrayList<Char> blocked = new ArrayList<>(); (:64). Non-owning
	// pointers exactly like the Java references (the chars are owned by the
	// scheduler/level).
	spd::ArrayList<Char*> blocked;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
