// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// brews.ShockingBrew (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   brews/ShockingBrew.java (69 lines)
//
// PORTED:
//   * shatter() (:41-54): the distance-3 flood over non-solid cells
//     (PathFinder.buildDistanceMap(cell, BArray.not(solid), 3)) then a
//     20-volume Electricity blob seeded into every reachable cell.
//     GameScene.add(Blob) is Actor::add() (no blob sprite in the headless
//     port).
//   * identity: javaClassName(), the MessageClass chain
//     ShockingBrew -> Brew -> Potion -> Item -> Object, isInstanceOf and the
//     SPD_REGISTER_CLASS registration.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * the instance initializer (:37-39) only assigns the sprite
//     (ItemSpriteSheet.BREW_SHOCKING) -- an unported asset id, so image_
//     keeps Item's default (the Dagger policy).
//   * splash(cell) (:43): Potion::splash is itself a loud stub (ItemSprite
//     colour picking, Fire, Char, Buff and Splash are unported), so it is
//     skipped rather than aborting before the real seeding (the
//     PotionOfParalyticGas precedent).
//   * the heroFOV sound branch (:44-47): Sample and Assets.Sounds are audio
//     only; the bounds-checked heroFOV read is kept.
//   * the nested Recipe (:56-68): items.Recipe is unported alchemy/crafting
//     UI, so there is no C++ base to derive from and the subtree is skipped.
//
// BUNDLE: ShockingBrew adds no save keys (Item's format is the whole item).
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

class ShockingBrew : public Brew {
public:
	const char* javaClassName() const override;

	// Java's instance initializer only assigns the unported sprite.
	ShockingBrew();
	~ShockingBrew() override = default;

	// Java (:41-54). PARTIAL: the seeding is real, splash/sound are guarded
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
