// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Icecap
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Icecap.java (68 lines) for the plant identity, activate() and the nested
// seed item type:
//
//   * the instance initializer (:39-42): image = 4 and seedClass = Seed.class;
//   * activate() (:45-59): the Warden FrostImbue branch and the NEIGHBOURS9
//     freeze/mob scan;
//   * Seed (:61-66): plantClass, plus image (an unported asset id).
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

class Icecap : public Plant {
public:
	const char* javaClassName() const override;
public:
	// Java (:39-42).
	Icecap();

	// Java (:45-59).
	void activate(actors::Char* ch) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:61-66): public static class Seed extends Plant.Seed.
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
