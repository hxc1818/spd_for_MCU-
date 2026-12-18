// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfDisintegration (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   WandOfDisintegration.java (165 lines):
//
//   * the class identity on DamageWand (:46) and the initializer's
//     collisionProperties = WONT_STOP (:48-52);
//   * min(int) = 2+lvl and max(int) = 8+4*lvl (:55-61);
//   * targetingPos() (:63-70): the target is kept unless the wand is cursed
//     AND known cursed, which falls back to Wand's (loud-stub) targeting;
//   * onZap(Ballistica) (:72-130): the penetrating beam walk over
//     subPath(1, min(distance(), beam.dist)) -- the terrain-bonus accounting
//     (terrainPassed starts at 2, the rounding-up equivalent of /3), the
//     undiscovered-passive-mob exemption, flammable terrain destruction, and
//     the per-char damage level level + (chars-1) + terrainBonus;
//   * distance() = buffedLvl*2 + 6 (:137-139);
//   * upgradeStat2() = 6 + level*2 (:141-144).
//
// SEAMS (the base Wand signatures dropped parameters this port cannot pass):
//   * Wand::onZap() has no Ballistica parameter (Wand.h), so onZap() refuses
//     loudly and the Java body lives in the onZap(Ballistica) overload.
//   * Wand::onHit() has no MagesStaff parameter; Java's body is empty
//     ("no direct effect, see magesStaff.reachfactor"), so the override is
//     a real no-op.
//   * fx() is a visual seam (Beam.DeathRay, DungeonTilemap, Sample): loud
//     stub. staffFx(MagesStaff.StaffParticle&) IS ported (:155-163).
//
// LOUD STUBS beyond the seams: Wand::wandProc() and DamageWand::damageRoll()
// are base loud stubs, so a beam that reaches a char refuses there (a test
// probe overrides damageRoll(int), the WandOfLivingEarth convention).
//
// ASSETS: image = ItemSpriteSheet.WAND_DISINTEGRATION (:49) is unported;
// image_ keeps Item's default 0.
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

// Java: public class WandOfDisintegration extends DamageWand (:46).
class WandOfDisintegration : public DamageWand {
public:
	const char* javaClassName() const override;

	// Java (:48-52): the instance initializer.
	WandOfDisintegration();
	~WandOfDisintegration() override = default;

	// Java (:55-61). The using-declarations restore DamageWand's no-arg
	// overloads next to these (C++ hides base overloads by name).
	using DamageWand::min;
	int min(int32_t lvl) override;
	using DamageWand::max;
	int max(int32_t lvl) override;

	// Java (:63-70).
	int32_t targetingPos(actors::hero::Hero* user, int32_t dst) override;

	// Java (:72-130). Base seam: Wand::onZap() dropped the bolt parameter.
	void onZap() override;
	// The Java body, reachable through the ported Ballistica.
	void onZap(const mechanics::Ballistica& beam);

	// Java (:132-135): no direct effect.
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:141-144).
	spd::String upgradeStat2(int32_t level) override;

	// Java (:146-153). Base seam: Beam.DeathRay, DungeonTilemap and Sample.
	void fx() override;

	// Java (:155-163). Dark violet sparks drifting up-right.
	void staffFx(weapon::melee::MagesStaff::StaffParticle& particle) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:137-139). Private in Java; protected for the Probe tests.
	int32_t distance();

	// Java (:123), extracted: level + (chars.size()-1) + terrainBonus.
	static int32_t beamDamageLevel(int32_t wandLevel, int32_t charCount,
	                               int32_t terrainBonus);
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
