// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// ToxicImbue (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/ToxicImbue.java (132 lines): a 50-turn POSITIVE weapon imbue that
//   spreads ToxicGas around its holder every turn while `left > 0` (54 units
//   of gas total: 6 per non-solid neighbour, the rest concentrated on the
//   holder's own cell), lingers 5 turns past zero, and makes the holder
//   immune to ToxicGas and Poison (attachTo strips Poison).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class ToxicImbue : public Buff {
public:
	// Java's instance initializer (:37-40): POSITIVE + announced.
	ToxicImbue();

	// Java: public static final float DURATION = 50f; (:42).
	static constexpr float DURATION = 50.0f;

	// Java (:48-67): the "left" save key and its two mutators.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;
	void set(float duration);
	void extend(float duration);

	// Java: @Override public boolean act() (:69-91).
	bool act() override;

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	// Java (:123-131): the immunity-clearing attach.
	bool attachTo(Char& target) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java: protected float left; (:44)
	float left = 0.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
