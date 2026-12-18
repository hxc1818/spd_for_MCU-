// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfCorrosion (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   WandOfCorrosion.java (137 lines):
//
//   * the class identity on Wand (:49) and the initializer's
//     collisionProperties = STOP_TARGET | STOP_SOLID (:51-55);
//   * onZap(Ballistica) (:57-79): the CorrosiveGas seed (50 + 10*buffedLvl
//     volume), setStrength(2 + buffedLvl, getClass()), the 3x3 wandProc sweep
//     with the DwarfKing boss-badge invalidation, and the pressCell fallback
//     when no char stands on the collision cell;
//   * onHit(...) (:92-108): the (lvl+1)/(lvl+3) proc chance, the Ooze
//     application scaled by powerMulti;
//   * statsDesc()/upgradeStat1()/upgradeStat2() (:120-136).
//
// SEAMS (the base Wand signatures dropped parameters this port cannot pass):
//   * Wand::onZap() has no Ballistica parameter (Wand.h), so onZap() refuses
//     loudly and the Java body lives in the onZap(Ballistica) overload.
//   * Wand::onHit() has no MagesStaff parameter; Java's body never uses the
//     staff, so the whole signature is representable.
//   * fx() is a visual seam (MagicMissile, Sample): loud stub. staffFx is
//     ported.
//
// LOUD STUBS beyond the seams: Wand::wandProc() is itself a base loud stub, so
// a bolt that hits a char refuses there (the same limit WandOfLightning's
// tests document).
//
// ASSETS: image = ItemSpriteSheet.WAND_CORROSION (:52) is unported; image_
// keeps Item's default 0, the WandOfMagicMissile policy.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

// Java: public class WandOfCorrosion extends Wand (:49).
class WandOfCorrosion : public Wand {
public:
	const char* javaClassName() const override;

	// Java (:51-55): the instance initializer.
	WandOfCorrosion();
	~WandOfCorrosion() override = default;

	// Java (:57-79). Base seam: Wand::onZap() dropped the bolt parameter.
	void onZap() override;
	// The Java body, reachable through the ported Ballistica.
	void onZap(const mechanics::Ballistica& bolt);

	// Java (:92-108).
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:81-90). Base seam: MagicMissile, the hero sprite and Sample.
	void fx() override;

	// Java (:110-118). Grey-to-orange motes falling.
	void staffFx(weapon::melee::MagesStaff::StaffParticle& particle) override;

	// Java (:120-126).
	spd::String statsDesc() override;

	// Java (:128-136).
	spd::String upgradeStat1(int32_t level) override;
	spd::String upgradeStat2(int32_t level) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
