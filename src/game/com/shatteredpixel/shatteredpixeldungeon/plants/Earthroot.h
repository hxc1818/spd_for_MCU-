// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Earthroot.java (158 lines) for the plant identity, activate() and the
// nested seed item type:
//
//   * the instance initializer (:40-43): image = 8 and seedClass = Seed.class;
//   * activate() (:46-60): the Warden Barkskin branch; the else branch's
//     Earthroot.Armor buff is a loud stub (see below);
//   * Seed (:62-70): plantClass and bones = true, plus image (an unported
//     asset id).
//
// WHAT IS A LOUD STUB:
//   * activate()'s Earthroot.Armor branch (:52-54) -- the Armor buff is a Buff
//     with a real act()/absorb() body and belongs to the Buff content family,
//     so it is not half-ported here.
//   * activate()'s heroFOV effect (:57-60) -- CellEmitter, EarthParticle and
//     PixelScene.shake.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

class Earthroot : public Plant {
public:
	const char* javaClassName() const override;
public:
	// Java (:40-43).
	Earthroot();

	// Java (:46-60).
	void activate(actors::Char* ch) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:62-70): public static class Seed extends Plant.Seed.
	class Seed : public Plant::Seed {
	public:
		Seed();

		const char* javaClassName() const override;

		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

	// Java (:72-158): public static class Armor extends Buff -- NOT PORTED.
	// It is a Buff with a real act()/absorb()/save body and belongs to the
	// Buff content family (the same policy Sungrass.Health follows).
};

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
