// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// ArcaneBomb (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bombs/
//   ArcaneBomb.java (142 lines)
//
// PORTED:
//   * explodesDestructively() = false (:42-45) and explosionRange() = 2
//     (:47-50), so the shared Bomb::explode only snuffs the fuse;
//   * explode() (:52-78): every Char reachable within 2 cells (a 5x5 area)
//     takes NormalIntRange(4 + depth, 12 + 3*depth) as an ArcaneBomb-sourced
//     hit WITHOUT the drRoll() subtraction -- Java's "pierces armor";
//   * createFuse() returns the nested ArcaneBombFuse (:52-55);
//   * value() = quantity * (20 + 30) (:80-84);
//   * the nested ArcaneBombFuse (:87-142) as a distinct registered Fuse.
// OMITTED: image = ItemSpriteSheet.ARCANE_BOMB (asset id), the ElmoParticle
//   bursts, and ArcaneBombFuse's goo-warning emitters (ignite's delayed VFX
//   actor and snuff's emitter shutdown) -- pure VFX with no headless state.
//
// DISPATCH NOTE: Bomb::explode is non-virtual in this port, so this class's
// explode() is a C++ SHADOW of it (the Mob::beckon rule): the Fuse, which holds
// a Bomb*, runs Bomb::explode. Tests call it through ArcaneBomb.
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

class ArcaneBomb : public Bomb {
public:
	// Java: public static class ArcaneBombFuse extends Fuse (:87-142).
	class ArcaneBombFuse;

	ArcaneBomb();
	~ArcaneBomb() override = default;

	// Java: @Override public boolean explodesDestructively() (:42-45).
	bool explodesDestructively() override;

	// Java: @Override protected int explosionRange() (:47-50). Public here
	// for the tests (the Sheep::lifespan rule).
	int32_t explosionRange() override;

	// Java: @Override public void explode(int cell) (:52-78). SHADOW of the
	// non-virtual Bomb::explode -- see the header note.
	void explode(int32_t cell);

	// Java: @Override public int value() (:80-84).
	int value() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected Fuse createFuse() (:52-55).
	spd::Ref<Fuse> createFuse() override;
};

// Java (:87-142). The particle bookkeeping is omitted (see the header note);
// the class survives so a saved lit ArcaneBomb keeps its own fuse id.
class ArcaneBomb::ArcaneBombFuse : public Bomb::Fuse {
public:
	const char* javaClassName() const override;
};

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
