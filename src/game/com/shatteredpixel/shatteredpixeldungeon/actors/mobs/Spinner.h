// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Spinner (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Spinner.java (275 lines)
//
// A web-spinning ranged controller: while it sees an enemy it lobs a Web blob
// onto the enemy's path (10-turn cooldown), and a successful bite that rolls
// the poison proc attaches Poison, resets the cooldown and makes it flee.
//
// PORTED:
//   * the instance initializer (stats, MysteryMeat loot, the Hunting/Fleeing
//     state objects, Poison resistance and Web immunity by dotted name);
//   * damageRoll()/attackSkill()/drRoll() and attackProc()'s poison proc;
//   * act()'s cooldown tick and lastEnemyPos bookkeeping;
//   * webPos() -- the Ballistica aim at where the enemy is moving, the
//     wall check with a second Ballistica, and the passable test;
//   * shootWeb()'s three-cell spread, cooldown reset and hero interrupt,
//     applyWebToCell() and the left()/right() circle helpers;
//   * the "web_cooldown"/"last_enemy_pos" save keys;
//   * the Hunting and Fleeing state overrides.
//
// GUARDED (unported dependencies, named at each site in Spinner.cpp):
//   * sprite.zap()/sprite.visible in Hunting::act and Fleeing::act -- the
//     sprite package is unported; with the headless null sprite Java takes
//     the else branch (shootWeb), which is ported. A non-null sprite refuses.
//   * AscensionChallenge.statModifier(this) in attackProc -- 1 when the hero
//     carries no AscensionChallenge (the only representable state); a hero
//     with the buff needs the unported modifiers map and refuses.
//   * Dungeon.hero.interrupt() in shootWeb -- Hero::interrupt is ported, but
//     a missing hero is Java's NPE and refuses as NullPointerException.
//   * GameScene.add(Blob)'s addBlobSprite tail in applyWebToCell -- rendering
//     only (the sprite/emitter are unported); the Actor.add half is ported.
//   * Level::updateCellFlags(), reached from Web.seed() inside Blob::seed(),
//     refuses while any blob is installed (Level.cpp is frozen in this batch),
//     so actually shooting a web aborts there. This is the same documented
//     Level.cpp seam as Web.h; nothing is dropped silently.
//
// loot = MysteryMeat.class: MysteryMeat is not ported in this tree, so the
// dotted Java class name is stored (Crab does the same) and createLoot()
// reaches the registry's loud refusal for an unported class.
//
// The class registers itself by hand in Spinner.cpp, so the generated save
// registry drops its stub.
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

class Spinner : public Mob {
public:
	Spinner();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:59-62)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:64-67)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:69-72)
	int32_t drRoll() override;

	// Java: @Override protected boolean act() (:94-117)
	bool act() override;

	// Java: @Override public int attackProc(Char enemy, int damage)
	// (:119-133)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: public int webPos() (:137-179). Returns -1 when no web should be
	// shot this turn.
	int32_t webPos();

	// Java: public void shootWeb() (:181-206)
	void shootWeb();

	// Java: @Override public void storeInBundle(Bundle bundle) (:80-85)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:87-92)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: private class Hunting extends Mob.Hunting (:228-247)
	class Hunting : public Mob::Hunting {
	public:
		// Defined in Spinner.cpp: the Spinner-to-Mob reference conversion is
		// written where Spinner is a complete type.
		explicit Hunting(Spinner& s);
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		Spinner& spinner_;
	};

	// Java: private class Fleeing extends Mob.Fleeing (:249-274)
	class Fleeing : public Mob::Fleeing {
	public:
		explicit Fleeing(Spinner& s);
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		Spinner& spinner_;
	};

protected:
	// Java: protected void applyWebToCell(int cell) (:208-210)
	void applyWebToCell(int cell);

private:
	// Java: private int webCoolDown = 0; (:74)
	int32_t webCoolDown = 0;
	// Java: private int lastEnemyPos = -1; (:75)
	int32_t lastEnemyPos = -1;
	// Java: private boolean shotWebVisually = false; (:135)
	bool shotWebVisually = false;

	// Java: private int left(int direction) (:212-214)
	int32_t left(int32_t direction);
	// Java: private int right(int direction) (:216-218)
	int32_t right(int32_t direction);
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
