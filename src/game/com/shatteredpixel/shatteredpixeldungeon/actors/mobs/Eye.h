// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Eye (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Eye.java (286 lines)
//
// WHAT THIS IS: the Evil Eye, a flying demonic caster. Its "deathgaze" is a
// charged beam. canAttack() aims a STOP_SOLID Ballistica at a visible enemy,
// doAttack() first charges (spending twice the attack delay), and the next
// doAttack() fires deathGaze(): every char on subPath(1, dist) is hit for
// NormalIntRange(30, 50), and every flamable cell on the beam is destroyed.
// While charged, damage() takes only a quarter of the incoming damage. The
// beam state (beamTarget / beamCooldown / beamCharged) is part of the save.
//
// PORTED IN FULL: the instance initializer (:50-68), damageRoll (:70-73),
// attackSkill (:75-78), drRoll (:80-83), canAttack's aim/charge bookkeeping
// (:90-108), act's beam bookkeeping and cooldown tick (:110-123), doAttack's
// branch selection and charge/fire spends (:125-150), damage's quartering
// (:152-156), die's flying reset (:158-162), deathGaze's beam walk, char hits,
// terrain destruction and beam reset (:167-219), the three save keys
// (:248-267), the resistances block (:269-273) and the Hunting state
// (:275-285).
//
// SEAMS / LIMITATIONS (unported dependencies, documented at each site in the
// .cpp):
//   * CharSprite (EyeSprite::charge/idle/turnTo/zap) -- the sprite package is
//     unported. With the headless null sprite the visual call is skipped; a
//     non-null sprite refuses loudly. When heroFOV makes Java take the
//     animated zap-and-callback path, the port refuses instead of silently
//     skipping the delayed deathGaze.
//   * the heroFOV flash/PurpleParticle burst and the miss showStatus line --
//     sprite VFX, refused when a hero FOV makes them run.
//   * Dungeon.observe() -- a loud stub. It only refreshes the hero's view, so
//     with no hero it is skipped (Java would NPE); a hero refuses.
//   * Badges/Dungeon.fail/GLog -- the hero-killed tail of deathGaze refuses.
//   * AscensionChallenge.statModifier -- exactly 1 without the buff; a hero
//     carrying it refuses (the Shaman/Warlock convention).
//   * Dewdrop -- not ported. The constructor stores its dotted class name in
//     Mob's Class slot, and createLoot()'s dew branch refuses; the SEED and
//     STONE branches are real Generator calls.
//   * WandOfDisintegration and DisintegrationTrap resistances are stored as
//     dotted class names (Char's resistances are strings under -fno-rtti).
//
// The class registers itself by hand in Eye.cpp, so the generated save
// registry drops its stub.
#pragma once

#include <cstdint>
#include <optional>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Eye : public Mob {
public:
	Eye();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:70-73)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:75-78)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:80-83)
	int32_t drRoll() override;

	// Java: @Override protected boolean canAttack(Char enemy) (:90-108).
	// With no beam cooldown, aims STOP_SOLID at a visible, non-charmed enemy
	// and records the aim; otherwise answers super.canAttack (or the pending
	// charge).
	bool canAttack(Char* enemy) override;

	// Java: @Override protected boolean act() (:110-123)
	bool act() override;

	// Java: @Override protected boolean doAttack(Char enemy) (:125-150).
	//
	// C++ SHADOW, NOT AN OVERRIDE: Mob::doAttack(Char*) is non-virtual in the
	// frozen base (Mob.h), so Mob::Hunting's static Mob::doAttack call cannot
	// dispatch here; direct calls on an Eye (and Eye::Hunting, and tests) bind
	// here, exactly like Warlock/Shaman/DM100.
	bool doAttack(Char* enemy);

	// Java: @Override public void damage(int dmg, Object src) (:152-156).
	// Quarters the damage while the beam is charged.
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public void die(Object cause) (:158-162). The cause
	// Object is gone with Char's signature (Char.h); only the flying reset is
	// Eye's own behaviour.
	void die() override;

	// Java: public void deathGaze() (:167-219). Fires the charged beam:
	// destroys flamable terrain, hits every char on the path, arms the
	// cooldown and clears the beam. A no-op unless the beam is charged, has
	// no cooldown and exists.
	void deathGaze();

	// Java: @Override public Item createLoot() (:221-246)
	spd::Ref<items::Item> createLoot() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:252-258)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle)
	// (:260-267)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public boolean beamCharged; (:88)
	bool beamCharged = false;

	// Java: private int beamTarget = -1; (:86) and private int beamCooldown;
	// (:87). Private in Java; public here so the unit test can set and read
	// them (compare DM200::ventCooldown).
	int32_t beamTarget = -1;
	int32_t beamCooldown = 0;

	// Java: private Ballistica beam; (:85) -- Java null is an empty optional.
	// Private in Java; public here for the test's beam-cleared check.
	std::optional<mechanics::Ballistica> beam;

	// Java: private class Hunting extends Mob.Hunting (:275-285). Private in
	// Java; public here so the test can drive it (compare DM200::Hunting).
	class Hunting : public Mob::Hunting {
	public:
		explicit Hunting(Eye& e) : Mob::Hunting(e), eye_(e) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		// mob_ is already the Mob& base; Eye& keeps the Eye surface
		// (canAttack/doAttack/beamCharged) reachable without a cast.
		Eye& eye_;
	};
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
