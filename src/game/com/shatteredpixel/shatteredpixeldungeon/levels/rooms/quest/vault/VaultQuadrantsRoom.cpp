// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.
// VaultQuadrantsRoom (SPN v4.0.3). See VaultQuadrantsRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultQuadrantsRoom.h"

#include "compat/compat.h"
#include "compat/java_list.h"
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

void VaultQuadrantsRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	const Point c = center();
	Painter::drawInside(level, *this, Point(left, c.y), 3, Terrain::WALL);
	Painter::drawInside(level, *this, Point(right, c.y), 3, Terrain::WALL);
	Painter::drawInside(level, *this, Point(c.x, top), 3, Terrain::WALL);
	Painter::drawInside(level, *this, Point(c.x, bottom), 3, Terrain::WALL);

	Painter::set(level, c, Terrain::STATUE);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"VaultQuadrantsRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	spd::ArrayList<Point> spawnPositions;
	spawnPositions.add(Point(left + 2, top + 2));
	spawnPositions.add(Point(right - 2, top + 2));
	spawnPositions.add(Point(right - 2, bottom - 2));
	spawnPositions.add(Point(left + 2, bottom - 2));

	// Java snapshots the list with toArray() before removing, so iterating the
	// copy while mutating the original is safe -- reproduced explicitly.
	// Point has no operator== in the port (Java relies on Point.equals), so the
	// value removal is spelled out with equals().
	const std::vector<Point> snapshot = spawnPositions.toArray();
	for (const Point& p : snapshot) {
		for (const auto& entry : connected.entries()) {
			if (entry.value == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"VaultQuadrantsRoom::paint(): connected room has no Door "
					"yet");
			}
			if (Point::distance(p, *entry.value) <= 3) {
				for (int i = 0; i < spawnPositions.size(); i++) {
					if (spawnPositions.get(i).equals(p)) {
						spawnPositions.remove(i);
						break;
					}
				}
			}
		}
	}

	if (!spawnPositions.isEmpty()) {
		bool nextToEntry = false;
		for (const auto& entry : connected.entries()) {
			if (entry.key->isEntrance()) {
				nextToEntry = true;
			}
		}

		// UNPORTED: Mob creation, the VaultSkeleton/VaultDM100 instanceof
		// check, VaultLevel.returnMob and the mob-tier tables, plus
		// VaultLevel.createEquipment and Level::drop(...).type = Heap.Type.CHEST.
		(void)nextToEntry;

		// Java: Point enemyCorner = Random.element(spawnPositions). The draw is
		// kept; the corner only configured the unported enemy and chest.
		const Point* enemyCorner = Random::element(spawnPositions.vec());
		(void)enemyCorner;
	}
}

const char* VaultQuadrantsRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredVaultQuadrantsRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultQuadrantsRoom",
	VaultQuadrantsRoom);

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
