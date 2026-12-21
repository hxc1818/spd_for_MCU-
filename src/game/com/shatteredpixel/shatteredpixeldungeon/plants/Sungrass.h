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
//   * activate() (:46-60): the Warden Healing branch and the Health buff;
//   * Health (:72-170): the nested regeneration buff -- act()'s heal-per-turn
//     accounting, boost(), the icon surface, desc() and its save keys.
//
// activate()'s heroFOV particle effect (:57-59) is ported:
// CellEmitter.get(pos).start(ShaftParticle.FACTORY, 0.2f, 3); the emitter is
// null without an active GameScene, so a headless run skips it.
// Health::act()'s sprite status line (:102) is ported too:
// sprite.showStatusWithIcon(CharSprite.POSITIVE, heal, FloatingText.HEALING),
// skipped while the target has no sprite.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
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

	// Java (:46-60). The heroFOV particle tail is skipped without a scene.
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

	// Java (:72-170): public static class Health extends Buff.
	class Health : public actors::buffs::Buff {
	public:
		// Java's instance initializer (:80-83).
		Health();

		// Java (:85-121).
		bool act() override;

		// Java (:123-128).
		void boost(int32_t amount);

		// Java (:130-148).
		int32_t icon() override;
		float iconFadePercent() override;
		spd::String iconTextDisplay() override;
		spd::String desc() override;

		// Java (:150-169).
		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;

	private:
		// Java (:76-78): private int pos; private float partialHeal;
		// private int level;
		int32_t pos_ = 0;
		float partialHeal_ = 0.0f;
		int32_t level_ = 0;
	};
};

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
