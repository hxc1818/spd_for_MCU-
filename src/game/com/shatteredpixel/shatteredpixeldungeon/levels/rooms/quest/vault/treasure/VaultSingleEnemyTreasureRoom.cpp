// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultSingleEnemyTreasureRoom (SPN v4.0.3). See
// VaultSingleEnemyTreasureRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultSingleEnemyTreasureRoom.h"

#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/PathFinder.h"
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
namespace vault {
namespace treasure {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

void VaultSingleEnemyTreasureRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	Painter::fillEllipse(level, *this, 3, Terrain::EMPTY);

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultSingleEnemyTreasureRoom::paint(): entrance() returned null");
	}
	Painter::drawInside(level, *this, *entranceDoor, 3, Terrain::EMPTY);

	// UNPORTED: Mob enemy = Reflection.newInstance(Random.oneOf(
	// VaultLevel.T2Mobs)); (Wave 33A registry stubs). The cell is still
	// tracked so the neighbour search below matches Java's geometry.
	int enemyPos = level.pointToCell(center());

	int treasurePos;
	if (entranceDoor->x == left) {
		treasurePos = enemyPos + 2;
		enemyPos += 1;
	} else if (entranceDoor->y == top) {
		treasurePos = enemyPos + 2 * level.width();
		enemyPos += level.width();
	} else if (entranceDoor->x == right) {
		treasurePos = enemyPos - 2;
		enemyPos -= 1;
	} else {
		treasurePos = enemyPos - 2 * level.width();
		enemyPos -= level.width();
	}

	// UNPORTED: VaultLevel.createEquipment(2) + the chest drop (:65-66).

	int i;
	do {
		i = PathFinder::NEIGHBOURS4[static_cast<size_t>(Random::Int(
			static_cast<int32_t>(PathFinder::NEIGHBOURS4.size())))];
	} while (level.map[static_cast<size_t>(treasurePos + i)] == Terrain::WALL ||
	         treasurePos + i == enemyPos);
	(void)i;

	// UNPORTED: VaultLevel.createConsumabe(2) + level.drop (:73-74).
	spd::javaLog(
		"VaultSingleEnemyTreasureRoom::paint(): UNPORTED enemy and treasure "
		"drops (VaultLevel.T2Mobs + VaultLevel loot + Level::drop)");

	entranceDoor->set(Door::Type::REGULAR);
}

bool VaultSingleEnemyTreasureRoom::canPlaceGrass(const Point& p) const {
	(void)p;
	return false;  // no grass to obstruct vision
}

const char* VaultSingleEnemyTreasureRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredVaultSingleEnemyTreasureRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"treasure.VaultSingleEnemyTreasureRoom",
	VaultSingleEnemyTreasureRoom);

}  // namespace

}  // namespace treasure
}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
