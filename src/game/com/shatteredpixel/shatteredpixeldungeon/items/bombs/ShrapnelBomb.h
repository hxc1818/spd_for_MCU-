// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// ShrapnelBomb (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bombs/
//   ShrapnelBomb.java (90 lines)
//
// PORTED:
//   * explodesDestructively() = false (:48-51);
//   * explosionRange() = 8 (:53-56);
//   * explode() (:58-85): after the shared (non-destructive, so no-op) blast,
//     ShadowCaster.castShadow() from the bomb's cell over losBlocking at range
//     8, then every Char inside that FOV takes a normal-blast
//     NormalIntRange(4 + depth, 12 + 3*depth) minus drRoll() as a
//     ShrapnelBomb-sourced hit;
//   * value() = quantity * (20 + 50) (:88-92).
// OMITTED: image = ItemSpriteSheet.SHRAPNEL_BOMB (asset id) and the
//   BlastParticle bursts -- pure VFX.
//
// DISPATCH NOTE: Bomb::explode is non-virtual in this port, so this class's
// explode() is a C++ SHADOW of it (the Mob::beckon rule): the Fuse, which holds
// a Bomb*, runs Bomb::explode. Tests call it through ShrapnelBomb.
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

class ShrapnelBomb : public Bomb {
public:
	ShrapnelBomb();
	~ShrapnelBomb() override = default;

	// Java: @Override public boolean explodesDestructively() (:48-51).
	bool explodesDestructively() override;

	// Java: @Override protected int explosionRange() (:53-56). Public here
	// for the tests (the Sheep::lifespan rule).
	int32_t explosionRange() override;

	// Java: @Override public void explode(int cell) (:58-85). SHADOW of the
	// non-virtual Bomb::explode -- see the header note.
	void explode(int32_t cell);

	// Java: @Override public int value() (:88-92).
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
