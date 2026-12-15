// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultLaserTreasureRoom (SPN v4.0.3). See VaultLaserTreasureRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultLaserTreasureRoom.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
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

void VaultLaserTreasureRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultLaserTreasureRoom::paint(): entrance() returned null");
	}
	entranceDoor->set(Door::Type::REGULAR);

	Rect itemPlace;

	if (entranceDoor->x == left || entranceDoor->x == right) {
		const int areaTop = static_cast<int>(GameMath::gate(
			static_cast<float>(top + 2), static_cast<float>(entranceDoor->y - 2),
			static_cast<float>(bottom - 6)));
		Painter::fill(level, left + 1, areaTop, 9, 5, Terrain::EMPTY);
		if (entranceDoor->x == left) {
			itemPlace = Rect(right - 1, areaTop, right - 1, areaTop + 4);
			for (int x = right - 2; x > left + 1; x--) {
				// UNPORTED: VaultLaser sentry (Wave 33A). Its pedestal is real.
				const int sentryPos = x + level.width() * (areaTop - 1);
				Painter::set(level, sentryPos, Terrain::PEDESTAL);
				// sentry.laserDirs = {sentryPos + width}; curCooldown =
				// right - x; afterShotCooldown = 3; giveWarning = false;

				// second row is only visual, to avoid double damage
				const int visualPos = x + level.width() * (areaTop + 5);
				Painter::set(level, visualPos, Terrain::PEDESTAL);
				// sentry.laserDirs = {visualPos - width};
				// curCooldown = afterShotCooldown = Integer.MAX_VALUE;
			}
		} else {
			itemPlace = Rect(left + 1, areaTop, left + 1, areaTop + 4);
			for (int x = left + 2; x < right - 1; x++) {
				// UNPORTED: VaultLaser sentry (Wave 33A). Its pedestal is real.
				const int sentryPos = x + level.width() * (areaTop - 1);
				Painter::set(level, sentryPos, Terrain::PEDESTAL);
				// curCooldown = x - left; afterShotCooldown = 3;

				// second row is only visual, to avoid double damage
				const int visualPos = x + level.width() * (areaTop + 5);
				Painter::set(level, visualPos, Terrain::PEDESTAL);
				// curCooldown = afterShotCooldown = Integer.MAX_VALUE;
			}
		}
	} else {
		const int areaLeft = static_cast<int>(GameMath::gate(
			static_cast<float>(left + 2), static_cast<float>(entranceDoor->x - 2),
			static_cast<float>(right - 6)));
		Painter::fill(level, areaLeft, top + 1, 5, 9, Terrain::EMPTY);
		if (entranceDoor->y == top) {
			itemPlace = Rect(areaLeft, bottom - 1, areaLeft + 4, bottom - 1);
			for (int y = bottom - 2; y > top + 1; y--) {
				// UNPORTED: VaultLaser sentry (Wave 33A). Its pedestal is real.
				const int sentryPos = areaLeft - 1 + level.width() * y;
				Painter::set(level, sentryPos, Terrain::PEDESTAL);
				// curCooldown = bottom - y; afterShotCooldown = 3;

				// second row is only visual, to avoid double damage
				const int visualPos = areaLeft + 5 + level.width() * y;
				Painter::set(level, visualPos, Terrain::PEDESTAL);
				// curCooldown = afterShotCooldown = Integer.MAX_VALUE;
			}
		} else {
			itemPlace = Rect(areaLeft, top + 1, areaLeft + 4, top + 1);
			for (int y = top + 2; y < bottom - 1; y++) {
				// UNPORTED: VaultLaser sentry (Wave 33A). Its pedestal is real.
				const int sentryPos = areaLeft - 1 + level.width() * y;
				Painter::set(level, sentryPos, Terrain::PEDESTAL);
				// curCooldown = y - top; afterShotCooldown = 3;

				// second row is only visual, to avoid double damage
				const int visualPos = areaLeft + 5 + level.width() * y;
				Painter::set(level, visualPos, Terrain::PEDESTAL);
				// curCooldown = afterShotCooldown = Integer.MAX_VALUE;
			}
		}
	}

	Painter::drawInside(level, *this, *entranceDoor, 1, Terrain::EMPTY);

	Painter::fill(level, itemPlace.left, itemPlace.top, itemPlace.width() + 1,
	              itemPlace.height() + 1, Terrain::EMPTY_SP);

	// UNPORTED: the treasure drops (:148-164). See the header.
	spd::javaLog(
		"VaultLaserTreasureRoom::paint(): UNPORTED treasure drops "
		"(VaultLevel loot + Level::drop); terrain painted only");
}

const char* VaultLaserTreasureRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredVaultLaserTreasureRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"treasure.VaultLaserTreasureRoom",
	VaultLaserTreasureRoom);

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
