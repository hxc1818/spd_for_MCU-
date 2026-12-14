// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// WandEmpower (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/WandEmpower.java (86 lines): a POSITIVE Buff carrying a damage
//   boost and a number of remaining zaps, saved under "boost"/"left".
//   Wand::use() reads it (wands are unported; the buff is complete).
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

class WandEmpower : public Buff {
public:
	// Java: public int dmgBoost; (:60) / public int left; (:61).
	int32_t dmgBoost = 0;
	int32_t left = 0;

	// Java's instance initializer (:31-33): POSITIVE only.
	WandEmpower();

	// Java (:63-66): a new empower keeps the larger remaining zap count.
	void set(int32_t dmg, int32_t shots);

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
