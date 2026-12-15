// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineSecretRoom
// (SPN v4.0.3), implementation. MineSecretRoom.h owns the scope and guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/MineSecretRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DarkGold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/MineEntrance.h"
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

using spd::game::com::watabou::utils::Random;
using painters::Painter;

namespace {

const char* const kMineSecretRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineSecretRoom";

}  // namespace

// Java: @Override public int maxWidth() (:35-38) / maxHeight() (:40-43)
int MineSecretRoom::maxWidth() const {
	return 7;
}

int MineSecretRoom::maxHeight() const {
	return 7;
}

// Java: @Override public void paint(Level level) (:41-72)
void MineSecretRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	if (!entrance()) {
		spd::throwJavaException("NullPointerException",
		                        "MineSecretRoom::paint: entrance() is null");
	}
	entrance()->set(Room::Door::Type::HIDDEN);

	const MineQuest::Type questType = MineQuest::type();
	if (questType == MineQuest::Type::CRYSTAL) {
		Painter::fill(level, *this, 1, Terrain::MINE_CRYSTAL);
	} else if (questType == MineQuest::Type::GNOLL) {
		Painter::fill(level, *this, 1, Terrain::EMPTY_SP);
		// Java: level.drop(new DarkGold().quantity(
		//           Random.NormalIntRange(4, 5)), level.pointToCell(center()))
		//       .type = Heap.Type.CHEST;
		const spd::Ref<items::quest::DarkGold> darkGold =
			spd::makeRef<items::quest::DarkGold>();
		darkGold->quantity(Random::NormalIntRange(4, 5));
		level.drop(darkGold, level.pointToCell(center()))->type =
			items::Heap::Type::CHEST;
		return;
	} else if (questType == MineQuest::Type::FUNGI) {
		Painter::fill(level, *this, 1, Terrain::HIGH_GRASS);

		// random plant?
	} else {
		Painter::fill(level, *this, 1, Terrain::EMPTY);
	}

	const int goldAmount = Random::NormalIntRange(4, 5);

	for (int i = 0; i < goldAmount; i++) {
		int cell;
		do {
			cell = level.pointToCell(random(1));
		} while (level.map[static_cast<size_t>(cell)] == Terrain::WALL_DECO);
		Painter::set(level, random(1), Terrain::WALL_DECO);
	}
}

const char* MineSecretRoom::javaClassName() const {
	return kMineSecretRoomName;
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

const bool kRegisteredMineSecretRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"MineSecretRoom",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		MineSecretRoom);

}  // namespace
