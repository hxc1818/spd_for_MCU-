// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfTransfusion (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   WandOfTransfusion.java (230 lines):
//
//   * the instance initializer (:55-59): collisionProperties = PROJECTILE
//     (image is an unported asset id);
//   * min(int) = 3+lvl / max(int) = 6+2*lvl (:61-69);
//   * the freeCharge flag (:71) and its save key "freecharge" (:216-228);
//   * onZap(bolt) (:73-146): the blood trail is visual-only; the collision
//     char is looked up and, for a Mob, wandProc runs, then zapTarget();
//   * zapTarget(Char) (:83-142), the per-target body of onZap after wandProc,
//     extracted so the Probe test can drive it (WandOfLightning's arc()
//     precedent) because Wand::wandProc is still a loud stub:
//       - an ALLY or charmed target is healed by 5% of the user's max HP plus
//         3*buffedLvl(), the overflow over max HP becoming a Barrier shield,
//         and the charge is paid as self-damage unless freeCharge was set;
//       - an ENEMY (or a Mimic) gives the user a Barrier of 5+buffedLvl(),
//         then charms living targets for Charm.DURATION/2 or deals damage to
//         the undead;
//   * onHit(...) (:160-171): when the defender is charmed by the attacker,
//     grant a free charge and a Barrier of 2*(5+buffedLvl()) times the proc
//     multiplier;
//   * statsDesc()/upgradeStat1..3 (:191-214);
//   * fx() (:173-180): LOUD STUB (Beam.HealthRay/Sample are unported);
//     staffFx(MagesStaff.StaffParticle&) (:181-189) IS ported.
//
// LOUD STUBS (abort naming the missing dependency, never a silent no-op):
//   * onZap() (the no-argument base seam): Wand.h reduced Java's
//     onZap(Ballistica) to no parameter; the real body is the overload.
//   * wandProc() inside onZap(): Wand::wandProc is itself a base loud stub.
//   * damageRoll() inside zapTarget() for undead: DamageWand's own stub
//     (Hero.heroDamageIntRange and WandEmpower).
//   * the hero-death tail of damageHero(): Badges, Dungeon.fail and GLog.
//   * fx().
//
// SKIPPED (visual/audio only, no headless state): Sample.INSTANCE.play at
// every site, CellEmitter/BloodParticle, the Speck bursts, the
// showStatusWithIcon calls, the Charm heart emitter and ShadowParticle.
//
// REPRESENTATION
//   * Java's `MagesStaff staff` parameter of onHit is dropped by Wand.h's
//     seam (MagesStaff is not involved in this wand's body).
//   * Java's `Callback callback` in fx is dropped with the whole method.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

// Java: public class WandOfTransfusion extends DamageWand (:53).
class WandOfTransfusion : public DamageWand {
public:
	const char* javaClassName() const override;

	// Java (:55-59): the instance initializer.
	WandOfTransfusion();
	~WandOfTransfusion() override = default;

	// Java (:61-69). The using-declarations restore DamageWand's no-arg
	// overloads next to these (C++ hides base overloads by name).
	using DamageWand::min;
	int min(int32_t lvl) override;
	using DamageWand::max;
	int max(int32_t lvl) override;

	// Java (:73-146). The base seam dropped the Ballistica parameter
	// (Wand.h), so the override refuses and the overload carries Java's body.
	void onZap() override;
	void onZap(const mechanics::Ballistica& beam);

	// Java (:160-171). The MagesStaff parameter is reduced away by the seam.
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:173-189).
	void fx() override;
	// Java (:181-189). Red blood motes radiating outward.
	void staffFx(weapon::melee::MagesStaff::StaffParticle& particle) override;

	// Java (:191-198) / (:200-214).
	spd::String statsDesc() override;
	spd::String upgradeStat1(int32_t level) override;
	spd::String upgradeStat2(int32_t level) override;
	spd::String upgradeStat3(int32_t level) override;

	// Java (:216-228).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:83-142): the part of onZap() after wandProc(). Private in Java;
	// protected here so the Probe test double can drive the ally/enemy
	// branches without the wandProc stub.
	void zapTarget(actors::Char& ch);

	// Java: private boolean freeCharge = false; (:71). Protected for the
	// Probe tests.
	bool freeCharge = false;

private:
	// Java (:149-158): the self-damage and its death tail.
	void damageHero(int32_t damage);
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
