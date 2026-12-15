// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// RegrowthBomb (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bombs/
//   RegrowthBomb.java (123 lines)
//
// PORTED:
//   * explodesDestructively() = false (:51) and explosionRange() = 3 (:56);
//   * explode() (:61-117): every reachable cell within range is seeded with
//     10 Regrowth; a Char of the hero's alignment is cured and healed exactly
//     like a Potion of Healing; plantable cells (the Java terrain whitelist,
//     no existing plant) become candidates; 2-3 random seeds are planted
//     (Generator.Category.SEED) and one more plant is a Dewcatcher/Seedpod/
//     Starflower seed by weight;
//   * value() = quantity * (20 + 30) (:119-123).
// OMITTED: image = ItemSpriteSheet.REGROWTH_BOMB (asset id) and the Splash
//   burst when the centre is in the hero's FOV -- pure VFX.
//
// SEAMS (each documented at its site in the .cpp):
//   * PotionOfHealing.cure/heal are static helpers the generated potion class
//     does not port. cure() is reproduced as the same Buff.detach() calls
//     (Drowsy unported); heal() goes through the ported Healing buff, and the
//     VialOfBlood fourth argument is dropped because no vial exists.
//   * Level::plant is not ported; WandOfRegrowth::plantSeed is the port's
//     reproduction of its non-visual body (including the Lotus scan) and is
//     reused here.
//
// DISPATCH NOTE: Bomb::explode is non-virtual in this port, so this class's
// explode() is a C++ SHADOW of it (the Mob::beckon rule): the Fuse, which holds
// a Bomb*, runs Bomb::explode. Tests call it through RegrowthBomb.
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

class RegrowthBomb : public Bomb {
public:
	RegrowthBomb();
	~RegrowthBomb() override = default;

	// Java: @Override public boolean explodesDestructively() (:51).
	bool explodesDestructively() override;

	// Java: @Override protected int explosionRange() (:56). Public here for
	// the tests (the Sheep::lifespan rule).
	int32_t explosionRange() override;

	// Java: @Override public void explode(int cell) (:61-117). SHADOW of the
	// non-virtual Bomb::explode -- see the header note.
	void explode(int32_t cell);

	// Java: @Override public int value() (:119-123).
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
