// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// HolyBomb (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bombs/
//   HolyBomb.java (91 lines)
//
// PORTED:
//   * explosionRange() = 2 (:50-53);
//   * explode() (:55-84): after the shared blast, every Char within the range
//     that carries Char.Property.UNDEAD or DEMONIC takes an extra
//     Math.round(NormalIntRange(...) * 0.5f) damage whose DamageSource is the
//     nested HolyDamage marker;
//   * value() = quantity * (20 + 30) (:90-94);
//   * the nested HolyDamage marker (:86-87).
// OMITTED: image = ItemSpriteSheet.HOLY_BOMB (asset id), the Flare burst when
//   the centre is in the hero's FOV, the ShadowParticle emitter on each
//   unholy target, and the READ sound -- pure VFX/audio, no headless state.
//
// DISPATCH NOTE: Bomb::explode is non-virtual in this port, so this class's
// explode() is a C++ SHADOW of it (the Mob::beckon rule): the Fuse, which holds
// a Bomb*, runs Bomb::explode. Tests call it through HolyBomb.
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

class HolyBomb : public Bomb {
public:
	// Java: public static class HolyDamage{} (:86-87). A plain marker used
	// only as the damage source's class; not Bundlable, so not registered.
	class HolyDamage {};

	HolyBomb();
	~HolyBomb() override = default;

	// Java: @Override protected int explosionRange() (:50-53). Public here
	// for the tests (the Sheep::lifespan rule).
	int32_t explosionRange() override;

	// Java: @Override public void explode(int cell) (:55-84). SHADOW of the
	// non-virtual Bomb::explode -- see the header note.
	void explode(int32_t cell);

	// Java: @Override public int value() (:90-94).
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
