// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// Firebomb (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bombs/
//   Firebomb.java (70 lines)
//
// PORTED:
//   * explosionRange() = 2 (:43);
//   * explode()'s Fire seeding (:48-62): every cell reachable within the range
//     gets Blob.seed(i, pit[i] ? 2 : 10, Fire.class), scheduled through
//     GameScene.add -> Actor.add;
//   * value() = quantity * (20 + 30) (:66).
// OMITTED: image = ItemSpriteSheet.FIRE_BOMB (asset id), CellEmitter flame
//   burst and Sample/Assets BURNING -- pure VFX/audio, no headless state.
//
// DISPATCH NOTE: Bomb::explode is non-virtual in this port, so this class's
// explode() is a C++ SHADOW of it (the Mob::beckon rule): the Fuse, which holds
// a Bomb*, runs Bomb::explode. Tests call it through Firebomb. The shared
// Bomb::explode still runs first (its destructive blast), exactly as
// super.explode(cell) does in Java.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bombs {

class Firebomb : public Bomb {
public:
	Firebomb();
	~Firebomb() override = default;

	// Java: @Override protected int explosionRange() (:50-53). Protected in
	// Java; public here so the tests can read it (the Sheep::lifespan rule).
	int32_t explosionRange() override;

	// Java: @Override public void explode(int cell) (:56-71). SHADOW of the
	// non-virtual Bomb::explode -- see the header note.
	void explode(int32_t cell);

	// Java: @Override public int value() (:74-78).
	int value() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
