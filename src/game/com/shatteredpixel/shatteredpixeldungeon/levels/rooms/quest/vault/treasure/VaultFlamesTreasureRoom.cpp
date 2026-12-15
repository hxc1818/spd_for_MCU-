// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultFlamesTreasureRoom (SPN v4.0.3). See VaultFlamesTreasureRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultFlamesTreasureRoom.h"

#include <cstdlib>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfPurity.h"
#include "game/com/watabou/utils/Point.h"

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

using spd::game::com::watabou::utils::Point;

using painters::Painter;

void VaultFlamesTreasureRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	Painter::fillEllipse(level, *this, 2, Terrain::EMPTY);

	const Point c = center();

	const int centerCell = level.pointToCell(c);
	const int treasurePositions[] = {
		centerCell - 3 * level.width(),
		centerCell + 3,
		centerCell + 3 * level.width(),
		centerCell - 3,
		centerCell - 3 * level.width(),
		centerCell + 3,
	};

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultFlamesTreasureRoom::paint(): entrance() returned null");
	}

	int treasureIdx;
	if (entranceDoor->x == left) {
		treasureIdx = 1;
	} else if (entranceDoor->y == top) {
		treasureIdx = 2;
	} else if (entranceDoor->x == right) {
		treasureIdx = 3;
	} else {
		treasureIdx = 4;
	}
	Painter::set(level, treasurePositions[treasureIdx - 1], Terrain::PEDESTAL);
	Painter::set(level, treasurePositions[treasureIdx], Terrain::PEDESTAL);
	Painter::set(level, treasurePositions[treasureIdx + 1], Terrain::PEDESTAL);

	// UNPORTED: VaultLevel.createEquipment(2) + the chest drop (:69-70).
	spd::javaLog(
		"VaultFlamesTreasureRoom::paint(): UNPORTED equipment drop "
		"(VaultLevel loot + Level::drop)");

	for (int x = left + 2; x <= right - 2; x++) {
		for (int y = top + 2; y <= bottom - 2; y++) {
			const int cell = x + level.width() * y;
			if (level.map[static_cast<size_t>(cell)] == Terrain::EMPTY) {
				// UNPORTED: VaultLevel.VaultFlameTrap.setupTrap(level,
				// x + level.width()*y, 1, 1, 1);
			}
		}
	}

	if (std::abs(c.x - entranceDoor->x) <= 1 ||
	    std::abs(c.y - entranceDoor->y) <= 1) {
		Painter::drawInside(level, *this, *entranceDoor, 1, Terrain::EMPTY);
	} else {
		Painter::drawInside(level, *this, *entranceDoor, 2, Terrain::EMPTY);
	}

	// UNPORTED: findT3SolveItem()/createConsumabe(2), the Random.Int(2) split
	// and the DwarfToken drops (:87-99). The Random.Int(2) is not drawn because
	// nothing consumes it.
	spd::javaLog(
		"VaultFlamesTreasureRoom::paint(): UNPORTED treasure drops "
		"(VaultLevel loot + Level::drop)");

	// Java: level.addItemToSpawn(new PotionOfPurity()) (:99) -- the potion
	// class is ported, so the spawn list entry is real.
	level.addItemToSpawn(spd::makeRef<items::potions::PotionOfPurity>());

	entranceDoor->set(Door::Type::REGULAR);
}

bool VaultFlamesTreasureRoom::canPlaceGrass(const Point& p) const {
	(void)p;
	return false;  // no grass to obstruct vision
}

const char* VaultFlamesTreasureRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredVaultFlamesTreasureRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"treasure.VaultFlamesTreasureRoom",
	VaultFlamesTreasureRoom);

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
