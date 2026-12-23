// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalGuardian
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   CrystalGuardian.java (283 lines)
//
// A crystal guardian of the Blacksmith's Mining quest: when its HP drops to 0
// it does not die -- it "crumples" and recovers, immune to everything but the
// hero and the CrystalSpire, healing 5 HP per turn until full. It moves slower
// in enclosed spaces, crushes crystal tiles as it walks, and can stomp through
// crystals when hunting. Its Sleeping state refuses to wake for an enemy it
// cannot path to.
//
// PORTED:
//   * the instance initializer (:48-62): HP 100, defenseSkill 14, EXP 10,
//     maxLvl -2, Sleeping state, INORGANIC/MINIBOSS;
//   * the variant-selecting constructor (:184-197);
//   * act()'s recovery turn (:70-90), minus processSwarmIntel (see below);
//   * damageRoll/attackSkill/defenseSkill/surprisedBy/drRoll/reset
//     (:92-122);
//   * attack()'s quest-score penalty (:124-139) -- a C++ SHADOW, Char::attack
//     is not virtual;
//   * defenseProc()'s recovering block (:141-151);
//   * isAlive()'s crumple-and-recover (:153-172);
//   * isInvulnerable()'s recovering clause (:174-182);
//   * spawningWeight/speed (:199-211), move()'s crystal shattering
//     (:213-226), modifyPassable() (:228-241), beckon() (:243-250);
//   * the Sleeping inner class (:252-265);
//   * the "sprite"/"recovering" save keys (:267-282).
//
// SEAMS / LIMITATIONS:
//   * act() calls Mob.processSwarmIntel(false) in Java; the frozen Mob.h
//     declares it private, so a subclass cannot call it. The call is skipped
//     with a SEAM comment (it only feeds swarm-intelligence timing).
//   * PinCushion is detached for real; the sprite status line is called when a
//     sprite is linked.
//   * Bestiary.setSeen/countEncounter (:166-167) and
//     CrystalGuardianSprite::crumple are called directly.
//   * isInvulnerable(Class effect): -fno-rtti has no class hierarchy to walk
//     from a name. The Char-assignability clause is answered exactly for the
//     damage() path (the DamageSource keeps its Char pointer) and assumes the
//     attacker-is-Char shape for Char::attack's direct call; see the .cpp.
//   * GameScene.updateMap is ported (the real tilemap stack); Splash/Sample
//     are unported VFX/SFX.
//   * The "sprite" key is written as Java's Class toString ("class X") but
//     restoring a sprite class is a no-op: sprites are unported and only
//     select a visual.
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

class CrystalGuardian : public Mob {
public:
	CrystalGuardian();

	const char* javaClassName() const override;

	// Java: private boolean recovering = false; (:64) -- trailing underscore:
	// Java also has a method named recovering(). Public for the test.
	bool recovering_ = false;

	// Java: public boolean recovering() (:66-68)
	bool recovering();

	// Java: @Override protected boolean act() (:70-90)
	bool act() override;

	// Java: @Override public int damageRoll() (:92-95)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill( Char target ) (:97-100)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int defenseSkill(Char enemy) (:102-106)
	int32_t defenseSkill(Char* enemy) override;

	// Java: @Override public boolean surprisedBy(Char enemy, boolean attacking)
	// (:108-112)
	bool surprisedBy(Char* enemy, bool attacking) override;

	// Java: @Override public int drRoll() (:114-117)
	int32_t drRoll() override;

	// Java: @Override public boolean reset() (:119-122)
	bool reset() override;

	// Java: @Override public boolean attack(Char enemy, float dmgMulti,
	//         float dmgBonus, float accMulti) (:124-139). C++ SHADOW of the
	// non-virtual Char::attack.
	bool attack(Char* enemy, float dmgMulti, float dmgBonus, float accMulti);

	// Java: @Override public int defenseProc(Char enemy, int damage)
	// (:141-151)
	int32_t defenseProc(Char* enemy, int32_t damage) override;

	// Java: @Override public boolean isAlive() (:153-172). const because the
	// frozen Char.h declares it const (Brute's documented divergence).
	bool isAlive() const override;

	// Java: @Override public boolean isInvulnerable(Class effect) (:174-182)
	bool isInvulnerable(const char* effect) override;

	// Java: @Override public void damage(int dmg, Object src). Not in Java --
	// a port seam that records the full DamageSource for isInvulnerable's
	// -fno-rtti Char-assignability question (see the .cpp).
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public float spawningWeight() (:199-202)
	float spawningWeight() override;

	// Java: @Override public float speed() (:204-211)
	float speed() override;

	// Java: @Override public void move(int step, boolean travelling)
	// (:213-226)
	void move(int step, bool travelling) override;

	// Java: @Override public boolean[] modifyPassable(boolean[] passable)
	// (:228-241)
	spd::game::com::watabou::utils::BoolArray& modifyPassable(
		spd::game::com::watabou::utils::BoolArray& passable) override;

	// Java: @Override public void beckon(int cell) (:243-250). C++ SHADOW of
	// the non-virtual Mob::beckon.
	void beckon(int32_t cell);

	// Java: protected class Sleeping extends Mob.Sleeping (:252-265)
	class Sleeping : public Mob::Sleeping {
	public:
		explicit Sleeping(CrystalGuardian& g) : Mob::Sleeping(g), guardian_(g) {}

	protected:
		void awaken(bool enemyInFOV) override;

	private:
		CrystalGuardian& guardian_;
	};

	// Java: @Override public void storeInBundle(Bundle bundle) (:270-275)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle)
	// (:277-282)
	void restoreFromBundle(spd::Bundle& bundle) override;

protected:
	// Java: Char.throwItems() (Char.java:211-226), called directly from the
	// recovering branch of act(). Reproduced for the representable state (no
	// heap on the cell); a HEAP-typed heap refuses at the unported drop
	// (RotHeart's precedent).
	void throwItems() override;

private:
	// Java: the DamageSource currently being applied through damage(), or
	// null outside one. Port-only: isInvulnerable only receives a class name,
	// and the DamageSource is the one place the port still knows whether the
	// source was a Char.
	const Char::DamageSource* currentSource_ = nullptr;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
