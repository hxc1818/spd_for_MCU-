// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// GuardianTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   GuardianTrap.java (117 lines)
//
// GuardianTrap alarms the floor: it beckons every mob, then spawns one
// animated Guardian statue per five depths beyond depth 5.
//
// PORTED:
//   * the instance initializer (:40-43): color = RED, shape = STARS;
//   * activate()'s beckon loop (:48-50);
//   * the guardian spawn loop (:59-68): scalingDepth-based count,
//     createWeapon(false), WANDERING state, randomRespawnCell, GameScene.add
//     and beckon toward the hero;
//   * the nested Guardian (:72-102): Statue subclass with no EXP, WANDERING,
//     levelGenStatue = false, its own weapon generation, and a beckon that
//     works (unlike Statue::beckon, which ignores PASSIVE).
//
// GameScene.add(Mob) has no M1 port, so its body is reproduced inline exactly
// as FlockTrap.cpp does (mobs.add, the ceil() delay and -- only when a scene
// exists -- addDelayed + spendToWhole).
//
// GUARDED (unported dependencies, loud):
//   * the heroFOV branch (:52-55): GLog.w and CellEmitter/Speck are unported.
//   * Sample.INSTANCE.play(Assets.Sounds.ALERT) (:57) is audio only and is
//     skipped.
//
// C++ SHADOW, not an override: Mob::beckon is non-virtual in the frozen base
// (the Monk::spend rule), so Guardian::beckon hides Statue::beckon. Calls
// through a Guardian* (the only ones in this file) dispatch to it.
//
// The Guardian is a concrete Bundlable nested subclass and is registered with
// the literal name
// "com.shatteredpixel.shatteredpixeldungeon.levels.traps.GuardianTrap$Guardian".
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Statue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class GuardianTrap : public Trap {
public:
	// Java's instance initializer (:40-43).
	GuardianTrap();

	// Java: @Override public void activate() (:45-70).
	void activate() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java: public static class Guardian extends Statue (:72-102).
	class Guardian : public actors::mobs::Statue {
	public:
		Guardian();

		const char* javaClassName() const override;

		// Java: @Override public void createWeapon( boolean useDecks )
		// (:83-89).
		void createWeapon(bool useDecks) override;

		// Java: @Override public void beckon(int cell) (:91-100).
		// C++ SHADOW of the non-virtual Statue::beckon -- see the header note.
		void beckon(int cell);

		// Port seam (not in Java): the -fno-rtti Messages chain for the
		// runtime class, chaining onto Statue's like ArmoredStatue does.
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
