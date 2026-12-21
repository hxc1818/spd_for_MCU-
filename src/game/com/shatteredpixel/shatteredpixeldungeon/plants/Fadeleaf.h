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
//     HazardAssistTracker;
//   * Seed (:78-83): plantClass, plus image (an unported asset id).
//
// The heroFOV burst (:73-75) is ported: CellEmitter.get(pos).start(
// Speck.factory(Speck.LIGHT), 0.2f, 3); the emitter is null without an active
// GameScene, so a headless run skips the burst. The Warden interfloor branch
// (:55-62) is ported too: Level::beforeTransition and the InterlevelScene
// statics plus Game::switchScene all exist.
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
