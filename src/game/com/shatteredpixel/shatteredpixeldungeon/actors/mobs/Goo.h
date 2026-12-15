// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Goo (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Goo.java (350 lines)
//
// The first dungeon boss: a 100 HP blob (120 under STRONGER_BOSSES) that
// telegraphs a pumped attack over two turns, heals while standing in water,
// coats its target in Ooze, and seals the boss floor.
//
// PORTED IN FULL (logic identical):
//   * the instance initializer (:53-62): HP/HT (challenge-aware), EXP 10,
//     defenseSkill 8, the GooSprite dotted name and the BOSS/DEMONIC/ACIDIC
//     properties;
//   * damageRoll (:68-81) including the pumped 3x range, the pumped reset and
//     the boss-challenge Statistics penalty;
//   * attackSkill (:84-89), defenseSkill (:92-94) and drRoll (:97-99);
//   * act (:102-139): the pumped reset off HUNTING, water healing with the
//     STRONGER_BOSSES healInc ramp, the LockedFloor time refund, the heroFOV
//     status (VFX only) and Dungeon.level.seal() while awake;
//   * canAttack (:142-152): the pumped two-way Ballistica reach;
//   * attackProc (:155-167): Ooze on a 1-in-3 proc (with the kLinkOoze anchor),
//     the sprite burst (VFX only) and PixelScene.shake;
//   * updateSpriteState (:170-176), doAttack (:179-228), the attack shadow
//     (:231-241), getCloser/getFurther (:244-259);
//   * damage (:262-280): the boss-floor seal, the bleeding transition and the
//     LockedFloor time credit;
//   * storeInBundle/restoreFromBundle (:326-348) with Java's exact keys.
//
// SEAMS / LIMITATIONS (unported dependencies, documented at each site in the
// .cpp):
//   * CharSprite/GooSprite -- the sprite package is unported. Every visual
//     call (pumpUp/pumpAttack/attack/idle/spray/triggerEmitters, the status
//     lines) is guarded by a null sprite (the only representable state) and a
//     non-null sprite refuses loudly.
//   * BossHealthBar -- unported UI. assignBoss/bleed only update the bar, so
//     they are skipped; the gameplay half of the same block (Dungeon.level
//     .seal()) is preserved. With the bar unported the seal is idempotent, so
//     sealing unconditionally is equivalent to Java's first-time gate.
//   * Badges, GLog, GameScene.bossSlain, DriedRose.GhostHero -- unported UI /
//     quest hooks; skipped where they are pure presentation, named in the
//     dying path's refusal.
//   * items.keys.WornKey and items.quest.GooBlob -- unported items, and
//     Dungeon.level.drop is itself a loud stub; die() refuses at the first
//     unported gameplay effect after the ported Mob::die()/unseal().
//
// NAME DEVIATIONS: none. Java's private pumpedUp/healInc are public here so
// the unit test can read and set them (the Guard convention).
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

class Goo : public Mob {
public:
	Goo();

	const char* javaClassName() const override;

	// Java: private int pumpedUp = 0; (:64) / private int healInc = 1; (:65).
	// Public here because the unit test drives and observes them (compare
	// Guard::chainsUsed).
	int32_t pumpedUp = 0;
	int32_t healInc = 1;

	// Java: @Override public int damageRoll() (:68-81)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:84-89)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int defenseSkill(Char enemy) (:92-94)
	int32_t defenseSkill(Char* enemy) override;

	// Java: @Override public int drRoll() (:97-99)
	int32_t drRoll() override;

	// Java: @Override public boolean act() (:102-139)
	bool act() override;

	// Java: @Override protected boolean canAttack(Char enemy) (:142-152)
	bool canAttack(Char* enemy) override;

	// Java: @Override public int attackProc(Char enemy, int damage) (:155-167)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public void updateSpriteState() (:170-176)
	void updateSpriteState() override;

	// Java: @Override protected boolean doAttack(Char enemy) (:179-228).
	//
	// C++ SHADOW, NOT AN OVERRIDE: Mob::doAttack(Char*) is non-virtual in
	// the frozen base (Mob.h), so Mob::Hunting's static Mob::doAttack call
	// cannot dispatch here; direct calls on a Goo (and tests) bind here,
	// exactly like DM100::doAttack.
	bool doAttack(Char* enemy);

	// Java: @Override public boolean attack(Char enemy, float dmgMulti,
	// float dmgBonus, float accMulti) (:231-241).
	//
	// C++ SHADOW, NOT AN OVERRIDE: Char::attack's four-argument overload is
	// non-virtual in the frozen base (Char.h), so Char::attack(Char*) binds
	// Char's body. Direct calls (and Goo::doAttack's synchronous headless
	// path) spell Goo::attack to keep Java's dispatch.
	bool attack(Char* enemy, float dmgMulti, float dmgBonus, float accMulti);

	// Java: @Override protected boolean getCloser(int target) (:244-250) /
	// getFurther(int target) (:253-259). C++ SHADOWS of Mob's non-virtual
	// methods, same divergence as doAttack.
	bool getCloser(int target);
	bool getFurther(int target);

	// Java: @Override public void damage(int dmg, Object src) (:262-280)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public void die(Object cause) (:283-309). The cause
	// parameter is gone with Char's; see the .cpp for the unported drops.
	void die() override;

	// Java: @Override public void notice() (:312-324). C++ SHADOW of Mob's
	// non-virtual notice(), same divergence as doAttack.
	void notice();

	// Java: @Override public void storeInBundle(Bundle bundle) (:330-336)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:339-348)
	void restoreFromBundle(spd::Bundle& bundle) override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
