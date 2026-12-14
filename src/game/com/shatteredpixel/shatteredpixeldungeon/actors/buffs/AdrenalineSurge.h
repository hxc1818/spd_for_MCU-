// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// AdrenalineSurge (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/AdrenalineSurge.java (107 lines): a POSITIVE Buff that hands out a
//   temporary Strength boost, one `boost` unit per `interval` turns, saved
//   under "boost"/"interval". Hero::STR() reads it by class name.
//
// DURATION is a mutable public static in Java (:31), so it stays a mutable
// static here -- not constexpr.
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

class AdrenalineSurge : public Buff {
public:
	// Java: public static float DURATION = 200f; (:31) -- mutable.
	static float DURATION;

	// Java's instance initializer (:33-35): POSITIVE only.
	AdrenalineSurge();

	// Java (:40-44): re-arm the boost and align the interval.
	void reset(int32_t boost, float interval);
	// Java (:46-48).
	void delay(float value);
	// Java (:50-52).
	int32_t boost();

	bool act() override;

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

private:
	// Java: private int boost; (:37) / private float interval; (:38).
	int32_t boost_ = 0;
	float interval = 0.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
