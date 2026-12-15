// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Barkskin (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Barkskin.java (137 lines): a POSITIVE Buff whose stored level decays
//   one per interval turn, plus the two statics that let several instances
//   stack in duration while only the strongest bonus applies
//   (currentLevel) and merge same-interval instances (conditionallyAppend).
//
// The icon is BuffIndicator.BARKSKIN (24, file-local in the .cpp because
// ui/BuffIndicator.h belongs to the sibling worker this wave); the fade is
// talent-and-level scaled.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Barkskin : public Buff {
public:
	// Java's instance initializer (:33-35): POSITIVE only.
	Barkskin();

	// Java: @Override public boolean act() (:40-56).
	bool act() override;

	// Java: public int level() (:58-60).
	int32_t level() const;

	// Java: public void set(int value, int time) (:62-68).
	void set(int value, int time);

	// Java: public void delay(float value) (:70-72).
	void delay(float value);

	int32_t icon() override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	// Java (:99-114): the "interval"/"level" save keys.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:119-125): the strongest level over every attached instance.
	static int32_t currentLevel(Char& ch);

	// Java (:128-136): reset a same-interval instance, else append a new one.
	static void conditionallyAppend(Char& ch, int level, int interval);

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
