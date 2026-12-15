// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Awareness (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Awareness.java (41 lines): a POSITIVE FlavourBuff with a 2-turn
//   DURATION whose detach refreshes the hero's field of view.
//
// This header path, the namespace, the class name and DURATION are a
// cross-worker contract: sw-w24-wells consumes it as
//   Buff::prolong<buffs::Awareness>(hero, Awareness::DURATION)
// at integration.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Awareness : public FlavourBuff {
public:
	// Java: public static final float DURATION = 2f; (:33).
	static constexpr float DURATION = 2.0f;

	// Java's instance initializer (:29-31): POSITIVE.
	Awareness();

	// Java (:35-40): super.detach(), Dungeon.observe(), GameScene.updateFog().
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
