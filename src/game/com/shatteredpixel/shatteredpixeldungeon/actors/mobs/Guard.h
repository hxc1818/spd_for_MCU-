// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Guard (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Guard.java (192 lines)
//
// A prison guard that can yank a nearby enemy toward it with its chains, once.
// The melee numbers, the limited ARMOR drop and the save key are ported in
// full. WIRED IN WAVE 20: Ballistica is ported (mechanics/Ballistica), so
// chain() now builds the real PROJECTILE trajectory, rejects a blocked/too-near
// target or a pit in the way, finds the nearest open pull cell and calls
// pullEnemy(). The sprite-visible Chains/Pushing animation branch and the
// hero FOV refresh inside pullEnemy remain unported and are loudly guarded.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Guard : public Mob {
public:
	Guard();

	const char* javaClassName() const override;

	// Java: private boolean chainsUsed = false; (:46). Private in Java,
	// public here because the unit test must read and set it -- the port
	// exposes Java-private state when a test needs it (compare
	// Swarm::generation).
	bool chainsUsed = false;

	// Java: private class Hunting extends Mob.Hunting (:174-191)
	class Hunting : public Mob::Hunting {
	public:
		explicit Hunting(Guard& g) : Mob::Hunting(g), guard_(g) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

		// Test marker (not in Java): -fno-rtti cannot ask "is this
		// Guard::Hunting?", so the suite observes that HUNTING dispatched
		// into this override by watching this counter.
		static int actCalls;

	private:
		// mob_ is already the Mob& base; Guard& is kept to reach Guard's
		// chainsUsed/chain() without a cast.
		Guard& guard_;
	};

	// Java: @Override public int damageRoll() (:65-68)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:137-140)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:142-145)
	int32_t drRoll() override;

	// Java: @Override public float lootChance() (:147-152)
	float lootChance() override;

	// Java: @Override public Item createLoot() (:154-158)
	spd::Ref<items::Item> createLoot() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:162-166)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:168-172)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: private boolean chain(int target) (:70-121).
	// Public here because the unit test drives it directly -- the port
	// exposes Java-private members when a test needs them (compare
	// chainsUsed above, Swarm::generation).
	bool chain(int target);

private:
	// Java: private void pullEnemy(Char enemy, int pullPos) (:123-135)
	void pullEnemy(Char* enemy, int pullPos);
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
