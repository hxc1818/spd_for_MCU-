// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfFrost (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   WandOfFrost.java (168 lines):
//
//   * the class identity on DamageWand (:44), min(int) = 2+lvl and
//     max(int) = 8+5*lvl (:50-56);
//   * onZap(Ballistica) (:58-110): the heap freeze, the Fire blob clear, the
//     EternalFire clear (see below), the frozen-target early return, the
//     Chill-scaled damage (6.67% less per turn, capped at 10 turns), wandProc,
//     ch.damage, and the Chill application after the hit -- 4+lvl turns on
//     water, 2+lvl otherwise;
//   * onHit(...) (:127-154): the Chill-remaining proc chance
//     (floor(cooldown)-1)/9 scaled by procChanceMultiplier, and the delayed
//     FrostProc that applies Frost on the next actor turn so the staff hit's
//     damage cannot break the freeze;
//   * upgradeStat2() = 2 + level (:112-115);
//   * fx() as a loud stub (MagicMissile, Sample); staffFx is ported.
//
// The nested FrostProc is the port's named stand-in for Java's anonymous
// FlavourBuff (:142-151): C++ has no anonymous classes. It is a concrete
// Bundlable subclass, so it is registered like any other nested buff.
//
// SEAMS: Wand::onZap() has no Ballistica parameter (Wand.h), so onZap()
// refuses loudly and the Java body lives in the onZap(Ballistica) overload.
// Wand::onHit() has no MagesStaff parameter; Java's body never uses the staff.
//
// LOUD STUBS beyond the seams: Wand::wandProc() and DamageWand::damageRoll()
// are base loud stubs (a Probe below overrides damageRoll for the tests).
//
// ASSETS: image = ItemSpriteSheet.WAND_FROST (:47) is unported; image_ keeps
// Item's default 0.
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

// Java: public class WandOfFrost extends DamageWand (:44).
class WandOfFrost : public DamageWand {
public:
	const char* javaClassName() const override;

	WandOfFrost();
	~WandOfFrost() override = default;

	// Java (:50-56). The using-declarations restore DamageWand's no-arg
	// overloads next to these (C++ hides base overloads by name).
	using DamageWand::min;
	int min(int32_t lvl) override;
	using DamageWand::max;
	int max(int32_t lvl) override;

	// Java (:58-110). Base seam: Wand::onZap() dropped the bolt parameter.
	void onZap() override;
	// The Java body, reachable through the ported Ballistica.
	void onZap(const mechanics::Ballistica& bolt);

	// Java (:127-154).
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:112-115).
	spd::String upgradeStat2(int32_t level) override;

	// Java (:117-125). Base seam: MagicMissile, the hero sprite and Sample.
	void fx() override;

	// Java (:156-166). Ice-blue motes with a slight downward pull.
	void staffFx(weapon::melee::MagesStaff::StaffParticle& particle) override;

	// Java (:142-151): the anonymous VFX-priority FlavourBuff, named here.
	class FrostProc;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:89-93), extracted: the Chill-scaled damage.
	// (int)Math.round(damage * Math.pow(0.9333f, chillTurns)).
	static int32_t chillScaledDamage(int32_t damage, float chillTurns);

	// Java (:101-106), extracted: 4+lvl on water, 2+lvl otherwise.
	float chillDuration(bool onWater);
};

// Java (:142-151). Out of line because its base FlavourBuff must be
// complete. The Java class is anonymous; this name and binary name are the
// port's, and the registry restores it like any nested buff.
class WandOfFrost::FrostProc : public actors::buffs::FlavourBuff {
public:
	// Java's instance initializer: { actPriority = VFX_PRIO; }.
	FrostProc();
	~FrostProc() override = default;

	// Java's captured `powerMulti`.
	float powerMulti = 1.0f;

	// Java (:147-150): apply Frost, then FlavourBuff's expiry.
	bool act() override;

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
