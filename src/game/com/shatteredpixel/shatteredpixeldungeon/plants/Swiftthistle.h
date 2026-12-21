// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Swiftthistle.java (219 lines) for the plant identity, activate() and the
// nested seed item type:
//
//   * the instance initializer (:43-46): image = 2 and seedClass = Seed.class;
//   * activate() (:49-56): the TimeBubble reset and the Warden Haste branch;
//   * Seed (:58-65): plantClass, plus image (an unported asset id);
//   * TimeBubble (:70-219): the nested time-stop buff -- processTime(),
//     reset(), the delayed plant/trap presses, the detach/fx hooks and the
//     save format.
//
// TimeBubble::fx() (:177-190) is ported: Emitter.freezeEmitters plus the
// CharSprite PARALYSED add/remove on each mob's sprite (a null sprite is the
// headless no-op). STILL A SEAM: tintIcon()'s Image tint -- Buff::tintIcon is
// the no-op base and the icon Image layer is not part of this call.
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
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

	// Java (:70-219): public static class TimeBubble extends Buff.
	class TimeBubble : public actors::buffs::Buff {
	public:
		// Java's instance initializer (:72-75).
		TimeBubble();

		// Java (:77-78): private float left; ArrayList<Integer> presses.
		// Public here so a test can read the countdown and the queued cells
		// (the same testability policy TimekeepersHourglass::timeFreeze uses).
		float left = 0.0f;
		spd::ArrayList<int32_t> presses;

		// Java (:80-83).
		int32_t icon() override;

		// Java (:85-88): tintIcon -- Image is unported, so Buff's no-op stays
		// (documented in the .cpp).

		// Java (:90-98).
		float iconFadePercent() override;
		spd::String iconTextDisplay() override;

		// Java (:100-106).
		void reset();
		void reset(int32_t turns);

		// Java (:108-111).
		spd::String desc() override;

		// Java (:113-121).
		void processTime(float time);

		// Java (:123-127).
		void setDelayedPress(int32_t cell);

		// Java (:129-153).
		void triggerPresses();

		// Java (:155-168).
		void disarmPresses();

		// Java (:170-175).
		void detach() override;

		// Java (:177-190).
		void fx(bool on) override;

		// Java (:192-216).
		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};
};

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
