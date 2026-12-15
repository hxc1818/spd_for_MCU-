// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultLasersRoom
// (SPN v4.0.3). See VaultLasersRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultLasersRoom.h"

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

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

void VaultLasersRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 2, Terrain::EMPTY);

	// Java order: draw the doorway inward first, then set the door type.
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"VaultLasersRoom::paint(): connected room has no Door yet");
		}
		Painter::drawInside(level, *this, *entry.value, 2, Terrain::EMPTY);
		entry.value->set(Door::Type::REGULAR);
	}

	for (int x = left + 2; x <= right - 2; x++) {
		if (level.map[static_cast<size_t>(x + (top + 1) * level.width())] ==
		        Terrain::WALL &&
		    level.map[static_cast<size_t>(x + (bottom - 1) * level.width())] ==
		        Terrain::WALL) {
			// UNPORTED: VaultLaser laser = new VaultLaser(); (Wave 33A)
			int cell;
			if (Random::Int(2) == 0) {
				cell = x + level.width() * (top + 1);
				Painter::set(level, cell, Terrain::PEDESTAL);
				// UNPORTED: laser.laserDirs = new int[]{cell+level.width()};
				//           laser.pos = cell;
			} else {
				cell = x + level.width() * (bottom - 1);
				Painter::set(level, cell, Terrain::PEDESTAL);
				// UNPORTED: laser.laserDirs = new int[]{cell-level.width()};
				//           laser.pos = cell;
			}
			// The cooldown draws are kept so the RNG stream stays exactly
			// Java's; they have no field to land in until VaultLaser lands.
			const int afterShotCooldown = Random::IntRange(7, 9);
			const int curCooldown = Random::IntRange(1, afterShotCooldown);
			(void)curCooldown;
			// UNPORTED: laser.afterShotCooldown = afterShotCooldown;
			//           laser.curCooldown = curCooldown;
			//           level.mobs.add(laser);
		}
	}

	for (int y = top + 2; y <= bottom - 2; y++) {
		if (level.map[static_cast<size_t>(left + 1 + y * level.width())] ==
		        Terrain::WALL &&
		    level.map[static_cast<size_t>(right - 1 + y * level.width())] ==
		        Terrain::WALL) {
			// UNPORTED: VaultLaser laser = new VaultLaser(); (Wave 33A)
			int cell;
			if (Random::Int(2) == 0) {
				cell = left + 1 + level.width() * y;
				Painter::set(level, cell, Terrain::PEDESTAL);
				// UNPORTED: laser.laserDirs = new int[]{cell+1};
				//           laser.pos = cell;
			} else {
				cell = right - 1 + level.width() * y;
				Painter::set(level, cell, Terrain::PEDESTAL);
				// UNPORTED: laser.laserDirs = new int[]{cell-1};
				//           laser.pos = cell;
			}
			const int afterShotCooldown = Random::IntRange(7, 9);
			const int curCooldown = Random::IntRange(1, afterShotCooldown);
			(void)curCooldown;
			// UNPORTED: laser.afterShotCooldown = afterShotCooldown;
			//           laser.curCooldown = curCooldown;
			//           level.mobs.add(laser);
		}
	}
}

bool VaultLasersRoom::canPlaceCharacter(const Point& p, Level& l) const {
	(void)p;
	(void)l;
	return false;
}

const char* VaultLasersRoom::javaClassName() const { return JAVA_CLASS_NAME; }

namespace {

const bool kRegisteredVaultLasersRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultLasersRoom",
	VaultLasersRoom);

}  // namespace

}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
