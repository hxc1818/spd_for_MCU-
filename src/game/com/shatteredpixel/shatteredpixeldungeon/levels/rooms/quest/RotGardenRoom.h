// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.RotGardenRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/RotGardenRoom.java (160 lines)
//
// WHAT THIS IS: the Rotberry quest garden behind a locked door. It generates a
// chaotic high-grass maze, floods it from the entrance, retries until at least
// 35 cells are reachable and at least one cell is 7+ steps away, plants the
// RotHeart at a random far cell, then tries to plant up to six RotLashers while
// keeping a safe path from the entrance to the heart. Finally it opens
// cardinal neighbours of open diagonals around the heart so its gas can
// spread.
//
// PORTED IN FULL (all dependencies are present): the locked entrance and
// IronKey(depth), the 12/8/4 wall scatters, the passable flood, the retry
// condition, candidate shuffling and trimming, heart/lasher placement and the
// diagonal-opening loop.
//
// PORT NOTE -- Java's `candidates.remove(i)` with an Integer calls
// remove(Object), but the ported ArrayList's object overload is disabled for
// integral element types so remove(int) means an INDEX (java_list.h). The
// port therefore removes by indexOf(value), exactly Java's remove(Object).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/watabou/utils/BArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace mobs {
class Mob;
}  // namespace mobs
}  // namespace actors

namespace levels {
namespace rooms {
namespace quest {

class RotGardenRoom : public special::SpecialRoom {
public:
	RotGardenRoom() = default;
	~RotGardenRoom() override = default;

	// Java: @Override public int minWidth() (:42-45) / minHeight() (:47-50)
	int minWidth() const override;
	int minHeight() const override;

	// Java: public void paint(Level level) (:48-137)
	void paint(Level& level) override;

	const char* javaClassName() const override;

private:
	// Java: private static boolean validPlantPos(boolean[] passable,
	//     boolean[] newPassable, Level level, int pos, int heartPos,
	//     int entryPos) (:139-174)
	static bool validPlantPos(
		spd::game::com::watabou::utils::BoolArray& passable,
		spd::game::com::watabou::utils::BoolArray& newPassable, Level& level,
		int pos, int heartPos, int entryPos);

	// Java: private static void placePlant(Level level, int pos, Mob plant)
	// (:176-181)
	static void placePlant(Level& level, int pos,
	                       const spd::Ref<actors::mobs::Mob>& plant);
};

}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
