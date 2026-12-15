// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.sprites.DiscardedItemSprite
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   DiscardedItemSprite.java (50 lines)
//
// A short-lived ItemSprite for an item that was just thrown away: drop() resets
// the visual state and spins it, update() shrinks, falls and fades it until the
// alpha is exhausted and it removes itself from its parent.
//
// DEVIATIONS: none in behaviour. Java's implicit no-arg constructor is the
// defaulted one here; it runs ItemSprite() (the SOMETHING frame), exactly like
// Java's implicit super() call.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace sprites {

class DiscardedItemSprite : public ItemSprite {
public:
	DiscardedItemSprite() = default;

	// Java (:29-37): @Override public void drop()
	void drop() override;

	// Java (:39-49): @Override public void update()
	void update() override;
};

}  // namespace sprites
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
