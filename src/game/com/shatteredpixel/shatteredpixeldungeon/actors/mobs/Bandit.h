// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bandit (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Bandit.java (61 lines)
//
// A Thief variant. Its initializer swaps the sprite to BanditSprite and makes
// the first drop guaranteed: lootChance is set to 1f after Thief's 0.03f, and
// Thief::lootChance() still divides by 3 for every THEIF_MISC drop. Its only
// override, steal(), adds Blindness, Poison and Cripple to the hero after a
// successful Thief steal, then refreshes the level's observation.
//
// SHADOWING: Java declares `public Item item;` (:36), which shadows Thief's
// own `item` field (:41). C++ member lookup reproduces that exactly: Bandit's
// field hides Thief's for Bandit-scoped code, while Thief's inherited methods
// keep reading Thief's. Both fields are kept, like the Java chain.
//
// PORTED: the instance initializer, and steal()'s super call, Poison and
// Cripple tail.
//
// GUARDED (unported dependencies; each site in Bandit.cpp names its Java
// lines):
//   * Blindness -- the buff has no C++ port, so its registry entry refuses
//     loudly.
//   * Dungeon.observe() -- a loud stub.
//   * BanditSprite -- the sprite package is unported and spriteClass stays the
//     dotted Java name; Mob::sprite() refuses loudly rather than skipping it.
//
// Thief::steal itself still refuses (Belongings::randomUnequipped is
// unported), so steal() cannot yet reach the tail at runtime.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Thief.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {

namespace hero {
class Hero;
}  // namespace hero

namespace mobs {

class Bandit : public Thief {
public:
	Bandit();

	const char* javaClassName() const override;

	// Java: public Item item; (:36). Public in Java; it SHADOWS Thief::item
	// (:41), see the header comment.
	spd::Ref<items::Item> item;

protected:
	// Java: @Override protected boolean steal( Hero hero ) (:45-59).
	// C++ SHADOW, NOT AN OVERRIDE: Thief::steal is non-virtual in this port,
	// so a call through a Thief* binds Thief::steal where Java would dispatch
	// here. A direct call on a Bandit reaches this body.
	bool steal(actors::hero::Hero& hero);
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
