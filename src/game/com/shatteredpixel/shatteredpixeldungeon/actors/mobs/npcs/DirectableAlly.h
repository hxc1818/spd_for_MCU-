// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.DirectableAlly
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/DirectableAlly.java (173 lines): the ally the hero can order around
//   (defend a cell, follow, attack a target).
//
// PORTED:
//   * the instance initializer (:32-42): ALLY alignment, intelligentAlly,
//     the custom Wandering/Hunting states, WANDERING start and the
//     MOB_PRIO + 1 priority;
//   * defendPos/clearDefensingPos/followHero/targetChar (:49-73);
//   * aggro(Char) (:75-81) -- a C++ SHADOW: Mob::aggro is not virtual in the
//     port (the NPC::beckon divergence);
//   * directTocell(int) (:83-98) including the repeated Actor.findChar calls;
//   * the "defend_pos"/"moving_to_defend" save keys (:100-115);
//   * the nested Wandering (:117-157) and Hunting (:159-171) states, fully.
//
// GUARDED: heroFOV reads are bounds-checked (Java indexes unchecked and would
// throw); a null Dungeon.hero where Java dereferences it refuses loudly.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

class DirectableAlly : public NPC {
public:
	DirectableAlly();
	~DirectableAlly() override = default;

	// Java: public void defendPos( int cell ) (:49-54)
	void defendPos(int cell);
	// Java: public void clearDefensingPos() (:56-59)
	void clearDefensingPos();
	// Java: public void followHero() (:61-66)
	void followHero();
	// Java: public void targetChar( Char ch ) (:68-73)
	void targetChar(Char* ch);

	// Java: @Override public void aggro(Char ch) (:75-81). C++ SHADOW of the
	// non-virtual Mob::aggro.
	void aggro(Char* ch);

	// Java: public void directTocell( int cell ) (:83-98)
	void directTocell(int cell);

	// Java: @Override public void storeInBundle(Bundle) (:103-108) /
	// restoreFromBundle(Bundle) (:110-115).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;

protected:
	// Java: protected boolean attacksAutomatically = true; (:44)
	bool attacksAutomatically = true;
	// Java: protected int defendingPos = -1; (:46)
	int32_t defendingPos = -1;
	// Java: protected boolean movingToDefendPos = false; (:47)
	bool movingToDefendPos = false;

private:
	// Java: private class Wandering extends Mob.Wandering (:117-157)
	class Wandering : public Mob::Wandering {
	public:
		explicit Wandering(DirectableAlly& ally);
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		DirectableAlly& ally_;
	};

	// Java: private class Hunting extends Mob.Hunting (:159-171)
	class Hunting : public Mob::Hunting {
	public:
		explicit Hunting(DirectableAlly& ally);
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		DirectableAlly& ally_;
	};
};

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
