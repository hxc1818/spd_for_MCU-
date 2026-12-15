// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// MagicalSight (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/MagicalSight.java (74 lines): a POSITIVE FlavourBuff that lets the
//   hero see through walls at DISTANCE while removing Blindness.
//     * DURATION = 50f (:32) and DISTANCE = 12 (:34);
//     * attachTo() (:56-62) detaches Blindness after a successful attach;
//     * detach() refreshes vision (:65-69);
//     * immunities contains Blindness (:71-74);
//     * icon is MIND_VISION with a green tint (:41-53).
//
// Dungeon.observe() is a loud stub here (the sight family is unported), and
// GameScene.updateFog() is rendering only -- see MagicalSight.cpp.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class MagicalSight : public FlavourBuff {
public:
	// Java: public static final float DURATION = 50f; (:32) /
	// public static final int DISTANCE = 12; (:34).
	static constexpr float DURATION = 50.0f;
	static constexpr int32_t DISTANCE = 12;

	// Java's two instance initializers (:36-38 POSITIVE, :71-74 Blindness
	// immunity).
	MagicalSight();

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	bool attachTo(Char& target) override;
	void detach() override;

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
