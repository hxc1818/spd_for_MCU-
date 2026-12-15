// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultFlamePathRoom (SPN v4.0.3). See VaultFlamePathRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultFlamePathRoom.h"

#include <algorithm>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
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

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

namespace {

// Java's instance fields LEFT/UP/RIGHT/DOWN (:130-133). Renamed because Room
// already declares LEFT/TOP/RIGHT/BOTTOM and the shadowing checker forbids
// hiding them; the values are Java's.
constexpr int kLeft = 0;
constexpr int kUp = 1;
constexpr int kRight = 2;
constexpr int kDown = 3;

}  // namespace

void VaultFlamePathRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultFlamePathRoom::paint(): entrance() returned null");
	}
	entranceDoor->set(Door::Type::REGULAR);

	const Point c = center();

	const Rect leftSide(left + 1, top + 1, left + 3, bottom - 1);
	const Rect topSide(left + 1, top + 1, right - 1, top + 3);
	const Rect rightSide(right - 3, top + 1, right - 1, bottom - 1);
	const Rect bottomSide(left + 1, bottom - 3, right - 1, bottom - 1);

	Rect treasure;
	bool haveTreasure = false;
	if (entranceDoor->x == left) {
		if (entranceDoor->y < c.y) {
			fillGroup(level, bottomSide, kRight);
			fillGroup(level, rightSide, kUp);
			fillGroup(level, topSide, kLeft);
			Painter::set(level, (left + 1) + level.width() * (top + 6),
			             Terrain::EMPTY_SP);
		} else {
			fillGroup(level, topSide, kRight);
			fillGroup(level, rightSide, kDown);
			fillGroup(level, bottomSide, kLeft);
			Painter::set(level, (left + 1) + level.width() * (top + 4),
			             Terrain::EMPTY_SP);
		}
		treasure = Rect(left + 1, top + 5, left + 5, top + 5);
		haveTreasure = true;
	} else if (entranceDoor->y == top) {
		if (entranceDoor->x < c.x) {
			fillGroup(level, rightSide, kDown);
			fillGroup(level, bottomSide, kLeft);
			fillGroup(level, leftSide, kUp);
			Painter::set(level, (left + 6) + level.width() * (top + 1),
			             Terrain::EMPTY_SP);
		} else {
			fillGroup(level, leftSide, kDown);
			fillGroup(level, bottomSide, kRight);
			fillGroup(level, rightSide, kUp);
			Painter::set(level, (left + 4) + level.width() * (top + 1),
			             Terrain::EMPTY_SP);
		}
		treasure = Rect(left + 5, top + 1, left + 5, top + 5);
		haveTreasure = true;
	} else if (entranceDoor->x == right) {
		if (entranceDoor->y < c.y) {
			fillGroup(level, bottomSide, kLeft);
			fillGroup(level, leftSide, kUp);
			fillGroup(level, topSide, kRight);
			Painter::set(level, (right - 1) + level.width() * (top + 6),
			             Terrain::EMPTY_SP);
		} else {
			fillGroup(level, topSide, kLeft);
			fillGroup(level, leftSide, kDown);
			fillGroup(level, bottomSide, kRight);
			Painter::set(level, (right - 1) + level.width() * (top + 4),
			             Terrain::EMPTY_SP);
		}
		treasure = Rect(right - 5, top + 5, right - 1, top + 5);
		haveTreasure = true;
	} else if (entranceDoor->y == bottom) {
		if (entranceDoor->x < c.x) {
			fillGroup(level, rightSide, kUp);
			fillGroup(level, topSide, kLeft);
			fillGroup(level, leftSide, kDown);
			Painter::set(level, (left + 6) + level.width() * (bottom - 1),
			             Terrain::EMPTY_SP);
		} else {
			fillGroup(level, leftSide, kUp);
			fillGroup(level, topSide, kRight);
			fillGroup(level, rightSide, kDown);
			Painter::set(level, (left + 4) + level.width() * (bottom - 1),
			             Terrain::EMPTY_SP);
		}
		treasure = Rect(left + 5, bottom - 5, left + 5, bottom - 1);
		haveTreasure = true;
	}
	if (!haveTreasure) {
		// Java leaves `treasure` null and dereferences it below -> NPE.
		spd::throwJavaException(
			"NullPointerException",
			"VaultFlamePathRoom::paint(): treasure is null "
			"(entrance is not on an edge)");
	}

	Painter::fill(level, treasure.left, treasure.top, treasure.width() + 1,
	              treasure.height() + 1, Terrain::EMPTY_SP);

	// UNPORTED: the treasure drops (:108-125). See the header.
	spd::javaLog(
		"VaultFlamePathRoom::paint(): UNPORTED treasure drops "
		"(VaultLevel loot + Level::drop); terrain painted only");
}

// Java: public void fillGroup(Level level, Rect space, int dir) (:135-188)
void VaultFlamePathRoom::fillGroup(Level& level, const Rect& space, int dir) {
	std::vector<int> priorOffsets;
	int ofs;
	int delay;
	if (dir == kLeft) {
		for (int y = space.top; y <= space.bottom; y++) {
			do {
				ofs = Random::Int(5);
			} while (std::find(priorOffsets.begin(), priorOffsets.end(), ofs) !=
			         priorOffsets.end());
			delay = 0;
			for (int x = space.right; x >= space.left; x--) {
				// UNPORTED: VaultLevel.VaultFlameTrap.setupTrap(level,
				// x + level.width()*y, delay + ofs, 5, 2);
				(void)level;
				delay++;
			}
			priorOffsets.push_back(ofs);
		}
	} else if (dir == kRight) {
		for (int y = space.top; y <= space.bottom; y++) {
			do {
				ofs = Random::Int(5);
			} while (std::find(priorOffsets.begin(), priorOffsets.end(), ofs) !=
			         priorOffsets.end());
			delay = 0;
			for (int x = space.left; x <= space.right; x++) {
				// UNPORTED: VaultLevel.VaultFlameTrap.setupTrap(...);
				delay++;
			}
			priorOffsets.push_back(ofs);
		}
	} else if (dir == kUp) {
		for (int x = space.left; x <= space.right; x++) {
			do {
				ofs = Random::Int(5);
			} while (std::find(priorOffsets.begin(), priorOffsets.end(), ofs) !=
			         priorOffsets.end());
			delay = 0;
			for (int y = space.bottom; y >= space.top; y--) {
				// UNPORTED: VaultLevel.VaultFlameTrap.setupTrap(...);
				delay++;
			}
			priorOffsets.push_back(ofs);
		}
	} else if (dir == kDown) {
		for (int x = space.left; x <= space.right; x++) {
			do {
				ofs = Random::Int(5);
			} while (std::find(priorOffsets.begin(), priorOffsets.end(), ofs) !=
			         priorOffsets.end());
			delay = 0;
			for (int y = space.top; y <= space.bottom; y++) {
				// UNPORTED: VaultLevel.VaultFlameTrap.setupTrap(...);
				delay++;
			}
			priorOffsets.push_back(ofs);
		}
	}
}

const char* VaultFlamePathRoom::javaClassName() const { return JAVA_CLASS_NAME; }

namespace {

const bool kRegisteredVaultFlamePathRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"treasure.VaultFlamePathRoom",
	VaultFlamePathRoom);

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
