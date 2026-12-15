// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultCircleScanTreasureRoom (SPN v4.0.3). See
// VaultCircleScanTreasureRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultCircleScanTreasureRoom.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Rect.h"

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
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

void VaultCircleScanTreasureRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	Painter::fill(level, *this, 2, Terrain::EMPTY);

	Painter::fill(level, *this, 4, 1, 4, 1, Terrain::EMPTY);
	Painter::fill(level, *this, 1, 4, 1, 4, Terrain::EMPTY);

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultCircleScanTreasureRoom::paint(): entrance() returned null");
	}
	entranceDoor->set(Door::Type::REGULAR);
	Painter::drawInside(level, *this, *entranceDoor, 3, Terrain::EMPTY);

	const Point c = center();

	bool clockwise = true;

	// place sentry in center
	Painter::set(level, c, Terrain::PEDESTAL);

	Rect treasure;
	bool haveTreasure = false;
	if (entranceDoor->x == left) {
		Painter::set(level, c.x + 2, c.y, Terrain::WALL);
		Painter::set(level, c.x + 1, c.y, Terrain::STATUE);
		Painter::set(level, c.x - 1, c.y, Terrain::STATUE);
		treasure = Rect(left + 1, c.y - 1, c.x - 2, c.y + 1);
		Painter::fill(level, treasure.left, treasure.top,
		              treasure.width() + 1, treasure.height() + 1,
		              Terrain::WALL);
		treasure.right--;
		if (entranceDoor->y < c.y) {
			clockwise = false;
			treasure.top++;
		} else {
			clockwise = true;
			treasure.bottom--;
		}
		haveTreasure = true;
	} else if (entranceDoor->y == top) {
		Painter::set(level, c.x, c.y + 2, Terrain::WALL);
		Painter::set(level, c.x, c.y + 1, Terrain::STATUE);
		Painter::set(level, c.x, c.y - 1, Terrain::STATUE);
		treasure = Rect(c.x - 1, top + 1, c.x + 1, top + 3);
		Painter::fill(level, treasure.left, treasure.top,
		              treasure.width() + 1, treasure.height() + 1,
		              Terrain::WALL);
		treasure.bottom--;
		if (entranceDoor->x < c.x) {
			clockwise = true;
			treasure.left++;
		} else {
			clockwise = false;
			treasure.right--;
		}
		haveTreasure = true;
	} else if (entranceDoor->x == right) {
		Painter::set(level, c.x - 2, c.y, Terrain::WALL);
		Painter::set(level, c.x - 1, c.y, Terrain::STATUE);
		Painter::set(level, c.x + 1, c.y, Terrain::STATUE);
		treasure = Rect(right - 3, c.y - 1, right - 1, c.y + 1);
		Painter::fill(level, treasure.left, treasure.top,
		              treasure.width() + 1, treasure.height() + 1,
		              Terrain::WALL);
		treasure.left++;
		if (entranceDoor->y < c.y) {
			clockwise = true;
			treasure.top++;
		} else {
			clockwise = false;
			treasure.bottom--;
		}
		haveTreasure = true;
	} else if (entranceDoor->y == bottom) {
		Painter::set(level, c.x, c.y - 2, Terrain::WALL);
		Painter::set(level, c.x, c.y - 1, Terrain::STATUE);
		Painter::set(level, c.x, c.y + 1, Terrain::STATUE);
		treasure = Rect(c.x - 1, bottom - 3, c.x + 1, bottom - 1);
		Painter::fill(level, treasure.left, treasure.top,
		              treasure.width() + 1, treasure.height() + 1,
		              Terrain::WALL);
		treasure.top++;
		if (entranceDoor->x < c.x) {
			clockwise = false;
			treasure.left++;
		} else {
			clockwise = true;
			treasure.right--;
		}
		haveTreasure = true;
	}
	if (!haveTreasure) {
		// Java leaves `treasure` null and dereferences it below -> NPE.
		spd::throwJavaException(
			"NullPointerException",
			"VaultCircleScanTreasureRoom::paint(): treasure is null "
			"(entrance is not on an edge)");
	}
	Painter::fill(level, treasure.left, treasure.top, treasure.width() + 1,
	              treasure.height() + 1, Terrain::EMPTY_SP);

	// UNPORTED: VaultSentry setup (:118-150) and the treasure drops
	// (:152-168). See the header.
	spd::javaLog(
		"VaultCircleScanTreasureRoom::paint(): UNPORTED sentry and treasure "
		"drops (VaultSentry + VaultLevel loot + Level::drop); clockwise=%d",
		clockwise ? 1 : 0);
}

bool VaultCircleScanTreasureRoom::canPlaceGrass(const Point& p) const {
	(void)p;
	return false;  // no grass to obstruct vision
}

const char* VaultCircleScanTreasureRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredVaultCircleScanTreasureRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"treasure.VaultCircleScanTreasureRoom",
	VaultCircleScanTreasureRoom);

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
