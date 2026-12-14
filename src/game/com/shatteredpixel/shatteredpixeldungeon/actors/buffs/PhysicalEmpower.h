// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// PhysicalEmpower (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/PhysicalEmpower.java (91 lines): a POSITIVE Buff carrying a damage
//   boost and remaining hits, saved under "boost"/"left"; set() only accepts
//   an offer whose total damage beats the current one.
//
// HEADLESS REDUCTION: iconFadePercent() reads
// Dungeon.hero.pointsInTalent(Talent.STRENGTHENING_MEAL). With no hero,
// Java NPEs; the port takes the empty-talent-map answer 0, exactly what
// Hero::pointsInTalent already returns in this build. With a hero, the real
// (currently 0) points are read.
//
// NOT PORTED: tintIcon(Image&) -- Image is unported; refuses loudly.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class PhysicalEmpower : public Buff {
public:
	// Java: public int dmgBoost; (:63) / public int left; (:64).
	int32_t dmgBoost = 0;
	int32_t left = 0;

	// Java's instance initializer (:33-35): POSITIVE only.
	PhysicalEmpower();

	// Java (:66-71): keep the offer with the higher dmg*hits product.
	void set(int32_t dmg, int32_t hits);

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
