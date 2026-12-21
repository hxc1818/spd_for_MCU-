// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/plants/
//   Earthroot.java (158 lines) for the plant identity, activate() and the
// nested seed item type:
//
//   * the instance initializer (:40-43): image = 8 and seedClass = Seed.class;
//   * activate() (:46-60): the Warden Barkskin branch and the Armor buff;
//   * Seed (:62-70): plantClass and bones = true, plus image (an unported
//     asset id);
//   * Armor (:72-158): the nested damage-absorbing buff -- act()/absorb(),
//     blocking(), level(), the icon surface, desc() and its save keys.
//
// activate()'s heroFOV effect (:56-59) is ported: CellEmitter.bottom(pos)
// .start(EarthParticle.FACTORY, 0.05f, 8) plus PixelScene.shake(1, 0.4f). The
// emitter is null without an active GameScene (headless skips the burst) and
// the shake is a no-op without a Camera.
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

	// Java (:72-158): public static class Armor extends Buff.
	class Armor : public actors::buffs::Buff {
	public:
		// Java's instance initializer (:79-82).
		Armor();

		// Java (:84-91).
		bool act() override;

		// Java (:93-95).
		int32_t blocking();

		// Java (:97-110).
		int32_t absorb(int32_t damage);

		// Java (:112-119).
		void level(int32_t value);

		// Java (:121-124), (:126-129), (:131-134), (:136-139).
		int32_t icon() override;
		float iconFadePercent() override;
		spd::String iconTextDisplay() override;
		spd::String desc() override;

		// Java (:144-149), (:151-156): the "pos"/"level" save keys.
		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;

	private:
		// Java (:141-142): private int pos; private int level.
		int32_t pos_ = 0;
		int32_t level_ = 0;
	};
};

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
