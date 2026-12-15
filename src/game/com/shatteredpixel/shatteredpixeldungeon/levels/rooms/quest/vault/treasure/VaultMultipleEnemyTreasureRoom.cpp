// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultMultipleEnemyTreasureRoom (SPN v4.0.3). See
// VaultMultipleEnemyTreasureRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultMultipleEnemyTreasureRoom.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/GameMath.h"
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

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::Point;

using painters::Painter;

void VaultMultipleEnemyTreasureRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultMultipleEnemyTreasureRoom::paint(): entrance() returned "
			"null");
	}
	entranceDoor->set(Door::Type::REGULAR);

	const Point c = center();

	int treasurePos = 0;

	if (entranceDoor->x == left || entranceDoor->x == right) {
		const int areaTop = static_cast<int>(GameMath::gate(
			static_cast<float>(top + 1), static_cast<float>(entranceDoor->y - 2),
			static_cast<float>(bottom - 5)));
		Painter::fill(level, left + 1, areaTop + 1, 9, 3, Terrain::EMPTY_SP);
		Painter::fill(level, left + 4, areaTop, 3, 5, Terrain::EMPTY_SP);

		// UNPORTED: VaultGhoul ghoul = new VaultGhoul(); (Wave 33A)
		//   ghoul.maxLvl = 0; ghoul.pos = c.x + areaTop*level.width();
		// second ghoul at c.x + (areaTop+4)*level.width().
		if (entranceDoor->x == left) {
			treasurePos = (c.x + 1 + (areaTop + 2) * level.width()) + 2;
		} else {
			treasurePos = (c.x - 1 + (areaTop + 2) * level.width()) - 2;
		}
	} else {
		const int areaLeft = static_cast<int>(GameMath::gate(
			static_cast<float>(left + 1), static_cast<float>(entranceDoor->x - 2),
			static_cast<float>(right - 5)));
		Painter::fill(level, areaLeft + 1, top + 1, 3, 9, Terrain::EMPTY_SP);
		Painter::fill(level, areaLeft, top + 4, 5, 3, Terrain::EMPTY_SP);

		// UNPORTED: two VaultGhouls at areaLeft + c.y*width and
		// areaLeft+4 + c.y*width, plus the third guard.
		if (entranceDoor->y == top) {
			treasurePos = (areaLeft + 2 + (c.y + 1) * level.width()) +
			              2 * level.width();
		} else {
			treasurePos = (areaLeft + 2 + (c.y - 1) * level.width()) -
			              2 * level.width();
		}
	}

	Painter::set(level, treasurePos, Terrain::PEDESTAL);

	// UNPORTED: the treasure drops (:102-111). See the header.
	spd::javaLog(
		"VaultMultipleEnemyTreasureRoom::paint(): UNPORTED ghouls and "
		"treasure drops (VaultGhoul + VaultLevel loot + Level::drop); "
		"terrain painted only");
}

const char* VaultMultipleEnemyTreasureRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredVaultMultipleEnemyTreasureRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"treasure.VaultMultipleEnemyTreasureRoom",
	VaultMultipleEnemyTreasureRoom);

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
