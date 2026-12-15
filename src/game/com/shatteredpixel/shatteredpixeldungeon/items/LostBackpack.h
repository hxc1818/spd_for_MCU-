// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// LostBackpack (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   LostBackpack.java (87 lines):
//
//   * the instance initialiser (:41-45): unique = true. `image =
//     ItemSpriteSheet.BACKPACK` is an unported asset id, so image_ keeps
//     Item's default (the Dagger policy);
//   * doPickUp() (:47-86) for the state the headless core can carry: the
//     LostInventory buff is detached, every belonging is walked in Java's
//     order and re-activated exactly as Java does (equipped EquipableItems,
//     the Light Cloak / Light Reading talent activations, wand recharging
//     with the Magical Holster scale factor, and the Mage's Staff charge
//     buff), then hero.updateHT(false) and hero.spendAndNext(pickupDelay()).
//
// SKIPPED (each at its Java line): the dewdrop sound (:79, Sample), the
// toolbar pickup animation (:81, GameScene.pickUp -- UI only,
// GameScene.java:1282-1284), the hero-sprite armor refresh (:82, HeroSprite
// unported -- it refuses only if a sprite ever exists) and the landmark note
// (:84, Notes unported).
//
// The class-name checks stand in for Java's instanceof: no RTTI.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class LostBackpack : public Item {
public:
	const char* javaClassName() const override;

	// Java's instance initialiser (:41-45).
	LostBackpack();
	~LostBackpack() override = default;

	// Java (:47-86). PARTIAL: see the header note.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
