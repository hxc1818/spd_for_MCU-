// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Blindweed
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Blindweed.java (74 lines) for the plant identity, activate() and the
// nested seed item type:
//
//   * the instance initializer (:40-43): image = 11 and seedClass = Seed.class
//     (the binary name here);
//   * activate() (:46-65): the Warden Invisibility branch, the Blindness +
//     Cripple branch, and the mob HazardAssistTracker/state/beckon work;
//   * Seed (:67-73): plantClass, plus image (an unported asset id).
//
// activate()'s heroFOV burst (:62-64) is ported: CellEmitter.get(pos).burst(
// Speck.factory(Speck.LIGHT), 4). The emitter is null without an active
// GameScene, so a headless run skips the burst.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

class Blindweed : public Plant {
public:
	const char* javaClassName() const override;
public:
	// Java (:40-43).
	Blindweed();

	// Java (:46-65).
	void activate(actors::Char* ch) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:67-73): public static class Seed extends Plant.Seed.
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
