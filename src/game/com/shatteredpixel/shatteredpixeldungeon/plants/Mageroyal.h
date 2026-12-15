// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Mageroyal
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Mageroyal.java (64 lines) for the plant identity, activate() and the
// nested seed item type:
//
//   * the instance initializer (:36-39): image = 7 and seedClass = Seed.class;
//   * activate() (:42-55): PotionOfHealing.cure and the Warden BlobImmunity
//     branch;
//   * Seed (:57-62): plantClass, plus image (an unported asset id).
//
// The GLog "refreshed" line (:49) is a message-only branch: GLog is unported,
// so it is skipped (the Waterskin precedent) -- it changes no state.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

class Mageroyal : public Plant {
public:
	const char* javaClassName() const override;
public:
	// Java (:36-39).
	Mageroyal();

	// Java (:42-55).
	void activate(actors::Char* ch) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:57-62): public static class Seed extends Plant.Seed.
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
