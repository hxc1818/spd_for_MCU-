// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Frost (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Frost.java (146 lines): a NEGATIVE, announced FlavourBuff with a
//   10-turn DURATION.
//     * attachTo() removes Burning, then on a successful attach increments
//       Char.paralysed, removes Chill, freezes a hero potion/meat or a Thief's
//       stolen item (:51-104);
//     * detach() releases the paralysis count and, on water, re-applies Chill
//       for half its duration (:106-113);
//     * the second instance initializer makes Chill an immunity, so nothing
//       can chill what is frozen (:141-144).
//
// GUARDED, LOUD (each site in Frost.cpp names its Java lines):
//   * fx(): CharSprite.State.FROZEN/PARALYSED is unported;
//   * the hero's freezable-item block: Item::detachAll, GLog,
//     Potion::shatter and the meat replacement's collect()/drop();
//   * the VaultLevel exception: VaultLevel is unported, so no level can be an
//     instance of it today (the check is written by binary class name).
//
// tintIcon(Image&) IS ported: noosa Image/Visual exist and hardlight() is real.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Frost : public FlavourBuff {
public:
	// Java: public static final float DURATION = 10f; (:44).
	static constexpr float DURATION = 10.0f;

	// Java's instance initializers (:46-49 and :141-144): NEGATIVE +
	// announced, and Chill is an immunity.
	Frost();

	bool attachTo(Char& target) override;
	void detach() override;

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	void fx(bool on) override;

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
