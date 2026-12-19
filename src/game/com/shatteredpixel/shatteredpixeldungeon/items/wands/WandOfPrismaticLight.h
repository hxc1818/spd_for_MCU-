// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfPrismaticLight (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   WandOfPrismaticLight.java (179 lines):
//
//   * the class identity on DamageWand (:52), the initializer's
//     collisionProperties = MAGIC_BOLT (:54-58), min(int) = 1+lvl and
//     max(int) = 5+3*lvl (:60-66);
//   * onZap(Ballistica) (:68-85): affectMap, the short-view-distance Light
//     prolong (2+lvl under the Darkness challenge, 10+5*lvl otherwise), then
//     wandProc + affectTarget on the collision char;
//   * affectTarget(Char) (:87-107): the 3-in-(5+lvl) Blindness chance, the
//     DEMONIC/UNDEAD 4/3 damage bonus, and the plain damage otherwise;
//   * affectMap(Ballistica) (:109-139): discoverable -> mapped, the SECRET
//     terrain discovery of the 3x3 around every beam cell;
//   * upgradeStat2()/upgradeStat3() (:141-153);
//   * onHit(...) (:163-167): the Cripple prolong;
//   * fx() plays the RAY sound and runs the callback; the LightRay beam is
//     VFX. staffFx is ported.
//
// SEAMS (the base Wand signatures dropped parameters this port cannot pass):
//   * Wand::onHit() has no MagesStaff parameter. Java reads
//     staff.buffedLvl(); MagesStaff::updateWand keeps the imbued wand's level
//     equal to the staff's, so buffedLvl() is the same value on the real proc
//     path (documented divergence; the seam offers nothing better).
//
// LOUD STUBS beyond the seams: Wand::wandProc() and DamageWand::damageRoll()
// are base loud stubs (a Probe overrides damageRoll for the tests). The
// particle/audio tail of affectMap/affectTarget is unported visuals.
//
// ASSETS: image = ItemSpriteSheet.WAND_PRISMATIC_LIGHT (:55) is unported;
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

// Java: public class WandOfPrismaticLight extends DamageWand (:52).
class WandOfPrismaticLight : public DamageWand {
public:
	const char* javaClassName() const override;

	// Java (:54-58): the instance initializer.
	WandOfPrismaticLight();
	~WandOfPrismaticLight() override = default;

	// Java (:60-66). The using-declarations restore DamageWand's no-arg
	// overloads next to these (C++ hides base overloads by name).
	using DamageWand::min;
	int min(int32_t lvl) override;
	using DamageWand::max;
	int max(int32_t lvl) override;

	// Java (:68-85). The Ballistica is threaded through the base override.
	void onZap(const mechanics::Ballistica& beam) override;

	// Java (:163-167).
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:141-153).
	spd::String upgradeStat2(int32_t level) override;
	spd::String upgradeStat3(int32_t level) override;

	// Java (:155-161). The LightRay beam is VFX; the RAY sound and callback
	// are real.
	void fx(const mechanics::Ballistica& bolt,
	        const spd::Ref<com::watabou::utils::Callback>& callback) override;

	// Java (:169-177). A random full-spectrum colour radiating outward.
	void staffFx(weapon::melee::MagesStaff::StaffParticle& particle) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:87-107). Private in Java; protected for the Probe tests.
	void affectTarget(actors::Char& ch);

	// Java (:109-139). Private in Java; protected for the Probe tests.
	void affectMap(const mechanics::Ballistica& beam);
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
