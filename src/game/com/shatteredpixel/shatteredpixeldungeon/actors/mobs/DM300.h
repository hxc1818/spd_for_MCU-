// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300 (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   DM300.java (707 lines)
//
// The third dungeon boss: a 300 HP (400 under STRONGER_BOSSES) inorganic
// dwarven machine that alternates two abilities -- a ToxicGas vent along the
// line to its target and a rockfall slam that knocks the target back -- and
// becomes invulnerable and twice as fast every time a damage threshold is
// crossed, until the Caves pylons are destroyed.
//
// PORTED IN FULL (logic identical):
//   * the instance initializer (:81-91): challenge-aware HP/HT, EXP 30,
//     defenseSkill 15, the DM300Sprite dotted name and BOSS/INORGANIC/LARGE;
//     the final ability fields (:108-121) with Java's textual order (the
//     abilityCooldown NormalIntRange draw runs after the initializer block);
//   * damageRoll (:94-96), attackSkill (:99-101), drRoll (:104-106);
//   * storeInBundle/restoreFromBundle (:133-157) with Java's exact keys and
//     order, including the BossHealthBar stand-in (see below);
//   * act (:160-302): the paralysed early out, the turns-since counter, the
//     FOV refresh, the Dungeon.findStep reachability probe, beckon, the
//     unreachable-target ConeAOE gas/rock choice, the in-FOV ability choice
//     with its weighted repetition rules, and the supercharged beckon branch;
//   * the four-argument attack shadow (:305-310);
//   * chooseEnemy (:313-319), move (:322-346) including the INACTIVE_TRAP
//     Barrier, speed (:349-351), getCloser's supercharged tunnelling
//     (:605-663, level-owned parts guarded), description (:666-672);
//   * onZapComplete/ventGas (:368-402) including the delayed VFX-priority
//     Actor that seeds ToxicGas just before the target acts;
//   * onSlamComplete/dropRocks (:404-471): the two knockback cases through
//     WandOfBlastWave.throwChar, the safe-cell rejection loop, the 7x7 rock
//     cell selection and the FallingRockBuff append;
//   * damage (:476-508): the notice prelude, LockedFloor time credit and the
//     pylon threshold clamp into supercharge();
//   * totalPylonsToActivate (:510-512), isInvulnerable (:515-521),
//     supercharge (:523-535), isSupercharged/loseSupercharge (:537-565),
//     isAlive (:568-570);
//   * the immunity/resistance initializer (:674-685);
//   * FallingRockBuff (:687-706): the DM300/Pylon exclusion, the
//     challenge-aware rock damage and Paralysis prolong.
//
// SEAMS / LIMITATIONS (unported dependencies, documented at each site in the
// .cpp):
//   * DM300Sprite/CharSprite -- the sprite package is unported. Every visual
//     call is guarded by a null sprite (the only representable state) and a
//     non-null sprite refuses loudly.
//   * BossHealthBar -- unported UI. Its only gameplay effect is the
//     "already assigned" gate around turnsSinceLastAbility = 0 in notice();
//     the port models that with the bossBarAssigned field (a documented
//     stand-in) and skips the bar itself.
//   * CavesBossLevel -- unported. activatePylon(), PylonEnergy and the
//     gate/diggableArea wall checks cannot exist in this build; each site
//     documents what is skipped, and a level that actually claims to be
//     CavesBossLevel refuses loudly at the missing member.
//   * WallOfLight.LightWall, DriedRose.GhostHero -- unported; no instance can
//     exist here, so their loops/clears have no subject.
//   * MetalShard -- ported in parallel elsewhere. die() resolves it by dotted
//     name through spd::findClass without including its header; the actual
//     drop is a loud guard (Heap/Dungeon.level.drop are unported too).
//   * DelayedRockFall -- unported. DM300::FallingRockBuff derives from
//     FlavourBuff directly and inlines the representable parts of
//     DelayedRockFall (act, positions save/restore, affectChar/affectCell);
//     the CellEmitter/EarthParticle visuals are skipped.
//   * Badges, GLog, GameScene.bossSlain/targetedCell, Sample, Music and
//     targeted-cell effects are unported UI/VFX/SFX; each is named where it
//     would run.
//
// NAME DEVIATIONS: none in the game logic. Java's private ability fields are
// public here so the unit test can drive and observe them (the Goo
// convention), and bossBarAssigned is the documented BossHealthBar stand-in.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class DM300 : public Mob {
public:
	DM300();

	const char* javaClassName() const override;

	// Java's ability constants (:119-121).
	static constexpr int32_t NONE = 0;
	static constexpr int32_t GAS = 1;
	static constexpr int32_t ROCKS = 2;
	// Java: private final int MIN_COOLDOWN = 5; (:112)
	static constexpr int32_t MIN_COOLDOWN = 5;

	// Java: public int pylonsActivated = 0; (:108)
	int32_t pylonsActivated = 0;
	// Java: public boolean supercharged = false; (:109)
	bool supercharged = false;
	// Java: public boolean chargeAnnounced = false; (:110)
	bool chargeAnnounced = false;

	// Java: private final int MAX_COOLDOWN = ... (:113). Public for the test.
	int32_t maxCooldown = 9;
	// Java: private int turnsSinceLastAbility = -1; (:115)
	int32_t turnsSinceLastAbility = -1;
	// Java: private int abilityCooldown = ... (:116)
	int32_t abilityCooldown = 0;
	// Java: private int lastAbility = 0; (:118)
	int32_t lastAbility = NONE;

	// Stand-in for the unported BossHealthBar.isAssigned()/assignBoss() pair:
	// the bar's only gameplay effect in this class is gating the
	// turnsSinceLastAbility = 0 reset in notice(), so one boolean reproduces
	// it. Public for the test.
	bool bossBarAssigned = false;

	// Java: @Override public int damageRoll() (:94-96)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill( Char target ) (:99-101)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:104-106)
	int32_t drRoll() override;

	// Java: @Override protected boolean act() (:160-302)
	bool act() override;

	// Java: @Override public boolean attack(Char enemy, float dmgMulti,
	// float dmgBonus, float accMulti) (:305-310).
	//
	// C++ SHADOW, NOT AN OVERRIDE: Char::attack's four-argument overload is
	// non-virtual in the frozen base (Char.h), so direct calls (and tests)
	// bind here, exactly like Goo::attack.
	bool attack(Char* enemy, float dmgMulti, float dmgBonus, float accMulti);

	// Java: @Override protected Char chooseEnemy() (:313-319)
	Char* chooseEnemy() override;

	// Java: @Override public void move(int step, boolean travelling)
	// (:322-346)
	void move(int step, bool travelling) override;

	// Java: @Override public float speed() (:349-351)
	float speed() override;

	// Java: @Override public void notice() (:354-366). C++ SHADOW of Mob's
	// non-virtual notice(), same divergence as Goo::notice.
	void notice();

	// Java: public void onZapComplete() (:368-371)
	void onZapComplete();

	// Java: public void ventGas( Char target ) (:373-402)
	void ventGas(Char* target);

	// Java: public void onSlamComplete() (:404-407)
	void onSlamComplete();

	// Java: public void dropRocks( Char target ) (:409-471)
	void dropRocks(Char* target);

	// Java: @Override public void damage(int dmg, Object src) (:476-508)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: public int totalPylonsToActivate() (:510-512)
	int32_t totalPylonsToActivate() const;

	// Java: @Override public boolean isInvulnerable(Class effect) (:515-521)
	bool isInvulnerable(const char* effect) override;

	// Java: public void supercharge() (:523-535)
	void supercharge();

	// Java: public boolean isSupercharged() (:537-539)
	bool isSupercharged();

	// Java: public void loseSupercharge() (:541-565)
	void loseSupercharge();

	// Java: @Override public boolean isAlive() (:568-570)
	bool isAlive() const override;

	// Java: @Override public void die( Object cause ) (:573-602). The cause
	// is gone with Char's parameterless die(); the unported drops are named
	// in the .cpp.
	void die() override;

	// Java: @Override protected boolean getCloser(int target) (:605-663).
	// C++ SHADOW of Mob's non-virtual method, same divergence as Goo.
	bool getCloser(int target);

	// Java: @Override public String description() (:666-672)
	spd::String description() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:133-141)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:144-157)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public static class FallingRockBuff extends DelayedRockFall
	// (:687-706). DelayedRockFall is unported, so this derives from
	// FlavourBuff and inlines its representable behaviour (see the header
	// note above).
	class FallingRockBuff;

private:
	// Java: private boolean invulnWarned = false; (:473)
	bool invulnWarned = false;
};

// Java (:687): public static class FallingRockBuff extends DelayedRockFall.
class DM300::FallingRockBuff : public buffs::FlavourBuff {
public:
	FallingRockBuff() = default;
	~FallingRockBuff() override = default;

	// -fno-rtti identity.
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java: DelayedRockFall::setRockPositions(List<Integer>) (:46-53).
	void setRockPositions(const std::vector<int32_t>& positions);

	// Java: DelayedRockFall::act() (:55-73). The CellEmitter/Sample parts are
	// VFX/SFX; the affected-char loop is real.
	bool act() override;

	// Java: DelayedRockFall::affectChar/affectCell (:75-81). The base bodies
	// do nothing; FallingRockBuff overrides affectChar.
	virtual void affectChar(Char* ch);
	virtual void affectCell(int32_t cell);

	// Java: DelayedRockFall's "positions" save key (:100-112).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: private int[] rockPositions; -- std::nullopt is Java's null.
	// Public for the test.
	std::optional<std::vector<int32_t>> rockPositions;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
