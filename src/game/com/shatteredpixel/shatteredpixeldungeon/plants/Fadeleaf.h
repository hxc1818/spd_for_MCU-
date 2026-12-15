// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Fadeleaf
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Fadeleaf.java (85 lines) for the plant identity, activate() and the nested
// seed item type:
//
//   * the instance initializer (:41-44): image = 10 and seedClass = Seed.class;
//   * activate() (:47-76): the hero teleport (curAction reset, Warden
//     interfloor branch, ScrollOfTeleportation) and the mob teleport with its
//     HazardAssistTracker; the visual burst is a loud stub;
//   * Seed (:78-83): plantClass, plus image (an unported asset id).
//
// WHAT IS A LOUD STUB: the Warden interfloor scene switch (:55-62) --
// InterlevelScene and Game.switchScene (Level.beforeTransition is itself a
// loud stub in the port) -- and the heroFOV burst (:74-76) -- CellEmitter and
// Speck.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

class Fadeleaf : public Plant {
public:
	const char* javaClassName() const override;
public:
	// Java (:41-44).
	Fadeleaf();

	// Java (:47-76).
	void activate(actors::Char* ch) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:78-83): public static class Seed extends Plant.Seed.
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
