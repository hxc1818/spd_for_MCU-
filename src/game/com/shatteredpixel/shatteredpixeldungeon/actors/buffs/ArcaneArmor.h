// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// ArcaneArmor (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/ArcaneArmor.java (120 lines): "a magical version of barkskin,
//   essentially" -- a POSITIVE Buff whose stored level decays one per
//   interval turn, with a set() that prefers high value + low interval and a
//   delay() that just postpones the next tick.
//
// The icon is BuffIndicator.ARMOR (already in ui/BuffIndicator.h) with the
// magenta hardlight tint; the fade is hero-level scaled and the desktop text
// is the raw level.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class ArcaneArmor : public Buff {
public:
	// Java's instance initializer (:33-35): POSITIVE only.
	ArcaneArmor();

	// Java: @Override public boolean act() (:40-56).
	bool act() override;

	// Java: public int level() (:58-60).
	int32_t level() const;

	// Java: public void set(int value, int time) (:62-69) -- override the
	// stored bonus only when sqrt(interval)*level < sqrt(time)*value.
	void set(int value, int time);

	// Java: public void delay(float value) (:71-73).
	void delay(float value);

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	// Java (:107-119): the "interval"/"level" save keys.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private int level = 0; (:37)
	int32_t level_ = 0;
	// Java: private int interval = 1; (:38)
	int32_t interval = 1;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
