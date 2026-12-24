// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfFrost (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   PotionOfFrost.java (63 lines)
//
// PORTED:
//   * shatter()'s headless effect (:49-55): for each of PathFinder's
//     NEIGHBOURS9 offsets, a 10-volume Freezing blob is seeded into every
//     non-solid cell (and scheduled, Java's GameScene.add);
//   * value() (:60-62) including the isKnown() branch;
//   * the identity seams and the SPD_REGISTER_CLASS registration.
//
// NOT PORTED -- guarded, never faked (see the .cpp for every site):
//   * the icon (:36) -- an unported asset id -- and the heroFOV branch
//     (:43-47): Sample is unported and the sound is audio only; identify()
//     inside it IS ported;
//   * the leading splash( cell ) (:42): Potion::splash is itself a loud stub
//     (ItemSprite colour picking, Fire, Char, Buff and Splash are unported),
//     so calling it would abort before the blob seeding.
//
// BUNDLE: PotionOfFrost adds no save keys (Item's format is the whole item).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

class PotionOfFrost : public Potion {
public:
	const char* javaClassName() const override;

	// Java (:33): no initializer beyond the unported icon.
	PotionOfFrost();
	~PotionOfFrost() override = default;

	// Java (:40-57). PARTIAL: the blob seeding is real, splash/sound are
	// guarded (see the .cpp).
	void shatter(int32_t cell) override;

	// Java (:60-62).
	int value() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
