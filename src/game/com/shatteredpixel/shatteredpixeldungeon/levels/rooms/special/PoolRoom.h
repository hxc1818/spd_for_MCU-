// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PoolRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/PoolRoom.java (144 lines)
//
// WHAT THIS IS: the piranha pool. A walled room flooded with water, a walkway
// from the door to a pedestal chest holding a prize, a Potion of Invisibility
// spawned elsewhere on the floor, and three piranhas placed on random water
// cells.
//
// PORTED: the size overrides, the whole paint layout (walkway per door side),
// the chest/pedestal drop, the potion spawn, the three Piranha.random() mobs
// with Java's water/free-cell retry loop, and prize()'s full generator flow
// including the weapon/armour curse-clearing casts.
//
// REPRESENTATION DECISIONS: Java's checked `(Weapon)`/`(Armor)` casts become
// isInstanceOf() checks followed by static_cast, so a wrong type raises
// ClassCastException instead of undefined behaviour. The private NPIRANHAS
// constant stays a file-local constant.
//
// UNPORTED DEPENDENCIES (TODO at each site in the .cpp): Level::drop() is a
// loud stub (Item/Heap), so the chest placement aborts after the draws Java
// makes before it. Generator::randomWeapon/randomMissile/randomArmor abort when
// the selected family is unported (Generator.cpp), exactly where Java would
// have produced an object.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

class PoolRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.PoolRoom";

	PoolRoom() = default;
	~PoolRoom() override = default;

	// Java: @Override public int minWidth() (:41-44) / minHeight() (:46-49)
	int minWidth() const override;
	int minHeight() const override;

	// Java: public void paint(Level level ) (:51-100)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
	// -fno-rtti type test: true for PoolRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
