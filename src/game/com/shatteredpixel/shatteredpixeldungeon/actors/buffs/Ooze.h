// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Ooze (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Ooze.java (131 lines): a NEGATIVE, announced DOT buff with a
//   20-turn DURATION.
//     * act() is washed away by water before it acts (:68-71) and again after
//       (:99-101); damage scales with Dungeon.scalingDepth() (1/2 turn in the
//       sewers, exactly 1 at depth 5, 1 + depth/5 below);
//     * set/extend manage the remaining duration and invalidate Char's
//       incoming-DOT cache;
//     * totalIncomingDMG() mirrors the same depth table.
//
// The hero-death branch (Dungeon.fail + GLog) refuses loudly when the target
// is the hero; with no hero, Java's branch has no subject.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Ooze : public Buff, public Buff::DOTbuff {
public:
	// Java: public static final float DURATION = 20f; (:32)
	static constexpr float DURATION = 20.0f;

	Ooze();

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	int32_t icon() override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	void set(float left);
	void extend(float duration);

	bool act() override;
	void detach() override;

	int32_t totalIncomingDMG() override;
	Buff::DOTbuff* asDOTbuff() override { return this; }

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private float left; (:36) / private boolean acted = false; (:37)
	float left = 0.0f;
	bool acted = false;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
