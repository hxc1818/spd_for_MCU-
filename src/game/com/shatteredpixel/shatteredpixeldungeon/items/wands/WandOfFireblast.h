// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfFireblast (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   WandOfFireblast.java (293 lines):
//
//   * the DamageWand identity (:56) and the initializer's
//     collisionProperties = Ballistica.WONT_STOP (:58-63);
//   * the charge-scaled damage window min(int) (:66-68) and max(int)
//     (:71-80): 1/2/3 charges pick 1/2/3 base and 2/8/18 max with 2/4/6
//     scaling;
//   * chargesPerCast() (:251-258): 30% of curCharges, rounded up, clamped
//     to 1..3, forced to 1 while cursed or while the caster carries
//     WildMagic's tracker;
//   * onZap(Ballistica) (:85-154): the cone's per-cell loop (skip the caster
//     cell, knock doors open, the near-caster ignition rule, Fire seeding,
//     collect affected chars), the wall-shot fallback, the adjacent
//     flammable-cell pass, and the per-char tail (wandProc, damage, Burning
//     reignite, Cripple at 2 charges, Paralysis at 3);
//   * the ConeAOE construction from fx() (:219-224): distance 3+2*charges
//     (5/7/9), degrees 30+20*charges (50/70/90), STOP_TARGET | STOP_SOLID |
//     IGNORE_SOFT_SOLID;
//   * statsDesc()/upgradeStat1..3() (:261-281);
//   * onHit()'s proc-chance loop (:160-177).
//
// SEAMS (the base Wand signatures dropped parameters this port cannot pass):
//   * Wand::onZap() has no Ballistica parameter (Wand.h), so onZap() refuses
//     loudly and the Java body lives in the onZap(Ballistica) overload.
//   * Wand::fx() has no Ballistica/Callback. buildCone(Ballistica) is the
//     non-visual half (ConeAOE is ported); fx() refuses at MagicMissile and
//     Sample.
//   * Wand::onHit() has no MagesStaff parameter; the Java body never uses the
//     staff, so the whole signature is representable.
//   * Wand::staffFx(MagesStaff.StaffParticle&) IS ported: orange sparks that
//     accelerate upward and scatter.
//
// LOUD STUBS beyond the seams (each names its missing dependency): the
// per-char tail's Wand::wandProc() and DamageWand::damageRoll(); the proc
// branch of onHit() (CellEmitter, Hero.heroDamageIntRange, Sample); the
// GameScene blob sprite in the headless seeding helper (GameScene::scene is
// null in the headless build, so seeding itself works). The buff tail of
// onZap is factored into applyBurnEffects() so it stays reachable/testable
// when wandProc/damageRoll refuse.
//
// WildMagic is NOT ported: chargesPerCast() checks its tracker buff by dotted
// name, exactly like Wand.cpp's buffedLvl().
//
// ASSETS: image = ItemSpriteSheet.WAND_FIREBOLT (:59) is unported; image_
// keeps Item's default 0, the WandOfMagicMissile policy.
#pragma once

#include <cstdint>
#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

// Java: public class WandOfFireblast extends DamageWand (:56).
class WandOfFireblast : public DamageWand {
public:
	const char* javaClassName() const override;

	// Java (:58-63): the instance initializer (image: an unported asset id;
	// collisionProperties = Ballistica.WONT_STOP).
	WandOfFireblast();
	~WandOfFireblast() override = default;

	// Java (:66-80). The using-declarations restore DamageWand's no-arg
	// overloads next to these (C++ hides base overloads by name).
	using DamageWand::min;
	int min(int32_t lvl) override;
	using DamageWand::max;
	int max(int32_t lvl) override;

	// Java: ConeAOE cone; (:82) -- package-private in Java, public here so
	// tests can inspect the built cone. Java's null is an empty optional.
	std::optional<mechanics::ConeAOE> cone;

	// Java (:85-154). Base seam: Wand::onZap() dropped the bolt parameter.
	void onZap() override;
	// The Java body, reachable through the ported Ballistica.
	void onZap(mechanics::Ballistica bolt);

	// Java (:157-212).
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:215-248). Base seam: the visuals (MagicMissile, Sample) are
	// unported; only the cone half is representable.
	void fx() override;
	// The cone half of fx() (:219-224), split out so it is reachable.
	void buildCone(mechanics::Ballistica bolt);

	// Java (:251-258).
	int chargesPerCast() override;

	// Java (:261-281).
	spd::String statsDesc() override;
	spd::String upgradeStat1(int32_t level) override;
	spd::String upgradeStat2(int32_t level) override;
	spd::String upgradeStat3(int32_t level) override;

	// Java (:284-291). Orange sparks accelerating upward.
	void staffFx(weapon::melee::MagesStaff::StaffParticle& particle) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:137-153), the buff tail of onZap's per-char block, factored
	// out: Burning::reignite always, Cripple at 2 charges, Paralysis at 3.
	void applyBurnEffects(actors::Char& ch, int32_t charges);

	// Java (:160-176), the inline proc-chance loop before the multiplier.
	float procChanceFor(actors::Char& defender);
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
