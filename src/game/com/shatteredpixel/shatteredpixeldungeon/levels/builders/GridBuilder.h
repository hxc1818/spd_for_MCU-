// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.GridBuilder
// (SPN v4.0.3)
//
// Faithful port of the Java class: a grid-aligned builder where rooms are
// placed around the entrance with size limits and a centre-pulling heuristic.
// Java's `other.getClass() == r.getClass()` duplicate check is the
// javaClassName() comparison (no RTTI).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/Builder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Rect.h"
#include "game/com/watabou/utils/SparseArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace builders {

class GridBuilder : public Builder {
public:
	GridBuilder() = default;
	~GridBuilder() override = default;

	// Java: public static int ROOM_SIZE = 11; (a mutable static in Java)
	static int ROOM_SIZE;

	bool build(RoomList& rooms) override;

	// Java: public Rect findFreeGridSpace(Point start,
	//         SparseArray<Room> collision, int maxWidth, int maxHeight)
	spd::game::com::watabou::utils::Rect findFreeGridSpace(
		const spd::game::com::watabou::utils::Point& start,
		const spd::game::com::watabou::utils::SparseArray<rooms::Room*>& collision,
		int maxWidth, int maxHeight);

protected:
	// each adjacency is processed twice, so this gives a ~80% chance to
	// connect two adjacent rooms
	float extraConnectionChance = 0.55f;

private:
	static int getIdx(const spd::game::com::watabou::utils::Point& p);
	static int getIdx(int x, int y);
};

}  // namespace builders
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
