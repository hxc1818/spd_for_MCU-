// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Sungrass.java (171 lines)
// for the plant identity and its seed item:
//
//   * the instance initializer (:41-44): image = 3 (a literal in Java) and
//     seedClass = Seed.class (the binary name here);
//   * Seed (:62-70): image (unported asset id), plantClass, bones = true;
//   * activate() (:46-60) as far as the headless build can go.
//
// WHAT IS A LOUD STUB: activate() -- Hero/Warden/Healing, the Health buff,
// CellEmitter/ShaftParticle. The nested Health buff (:72-170) is NOT ported:
// it is a Buff with a real act() body and belongs to the Buff content family.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

class Sungrass : public Plant {
public:
	const char* javaClassName() const override;
public:
	// Java (:41-44).
	Sungrass();

	// Java (:46-60). LOUD STUB for any non-null char or visible cell.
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
};

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
