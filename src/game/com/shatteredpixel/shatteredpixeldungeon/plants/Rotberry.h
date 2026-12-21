// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Rotberry.java (84 lines) for the plant identity, activate(), the
// wither() override and the nested seed item type:
//
//   * the instance initializer (:39-42): image = 0 and seedClass = Seed.class;
//   * activate() (:45-51): the Warden AdrenalineSurge branch, else the
//     ToxicGas blob;
//   * wither() (:54-63): uproot and the guaranteed seed drop through
//     Level::drop (the heap sprite drop is VFX);
//   * Seed (:65-83): plantClass, unique = true and the 30/3
//     value()/energyVal() overrides, plus image (an unported asset id).
//
// wither()'s heroFOV burst (:57-59) is ported: CellEmitter.get(pos).burst(
// LeafParticle.GENERAL, 6); the emitter is null without an active GameScene,
// so a headless run skips the burst.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

class Rotberry : public Plant {
public:
	const char* javaClassName() const override;
public:
	// Java (:39-42).
	Rotberry();

	// Java (:45-51).
	void activate(actors::Char* ch) override;

	// Java (:54-63).
	void wither() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:65-83): public static class Seed extends Plant.Seed.
	class Seed : public Plant::Seed {
	public:
		Seed();

		// Java (:74-77).
		int value() override;

		// Java (:79-82).
		int energyVal() override;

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
