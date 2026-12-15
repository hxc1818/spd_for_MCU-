// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// SmokeBomb (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bombs/
//   SmokeBomb.java (68 lines)
//
// PORTED:
//   * explosionRange() = 2 (:46-49);
//   * explode() (:51-64): every reachable cell within the range gets
//     Blob.seed(i, 40, SmokeScreen.class) scheduled while a 1000-unit budget
//     is decremented by 40; the remaining budget is seeded on the centre cell
//     (Java's "excess volume if some cells were blocked");
//   * value() = quantity * (20 + 40) (:66-70).
// OMITTED: image = ItemSpriteSheet.SMOKE_BOMB (asset id).
//
// DISPATCH NOTE: Bomb::explode is non-virtual in this port, so this class's
// explode() is a C++ SHADOW of it (the Mob::beckon rule): the Fuse, which holds
// a Bomb*, runs Bomb::explode. Tests call it through SmokeBomb.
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

class SmokeBomb : public Bomb {
public:
	SmokeBomb();
	~SmokeBomb() override = default;

	// Java: @Override protected int explosionRange() (:46-49). Public here
	// for the tests (the Sheep::lifespan rule).
	int32_t explosionRange() override;

	// Java: @Override public void explode(int cell) (:51-64). SHADOW of the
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
