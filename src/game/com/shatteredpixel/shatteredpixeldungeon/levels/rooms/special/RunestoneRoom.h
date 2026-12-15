// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.RunestoneRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/RunestoneRoom.java (79 lines)
//
// WHAT THIS IS: the locked runestone room. A chasm ring around an EMPTY inner
// floor, entered by a walkway from the door; two or three prizes are dropped on
// the inner floor, the door is locked and an iron key is spawned elsewhere on
// the floor.
//
// PORTED: the size overrides, the whole paint layout, the NormalIntRange draw,
// the retry loop over empty/free cells, and prize()'s TrinketCatalyst ->
// Runestone -> Generator(STONE) fallback chain.
//
// REPRESENTATION DECISIONS: Java's class literals become registry lookups by
// dotted name (spd::findClass); the private prize() stays file-local.
//
// UNPORTED DEPENDENCIES (TODO at each site in the .cpp): Level::drop() is a
// loud stub (Item/Heap), so placement aborts after the draw Java makes before
// it. TrinketCatalyst and Runestone are resolved by Java name through the
// registry; Generator(STONE) aborts if the selected stone is unported.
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

class RunestoneRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"RunestoneRoom";

	RunestoneRoom() = default;
	~RunestoneRoom() override = default;

	// Java: @Override public int minWidth() (:37-38) / minHeight() (:40-43)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public void paint( Level level) (:45-65)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
	// -fno-rtti type test: true for RunestoneRoom, SpecialRoom and Room.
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
