// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Firebloom.java (71 lines) for the plant identity, activate() and the
// nested seed item type:
//
//   * the instance initializer (:41-44): image = 1 and seedClass = Seed.class;
//   * activate() (:47-62): the Warden FireImbue branch, the mob
//     HazardAssistTracker, the Fire blob and the visual burst;
//   * Seed (:64-69): plantClass, plus image (an unported asset id).
//
// activate()'s heroFOV burst (:59-61) is ported: CellEmitter.get(pos).burst(
// FlameParticle.FACTORY, 5); the emitter is null without an active GameScene,
// so a headless run skips the burst.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

class Firebloom : public Plant {
public:
	const char* javaClassName() const override;
public:
	// Java (:41-44).
	Firebloom();

	// Java (:47-62).
	void activate(actors::Char* ch) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:64-69): public static class Seed extends Plant.Seed.
	class Seed : public Plant::Seed {
	public:
		Seed();

		const char* javaClassName() const override;

		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};
};

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
