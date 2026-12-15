// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Stormvine
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Stormvine.java (63 lines) for the plant identity, activate() and the
// nested seed item type:
//
//   * the instance initializer (:36-39): image = 5 and seedClass = Seed.class;
//   * activate() (:42-54): the Warden Levitation branch, else the mob
//     HazardAssistTracker and Vertigo;
//   * Seed (:56-61): plantClass, plus image (an unported asset id).
//
// No visual effect in Java, so activate() is fully ported.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

class Stormvine : public Plant {
public:
	const char* javaClassName() const override;
public:
	// Java (:36-39).
	Stormvine();

	// Java (:42-54).
	void activate(actors::Char* ch) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:56-61): public static class Seed extends Plant.Seed.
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
