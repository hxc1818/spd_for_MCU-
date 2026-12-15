// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineSmallRoom
// (SPN v4.0.3), implementation. MineSmallRoom.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/MineSmallRoom.h"

#include <cmath>
#include <cstdint>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using painters::Painter;

namespace {

const char* const kMineSmallRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineSmallRoom";

}  // namespace

MineSmallRoom::MineSmallRoom() : MineCaveRoom() {
	setSizeCat();
}

// Java: @Override public int minWidth() (:39-42) / minHeight() (:44-47)
int MineSmallRoom::minWidth() const {
	return spd::Math::max(6, MineCaveRoom::minWidth());
}

int MineSmallRoom::minHeight() const {
	return spd::Math::max(6, MineCaveRoom::minHeight());
}

// Java: @Override public float[] sizeCatProbs() (:49-52)
std::array<float, 3> MineSmallRoom::sizeCatProbs() const {
	return {1.0f, 0.0f, 0.0f};
}

// Java: @Override protected float fill() (:54-57)
float MineSmallRoom::fill() const {
	return 0.40f;
}

// Java: @Override public void paint(Level level) (:59-106)
void MineSmallRoom::paint(Level& level) {
	paintCaveBase(level);

	const MineQuest::Type questType = MineQuest::type();
	if (questType == MineQuest::Type::CRYSTAL) {
		for (int i = 0; i < width() * height() / 3; i++) {
			const Point r = random(1);
			if (level.map[static_cast<size_t>(level.pointToCell(r))] !=
			    Terrain::WALL) {
				Painter::set(level, r, Terrain::MINE_CRYSTAL);
			}
		}
	} else if (questType == MineQuest::Type::GNOLL) {
		// connections to non-secret rooms have a 9/10 chance to become empty,
		// otherwise wall
		sealMineDoors();

		const spd::ArrayList<spd::Ref<Room::Door>> doors = wallDoors();

		for (const Point& p : getPoints()) {
			const int cell = level.pointToCell(p);
			if (level.map[static_cast<size_t>(cell)] == Terrain::EMPTY) {
				float dist = 1000;
				for (const spd::Ref<Room::Door>& d : doors) {
					dist = spd::Math::min(dist, Point::distance(p, *d));
				}
				dist = spd::game::com::watabou::utils::GameMath::gate(
					1.0f, dist, 5.0f);
				const float val = Random::Float(static_cast<float>(
					std::pow(static_cast<double>(dist), 2)));
				if (val <= 0.75f || dist <= 1) {
					Painter::set(level, cell, Terrain::MINE_BOULDER);
				} else if (val <= 5.0f && dist <= 2) {
					Painter::set(level, cell, Terrain::EMPTY_DECO);
				}
			}
		}
	}
}

const char* MineSmallRoom::javaClassName() const {
	return kMineSmallRoomName;
}

}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

const bool kRegisteredMineSmallRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineSmallRoom",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		MineSmallRoom);

}  // namespace
