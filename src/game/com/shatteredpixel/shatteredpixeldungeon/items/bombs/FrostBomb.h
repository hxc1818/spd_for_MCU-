// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// FrostBomb (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bombs/
//   FrostBomb.java (67 lines)
//
// PORTED:
//   * explosionRange() = 2 (:48-51);
//   * explode() (:53-63): every reachable cell within the range gets
//     Blob.seed(i, 10, Freezing.class) scheduled, and a Char on it gets
//     Buff.affect(ch, Frost.class, 2f);
//   * value() = quantity * (20 + 30) (:66-70).
// OMITTED: image = ItemSpriteSheet.FROST_BOMB (asset id).
//
// DISPATCH NOTE: Bomb::explode is non-virtual in this port, so this class's
// explode() is a C++ SHADOW of it (the Mob::beckon rule): the Fuse, which holds
// a Bomb*, runs Bomb::explode. Tests call it through FrostBomb. The shared
// Bomb::explode still runs first, exactly like super.explode(cell).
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

class FrostBomb : public Bomb {
public:
	FrostBomb();
	~FrostBomb() override = default;

	// Java: @Override protected int explosionRange() (:48-51). Public here
	// for the tests (the Sheep::lifespan rule).
	int32_t explosionRange() override;

	// Java: @Override public void explode(int cell) (:53-63). SHADOW of the
	// non-virtual Bomb::explode -- see the header note.
	void explode(int32_t cell);

	// Java: @Override public int value() (:66-70).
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
