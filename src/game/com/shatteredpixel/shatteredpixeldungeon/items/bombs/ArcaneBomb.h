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
//   * the nested ArcaneBombFuse (:87-142) as a distinct registered Fuse,
//     including ignite()'s delayed goo-warning actor (:102-131) and
//     snuff()'s emitter shutdown (:134-140).
// OMITTED: image = ItemSpriteSheet.ARCANE_BOMB (asset id) and the ElmoParticle
//   bursts in explode() -- pure VFX with no headless state.
//
// DISPATCH NOTE: Bomb::explode is non-virtual in this port, so this class's
// explode() is a C++ SHADOW of it (the Mob::beckon rule): the Fuse, which holds
// a Bomb*, runs Bomb::explode. Tests call it through ArcaneBomb.
//
// FUSE DISPATCH SEAM: Bomb::Fuse::ignite(Bomb) and snuff() are non-virtual in
// the frozen Bomb.h (not this lane's file), so ArcaneBombFuse's Java overrides
// are C++ SHADOWS here: a call through Bomb::Fuse* (Bomb::onThrow,
// Fuse::act/trigger, Bomb::doPickUp) binds the base bodies and the goo warning
// is neither poured nor stopped in the live path. Direct calls on an
// ArcaneBombFuse run the ported bodies (the tests do that).
// TODO(Wave 61 lane C): mark Bomb::Fuse::ignite(Bomb&) and snuff() virtual in
// items/bombs/Bomb.h and delete this note; no body changes are needed.
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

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

// Java (:87-142). Java's overrides of the fuse's ignite/snuff are shadows in
// the port (see the header's FUSE DISPATCH SEAM note).
class ArcaneBomb::ArcaneBombFuse : public Bomb::Fuse {
public:
	// Java (:101-131): @Override public Fuse ignite(Bomb bomb). Pours the goo
	// warning one turn later through a VFX-priority actor.
	Fuse& ignite(Bomb& bomb);

	// Java (:133-140): @Override public void snuff().
	void snuff();

	const char* javaClassName() const override;

private:
	// Java (:104-129): the anonymous Actor that pours the warning.
	class GooWarnActor;

	// Java (:98): private ArrayList<Emitter> gooWarnEmitters.
	std::vector<watabou::noosa::particles::Emitter*> gooWarnEmitters_;
};

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
