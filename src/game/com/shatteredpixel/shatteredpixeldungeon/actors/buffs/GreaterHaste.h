// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// GreaterHaste (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/GreaterHaste.java (105 lines): "currently only applies to the
//   hero" -- a POSITIVE Buff that spends one stored move per turn (the
//   Duelist's lethal haste), draws BuffIndicator.HASTE with an orange tint,
//   and fades against 1 + 2*pointsInTalent(LETHAL_HASTE).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class GreaterHaste : public Buff {
public:
	// Java's instance initializer (:34-36): POSITIVE only.
	GreaterHaste();

	// Java: @Override public boolean act() (:40-47).
	bool act() override;

	// Java: public void spendMove() (:49-54).
	void spendMove();

	// Java: public void set(int time) (:56-58) /
	// public void extend(float duration) (:60-62).
	void set(int time);
	void extend(float duration);

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	// Java (:91-103): the "left" save key.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private int left; (:38)
	int32_t left = 0;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
