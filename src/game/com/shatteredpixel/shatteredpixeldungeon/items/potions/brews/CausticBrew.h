// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// brews.CausticBrew (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   brews/CausticBrew.java (87 lines)
//
// PORTED:
//   * shatter() (:48-67): the distance-3 flood over non-solid cells
//     (PathFinder.buildDistanceMap(cell, BArray.not(solid), 3)); every
//     reachable cell with a character on it gets an Ooze buff set to
//     Ooze.DURATION. Actor.findChar() and Ooze are ported.
//   * identity: javaClassName(), the MessageClass chain
//     CausticBrew -> Brew -> Potion -> Item -> Object, isInstanceOf and the
//     SPD_REGISTER_CLASS registration.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * the instance initializer (:44-46) only assigns the sprite
//     (ItemSpriteSheet.BREW_CAUSTIC) -- an unported asset id, so image_
//     keeps Item's default (the Dagger policy).
//   * splash(cell) (:51): Potion::splash is itself a loud stub (ItemSprite
//     colour picking, Fire, Char, Buff and Splash are unported), so it is
//     skipped rather than aborting before the real flood (the
//     PotionOfToxicGas precedent).
//   * the heroFOV sound branch (:52-54): Sample and Assets.Sounds are audio
//     only; the bounds-checked heroFOV read is kept.
//   * Splash.at( i, 0x000000, 5 ) (:59): particle VFX only, no headless state.
//   * the nested Recipe (:69-86): items.Recipe is unported alchemy/crafting
//     UI, so there is no C++ base to derive from and the subtree is skipped.
//     Its brew() override is Catalog.countUse(GooBlob.class): Catalog is
//     unported too (GooBlob itself IS ported, see items/quest/GooBlob.h).
//
// BUNDLE: CausticBrew adds no save keys (Item's format is the whole item).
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

class CausticBrew : public Brew {
public:
	const char* javaClassName() const override;

	// Java's instance initializer only assigns the unported sprite.
	CausticBrew();
	~CausticBrew() override = default;

	// Java (:48-67). PARTIAL: the ooze application is real, splash/sound/VFX
	// are guarded (see the header note).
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
