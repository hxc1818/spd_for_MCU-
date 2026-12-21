// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Starflower
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Starflower.java (76 lines) for the plant identity, activate() and the
// nested seed item type:
//
//   * the instance initializer (:37-40): image = 9 and seedClass = Seed.class;
//   * activate() (:43-56): the Bless prolong, the Warden Recharging branch;
//   * Seed (:58-74): plantClass, the 30/3 value()/energyVal() overrides, plus
//     image (an unported asset id).
//
// The Flare burst (:47-49) and the SpellSprite charge flash (:52) are ported:
// both are anchored to ch.sprite, so a headless char (null sprite) or a
// detached sprite skips them while the Bless/Recharging buffs still apply.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

class Starflower : public Plant {
public:
	const char* javaClassName() const override;
public:
	// Java (:37-40).
	Starflower();

	// Java (:43-56).
	void activate(actors::Char* ch) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:58-74): public static class Seed extends Plant.Seed.
	class Seed : public Plant::Seed {
	public:
		Seed();

		// Java (:67-69).
		int value() override;

		// Java (:72-74).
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
