// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultHallwayRoom
// (SPN v4.0.3). See VaultHallwayRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultHallwayRoom.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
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

void VaultHallwayRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	if (wide()) {
		Painter::fill(level, left + 1, top + 4, width() - 2, 3, Terrain::EMPTY);
		Painter::fill(level, left + 6, top + 1, 1, height() - 2, Terrain::EMPTY);
		Painter::fill(level, right - 7, top + 1, 1, height() - 2, Terrain::EMPTY);
	} else {
		Painter::fill(level, left + 4, top + 1, 3, height() - 2, Terrain::EMPTY);
		Painter::fill(level, left + 1, top + 6, width() - 2, 1, Terrain::EMPTY);
		Painter::fill(level, left + 1, bottom - 7, width() - 2, 1, Terrain::EMPTY);
	}

	const Point c = center();

	spd::ArrayList<int> lootPositions;

	if (wide()) {
		lootPositions.add(left + 2 + c.y * level.width());
		lootPositions.add(right - 2 + c.y * level.width());
	} else {
		lootPositions.add(c.x + (top + 2) * level.width());
		lootPositions.add(c.x + (bottom - 2) * level.width());
	}

	// Place a single treasure item: either on a side without doors, or in the
	// centre when doors are on both sides.
	for (const auto& door : connected.values().vec()) {
		if (door == nullptr) {
			// Java: level.pointToCell(null) -> NullPointerException.
			spd::throwJavaException(
				"NullPointerException",
				"VaultHallwayRoom::paint(): connected room has no Door yet");
		}
		// Java iterates a snapshot (toArray) while removing by VALUE
		// (remove((Integer) i)); spd::ArrayList<int>::remove is index-based,
		// so the first index of the value is removed instead.
		const std::vector<int> snapshot = lootPositions.toArray();
		for (const int i : snapshot) {
			if (level.distance(i, level.pointToCell(*door)) <= 6) {
				const int at = lootPositions.indexOf(i);
				if (at >= 0) {
					lootPositions.remove(at);
				}
			}
		}
	}

	if (lootPositions.isEmpty()) {
		lootPositions.add(level.pointToCell(c));
	}

	// Java: Item i = level.findPrizeItem(EquipableItem.class);
	// The class handle is resolved through the registry (it is a Bundlable
	// stub at this commit); with an empty prize list findPrizeItem returns
	// null exactly like Java.
	const spd::Class* const equipableItem = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem");
	spd::Ref<items::Item> i = equipableItem != nullptr
	                              ? level.findPrizeItem(equipableItem)
	                              : level.findPrizeItem();
	if (i != nullptr) {
		// Level::drop is a loud stub (Item/Heap placement), exactly the
		// Java drop's C++ limit.
		level.drop(i, lootPositions.get(0));
	}

	// UNPORTED: the enemy spawn (:86-123).
	//   nextToEntry ...; do { enemy = level.createMob();
	//       if (nextToEntry && !(enemy instanceof VaultSkeleton
	//                            || enemy instanceof VaultDM100))
	//           valid = false; ... } while (!valid);
	//   for (Class<?extends Mob> cls : toReturn)
	//       ((VaultLevel) level).returnMob(cls);
	//   enemy.setupStealthGameplayWanderPositions(... Random.Int(2));
	//   enemy.pos = level.pointToCell(c); enemy.state = enemy.WANDERING;
	//   level.mobs.add(enemy);
	// VaultLevel is a registry stub at this commit and the vault mobs are
	// Wave 33A stubs; the block's RNG draws are skipped with it.
	spd::javaLog(
		"VaultHallwayRoom::paint(): UNPORTED enemy spawn (VaultLevel + Wave "
		"33A vault mobs); terrain painted only");

	for (const auto& door : connected.values().vec()) {
		if (door == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"VaultHallwayRoom::paint(): connected room has no Door yet");
		}
		door->set(Door::Type::REGULAR);
		if (wide()) {
			if (door->x == left) {
				Painter::drawLine(level, Point(door->x + 1, door->y),
				                  Point(left + 1, c.y), Terrain::EMPTY);
			} else if (door->x == right) {
				Painter::drawLine(level, Point(door->x - 1, door->y),
				                  Point(right - 1, c.y), Terrain::EMPTY);
			} else if (door->x <= left + 3 || door->x >= right - 3) {
				Painter::drawInside(level, *this, *door, 5, Terrain::EMPTY);
			} else {
				int closestX;
				if (door->x < c.x || (door->x == c.x && Random::Int(2) == 0)) {
					closestX = left + 6;
				} else {
					closestX = right - 7;
				}
				if (door->y == top) {
					Painter::drawLine(level, Point(door->x, door->y + 1),
					                  Point(closestX, door->y + 1),
					                  Terrain::EMPTY);
				} else {
					Painter::drawLine(level, Point(door->x, door->y - 1),
					                  Point(closestX, door->y - 1),
					                  Terrain::EMPTY);
				}
			}
		} else {
			if (door->y == top) {
				Painter::drawLine(level, Point(door->x, door->y + 1),
				                  Point(c.x, top + 1), Terrain::EMPTY);
			} else if (door->y == bottom) {
				Painter::drawLine(level, Point(door->x, door->y - 1),
				                  Point(c.x, bottom - 1), Terrain::EMPTY);
			} else if (door->y <= top + 3 || door->y >= bottom - 3) {
				Painter::drawInside(level, *this, *door, 5, Terrain::EMPTY);
			} else {
				int closestY;
				if (door->y < c.y || (door->y == c.y && Random::Int(2) == 0)) {
					closestY = top + 6;
				} else {
					closestY = bottom - 7;
				}
				if (door->x == left) {
					Painter::drawLine(level, Point(door->x + 1, door->y),
					                  Point(door->x + 1, closestY),
					                  Terrain::EMPTY);
				} else {
					Painter::drawLine(level, Point(door->x - 1, door->y),
					                  Point(door->x - 1, closestY),
					                  Terrain::EMPTY);
				}
			}
		}
	}
}

const char* VaultHallwayRoom::javaClassName() const { return JAVA_CLASS_NAME; }

namespace {

const bool kRegisteredVaultHallwayRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultHallwayRoom",
	VaultHallwayRoom);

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
