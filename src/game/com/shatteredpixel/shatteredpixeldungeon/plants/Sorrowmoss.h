// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Sorrowmoss
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Sorrowmoss.java (69 lines) for the plant identity, activate() and the
// nested seed item type:
//
//   * the instance initializer (:39-42): image = 6 and seedClass = Seed.class;
//   * activate() (:45-60): the Warden ToxicImbue branch, the mob
//     HazardAssistTracker, the depth-scaled Poison and the visual burst;
//   * Seed (:62-67): plantClass, plus image (an unported asset id).
//
// activate()'s heroFOV burst (:57-59) is ported: CellEmitter.center(pos).burst(
// PoisonParticle.SPLASH, 3); the emitter is null without an active GameScene,
// so a headless run skips the burst.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

class Sorrowmoss : public Plant {
public:
	const char* javaClassName() const override;
public:
	// Java (:39-42).
	Sorrowmoss();

	// Java (:45-60).
	void activate(actors::Char* ch) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:62-67): public static class Seed extends Plant.Seed.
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
