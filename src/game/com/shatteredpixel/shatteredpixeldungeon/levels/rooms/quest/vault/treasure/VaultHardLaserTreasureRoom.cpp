// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultHardLaserTreasureRoom (SPN v4.0.3). See
// VaultHardLaserTreasureRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultHardLaserTreasureRoom.h"

#include <climits>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfBlink.h"
#include "game/com/watabou/utils/GameMath.h"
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

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

void VaultHardLaserTreasureRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultHardLaserTreasureRoom::paint(): entrance() returned null");
	}
	entranceDoor->set(Door::Type::REGULAR);

	Rect itemPlace;

	if (entranceDoor->x == left || entranceDoor->x == right) {
		const int areaTop = static_cast<int>(GameMath::gate(
			static_cast<float>(top + 1), static_cast<float>(entranceDoor->y - 2),
			static_cast<float>(bottom - 5)));
		Painter::fill(level, left + 1, areaTop, 9, 5, Terrain::EMPTY_SP);
		if (entranceDoor->x == left) {
			itemPlace = Rect(right - 1, areaTop, right - 1, areaTop + 4);
			for (int x = right - 2; x > left + 1; x--) {
				// UNPORTED: VaultLaser sentry (Wave 33A). Its pedestal is real.
				const int sentryPos = x + level.width() * areaTop;
				Painter::set(level, sentryPos, Terrain::PEDESTAL);
				// sentry.laserDirs = {sentryPos + width}; curCooldown =
				// right - x; afterShotCooldown = 2; shotsAfterCooldown = 6;
				// giveWarning = false; level.mobs.add(sentry);

				// second row is only visual, to avoid double damage
				const int visualPos = x + level.width() * (areaTop + 4);
				Painter::set(level, visualPos, Terrain::PEDESTAL);
				// sentry.laserDirs = {visualPos - width};
				// curCooldown = afterShotCooldown = Integer.MAX_VALUE;
				// shotsAfterCooldown = 0; giveWarning = false;
			}
		} else {
			itemPlace = Rect(left + 1, areaTop, left + 1, areaTop + 4);
			for (int x = left + 2; x < right - 1; x++) {
				// UNPORTED: VaultLaser sentry (Wave 33A). Its pedestal is real.
				const int sentryPos = x + level.width() * areaTop;
				Painter::set(level, sentryPos, Terrain::PEDESTAL);
				// sentry.laserDirs = {sentryPos + width}; curCooldown =
				// x - left; afterShotCooldown = 2; shotsAfterCooldown = 6;
				// giveWarning = false;

				// second row is only visual, to avoid double damage
				const int visualPos = x + level.width() * (areaTop + 4);
				Painter::set(level, visualPos, Terrain::PEDESTAL);
				// curCooldown = afterShotCooldown = Integer.MAX_VALUE;
				// shotsAfterCooldown = 0;
			}
		}
	} else {
		const int areaLeft = static_cast<int>(GameMath::gate(
			static_cast<float>(left + 1), static_cast<float>(entranceDoor->x - 2),
			static_cast<float>(right - 5)));
		Painter::fill(level, areaLeft, top + 1, 5, 9, Terrain::EMPTY_SP);
		if (entranceDoor->y == top) {
			itemPlace = Rect(areaLeft, bottom - 1, areaLeft + 4, bottom - 1);
			for (int y = bottom - 2; y > top + 1; y--) {
				// UNPORTED: VaultLaser sentry (Wave 33A). Its pedestal is real.
				const int sentryPos = areaLeft + level.width() * y;
				Painter::set(level, sentryPos, Terrain::PEDESTAL);
				// curCooldown = bottom - y; afterShotCooldown = 2;
				// shotsAfterCooldown = 6;

				// second row is only visual, to avoid double damage
				const int visualPos = areaLeft + 4 + level.width() * y;
				Painter::set(level, visualPos, Terrain::PEDESTAL);
				// curCooldown = afterShotCooldown = Integer.MAX_VALUE;
				// shotsAfterCooldown = 0;
			}
		} else {
			itemPlace = Rect(areaLeft, top + 1, areaLeft + 4, top + 1);
			for (int y = top + 2; y < bottom - 1; y++) {
				// UNPORTED: VaultLaser sentry (Wave 33A). Its pedestal is real.
				const int sentryPos = areaLeft + level.width() * y;
				Painter::set(level, sentryPos, Terrain::PEDESTAL);
				// curCooldown = y - top; afterShotCooldown = 2;
				// shotsAfterCooldown = 6;

				// second row is only visual, to avoid double damage
				const int visualPos = areaLeft + 4 + level.width() * y;
				Painter::set(level, visualPos, Terrain::PEDESTAL);
				// curCooldown = afterShotCooldown = Integer.MAX_VALUE;
				// shotsAfterCooldown = 0;
			}
		}
	}

	Painter::fill(level, itemPlace.left, itemPlace.top, itemPlace.width() + 1,
	              itemPlace.height() + 1, Terrain::EMPTY_SP);

	// UNPORTED: the treasure drops (:155-168). See the header.
	spd::javaLog(
		"VaultHardLaserTreasureRoom::paint(): UNPORTED treasure drops "
		"(VaultLevel loot + Level::drop); terrain painted only");

	// Java: level.addItemToSpawn(new StoneOfBlink()) (:170) -- the stone class
	// is ported, so the spawn list entry is real.
	level.addItemToSpawn(spd::makeRef<items::stones::StoneOfBlink>());
}

const char* VaultHardLaserTreasureRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredVaultHardLaserTreasureRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"treasure.VaultHardLaserTreasureRoom",
	VaultHardLaserTreasureRoom);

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
