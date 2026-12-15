// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Swiftthistle.java (219 lines) for the plant identity, activate() and the
// nested seed item type:
//
//   * the instance initializer (:43-46): image = 2 and seedClass = Seed.class;
//   * activate() (:49-56): the TimeBubble call (loud stub, see below) and the
//     Warden Haste branch;
//   * Seed (:58-65): plantClass, plus image (an unported asset id).
//
// WHAT IS A LOUD STUB: Buff.affect(ch, TimeBubble.class).reset() (:51) --
// Swiftthistle.TimeBubble (:70-219) is a Buff with a real act()/processTime/
// save body and belongs to the Buff content family, so it is not
// half-ported here (the same policy Sungrass.Health follows).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

class Swiftthistle : public Plant {
public:
	const char* javaClassName() const override;
public:
	// Java (:43-46).
	Swiftthistle();

	// Java (:49-56).
	void activate(actors::Char* ch) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:58-65): public static class Seed extends Plant.Seed.
	class Seed : public Plant::Seed {
	public:
		Seed();

		const char* javaClassName() const override;

		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

	// Java (:70-219): public static class TimeBubble extends Buff -- NOT
	// PORTED (see the header note).
};

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
