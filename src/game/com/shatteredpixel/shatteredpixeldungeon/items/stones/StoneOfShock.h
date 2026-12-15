// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// StoneOfShock (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   StoneOfShock.java (78 lines)
//
// WHAT THIS IS: the runestone that paralyses every char within two path steps
// of the thrown cell and then recharges the hero's belongings per hit.
//
// PORTED: activate() (:48-77) --
//   PathFinder.buildDistanceMap(cell, BArray.not(Dungeon.level.solid, null), 2);
//   for every reachable cell with a char:
//       Lightning.Arc arc (VFX only), Buff.prolong(n, Paralysis.class, 1f),
//       hits++;
//   every hit is real: Paralysis is ported and Buff.prolong attaches it.
//
// LOUD REFUSAL: curUser.belongings.charge(1f + hits) (:74) -- Belongings has
// no charge() in the port (Hero::belongings.charge is documented unported, see
// Potential.cpp). When hits > 0 the stone refuses there, after the paralysis
// effects, never pretending the recharge happened.
//
// NOT PORTED: the instance initializer's image (:44-46), the Lightning arc
// visuals (:52, :67-72), the spark/energy particle bursts and Sample audio --
// unported asset id / pure VFX / audio.
//
// LINK ANCHOR: Paralysis is named only as a dotted string (Buff::prolong takes
// the name), so StoneOfShock.cpp carries the never-called kLinkParalysis thunk
// and reads it (the Acidic kLinkOoze rule).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/Runestone.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

class StoneOfShock : public Runestone {
public:
	StoneOfShock() = default;
	~StoneOfShock() override = default;

	// Java (:48-77).
	void activate(int32_t cell) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
