// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfBlastWave (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   WandOfBlastWave.java (295 lines):
//
//   * the instance initializer (:58-62): collisionProperties = PROJECTILE;
//   * min(int) = 1+lvl / max(int) = 3+3*lvl (:64-70);
//   * onZap(bolt) (:72-118): the AOE cell press over NEIGHBOURS9 (skipping a
//     TenguDartTrap), the NEIGHBOURS8 char scan (wandProc, non-ALLY damage,
//     then throwChar with strength round(1.5 + buffedLvl()/2)) and the centre
//     char (wandProc, damage, then throwChar with strength buffedLvl()+3);
//   * throwChar (:120-193): the BOSS power halving, the min(dist, power)
//     clamp, the rooted/IMMOVABLE early outs, the LARGE openSpace cap, the
//     occupied-destination step-back, the Pushing callback body (inlined: the
//     cancel guard, ch.pos = newPos, the wall-impact damage with its
//     Knockback source, Paralysis.prolong(1 + dist/2f), the hero-death tail,
//     the closeDoors OPEN_DOOR leave, occupyCell and the heroFOV observe);
//   * Knockback (:195) and BWaveOnHitTracker (:212) as nested classes;
//   * onHit (:197-210) up to the unported damage roll;
//   * upgradeStat2 (:214-217);
//   * the identity/Messages seams and SPD_REGISTER_CLASS.
//
// LOUD STUBS (abort naming the missing dependency, never a silent no-op):
//   * onHit's damage roll: BlastWave and Sample.
//   * fx(): the FORCE MagicMissile is VFX (staffFx is ported).
//   * the hero-death tail of throwChar keeps a refusal only when the caller
//     could not name its cause's class: the cause is a const void*. Callers
//     that pass causeClass/friendlyMagic run Badges, GLog and Dungeon.fail.
//   * closeDoors over an OPEN_DOOR: Door::leave is unported.
//
// SKIPPED (visual/audio only, no headless state):
//   * Sample.INSTANCE.play(...) at every site;
//   * the BlastWave nested Image (:238-294) -- a ripple sprite with no
//     gameplay effect. Its calls in onZap/onHit are dropped;
//   * GameScene.updateFog(), the Sprite::place cancel and the Pushing actor
//     (visual-only; the callback body runs inline, as in RipperDemon/Ghoul).
//
// REPRESENTATION
//   * Java's `Object cause` is `const void*`, matching GeyserTrap::source: the
//     port has no common Object root. causeClass/friendlyMagic are port-only
//     companions (see throwChar): a const void* carries no RTTI.
//   * Java's `Ballistica trajectory` is passed by const reference: the body
//     only reads path/dist.
//   * Java's `1 + finalDist/2f` is kept as float arithmetic.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

// Java: public class WandOfBlastWave extends DamageWand (:56).
class WandOfBlastWave : public DamageWand {
public:
	const char* javaClassName() const override;

	// Java (:58-62): the instance initializer (image is an unported asset id;
	// collisionProperties = Ballistica.PROJECTILE).
	WandOfBlastWave();
	~WandOfBlastWave() override = default;

	// Java (:64-70). The using-declarations restore DamageWand's no-arg
	// overloads next to these (C++ hides base overloads by name).
	using DamageWand::min;
	int min(int32_t lvl) override;
	using DamageWand::max;
	int max(int32_t lvl) override;

	// Java (:72-118). The Ballistica is threaded through the base override.
	void onZap(const mechanics::Ballistica& bolt) override;
	// The port-only no-arg seam (Wand.h) stays visible for
	// tests/items/test_wand_blastwave.cpp's fatal case.
	using Wand::onZap;

	// Java (:120-193). `cause` is Java's Object; see the representation note.
	// causeClass/friendlyMagic are port-only: a const void* carries no RTTI,
	// so an items caller that knows its type passes the class Dungeon::fail
	// records and whether Java's `cause instanceof Wand
	// || cause instanceof Weapon.Enchantment` holds. A caller that cannot say
	// leaves them null/false, and the hero-death tail refuses loudly instead
	// of guessing.
	static void throwChar(actors::Char& ch,
	                      const mechanics::Ballistica& trajectory, int32_t power,
	                      bool closeDoors, bool collideDmg, const void* cause,
	                      const spd::Class* causeClass = nullptr,
	                      bool friendlyMagic = false);

	// Java (:195): public static class Knockback{} -- the damage source's
	// identity (`new Knockback()`); carries no state.
	struct Knockback {};

	// Java (:197-210). PARTIAL: the paralysis detach is real; the damage roll
	// (Hero.heroDamageIntRange) is a loud stub.
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:212): public static class BWaveOnHitTracker extends FlavourBuff{}
	// -- the brief re-proc immunity.
	class BWaveOnHitTracker;

	// Java (:214-217).
	spd::String upgradeStat2(int32_t level) override;

	// Java (:219-227) fx(Ballistica, Callback) / (:229-236) staffFx(...).
	// The FORCE bolt animation is VFX; the callback and ZAP sound are real.
	void fx(const mechanics::Ballistica& bolt,
	        const spd::Ref<com::watabou::utils::Callback>& callback) override;
	void staffFx(weapon::melee::MagesStaff::StaffParticle& particle) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:212). Out of line for symmetry with WandOfMagicMissile::MagicCharge:
// the nested definition keeps the enclosing class body small.
class WandOfBlastWave::BWaveOnHitTracker : public actors::buffs::FlavourBuff {
public:
	BWaveOnHitTracker() = default;
	~BWaveOnHitTracker() override = default;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
