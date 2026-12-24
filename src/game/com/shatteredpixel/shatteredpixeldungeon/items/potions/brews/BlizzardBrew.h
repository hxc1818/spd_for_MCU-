// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// brews.BlizzardBrew (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   brews/BlizzardBrew.java (73 lines)
//
// PORTED:
//   * shatter() (:40-58): the Blizzard blob is seeded through
//     Brew::seedGasAround() -- 120 into every non-solid NEIGHBOURS8 cell and
//     120 + 120 per solid neighbour at the centre. GameScene.add(Blob) is
//     Actor::add() (no blob sprite in the headless port).
//   * identity: javaClassName(), the MessageClass chain
//     BlizzardBrew -> Brew -> Potion -> Item -> Object, isInstanceOf and the
//     SPD_REGISTER_CLASS registration.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * the instance initializer (:36-38) only assigns the sprite
//     (ItemSpriteSheet.BREW_BLIZZARD) -- an unported asset id, so image_
//     keeps Item's default (the Dagger policy).
//   * splash(cell) (:42): Potion::splash is itself a loud stub (ItemSprite
//     colour picking, Fire, Char, Buff and Splash are unported), so it is
//     skipped rather than aborting before the real seeding (the
//     PotionOfFrost precedent).
//   * the heroFOV sound branch (:43-46): Sample and Assets.Sounds are audio
//     only; the bounds-checked heroFOV read is kept.
//   * the nested Recipe (:60-72): items.Recipe is unported alchemy/crafting
//     UI, so there is no C++ base to derive from and the subtree is skipped.
//
// BUNDLE: BlizzardBrew adds no save keys (Item's format is the whole item).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/Brew.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace brews {

class BlizzardBrew : public Brew {
public:
	const char* javaClassName() const override;

	// Java's instance initializer only assigns the unported sprite.
	BlizzardBrew();
	~BlizzardBrew() override = default;

	// Java (:40-58). PARTIAL: the seeding is real, splash/sound are guarded
	// (see the header note).
	void shatter(int32_t cell) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace brews
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
