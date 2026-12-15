// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// WoollyBomb (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bombs/
//   WoollyBomb.java (84 lines)
//
// PORTED:
//   * explosionRange() = 2 (:45);
//   * explode() (:50-77): after the shared blast, a distance map at range+2
//     collects spawn cells; every in-map, empty, non-pit cell gets a Sheep
//     initialised for 20 turns on a boss level (200 otherwise), scheduled
//     through GameScene.add's ported body and occupied;
//   * value() = quantity * (20 + 30) (:80-84).
// OMITTED: image = ItemSpriteSheet.WOOLY_BOMB (asset id), the Speck.WOOL
//   bursts and the PUFF/SHEEP sounds -- pure VFX/audio.
//
// DISPATCH NOTE: Bomb::explode is non-virtual in this port, so this class's
// explode() is a C++ SHADOW of it (the Mob::beckon rule): the Fuse, which holds
// a Bomb*, runs Bomb::explode. Tests call it through WoollyBomb.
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

class WoollyBomb : public Bomb {
public:
	WoollyBomb();
	~WoollyBomb() override = default;

	// Java: @Override protected int explosionRange() (:45). Public here for
	// the tests (the Sheep::lifespan rule).
	int32_t explosionRange() override;

	// Java: @Override public void explode(int cell) (:50-77). SHADOW of the
	// non-virtual Bomb::explode -- see the header note.
	void explode(int32_t cell);

	// Java: @Override public int value() (:80-84).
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
