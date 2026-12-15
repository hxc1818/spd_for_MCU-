// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// MindVision (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/MindVision.java (54 lines): a POSITIVE FlavourBuff that lets the
//   hero sense creatures through walls.
//     * DURATION = 20f (:30) and the public `distance` field (default 2,
//       :32) are read by the level's field-of-view code;
//     * icon() is BuffIndicator.MIND_VISION (:39-41) and the fade is the
//       remaining DURATION fraction (:44-46);
//     * detach() refreshes the hero's vision (:49-53) -- Dungeon.observe()
//       is a loud stub in this build, GameScene.updateFog() is rendering.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class MindVision : public FlavourBuff {
public:
	// Java: public static final float DURATION = 20f; (:30).
	static constexpr float DURATION = 20.0f;

	// Java's instance initializer (:34-36): POSITIVE.
	MindVision();

	// Java: public int distance = 2; (:32).
	int32_t distance = 2;

	int32_t icon() override;
	float iconFadePercent() override;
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
