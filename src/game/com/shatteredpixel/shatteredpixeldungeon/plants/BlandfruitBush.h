// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.plants.BlandfruitBush
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   BlandfruitBush.java (46 lines) for the plant identity and the nested seed
// item type:
//
//   * the instance initializer (:30-32): image = 12 (no seedClass -- Java's
//     comment says the seed is never dropped);
//   * activate() (:35-37): a loud stub (Blandfruit is unported);
//   * Seed (:40-46): plantClass.
//
// WHAT IS A LOUD STUB: activate() -- the Blandfruit item is unported (and
// Level::drop is itself a loud stub; the heap sprite is VFX).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

class BlandfruitBush : public Plant {
public:
	const char* javaClassName() const override;
public:
	// Java (:30-32).
	BlandfruitBush();

	// Java (:35-37).
	void activate(actors::Char* ch) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:40-46): public static class Seed extends Plant.Seed.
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
