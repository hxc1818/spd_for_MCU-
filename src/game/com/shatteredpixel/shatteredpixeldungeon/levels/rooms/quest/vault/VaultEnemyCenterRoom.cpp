// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.
// VaultEnemyCenterRoom (SPN v4.0.3). See VaultEnemyCenterRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultEnemyCenterRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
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

using spd::game::com::watabou::utils::Point;

using painters::Painter;

void VaultEnemyCenterRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	Painter::fill(level, *this, 2, Terrain::WALL);
	Painter::fill(level, *this, 3, Terrain::EMPTY);
	Painter::drawLine(level, Point(left + 1, top + 3),
	                  Point(right - 1, top + 3), Terrain::EMPTY);
	Painter::drawLine(level, Point(left + 1, bottom - 3),
	                  Point(right - 1, bottom - 3), Terrain::EMPTY);
	Painter::drawLine(level, Point(left + 3, top + 1),
	                  Point(left + 3, bottom - 1), Terrain::EMPTY);
	Painter::drawLine(level, Point(right - 3, top + 1),
	                  Point(right - 3, bottom - 1), Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"VaultEnemyCenterRoom::paint(): connected room has no Door "
				"yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	// UNPORTED: the enemy/treasure block (:58-130).
	//   nextToEntry from connected.keySet();
	//   do { enemy = level.createMob();
	//       if (nextToEntry && !(enemy instanceof VaultSkeleton
	//                            || enemy instanceof VaultDM100))
	//           valid = false; ... } while (!valid);
	//   for (Class<?extends Mob> cls : toReturn)
	//       ((VaultLevel) level).returnMob(cls);
	//   int[] wanderPositions = ... (Random.Int(2) picks the order);
	//   int idx = Random.Int(4); enemy.pos = wanderPositions[idx];
	//   enemy.setupStealthGameplayWanderPositions(wanderPositions, idx);
	//   enemy.state = enemy.WANDERING; level.mobs.add(enemy);
	//   int tier = ... VaultLevel.T1Mobs/T2Mobs/T3Mobs, Elemental ...;
	//   Item treasure = ((VaultLevel)level).createEquipment(tier);
	//   level.drop(treasure, level.pointToCell(c)).type = Heap.Type.CHEST;
	// VaultLevel is a registry stub at this commit, the vault mobs are Wave
	// 33A stubs, and Level::drop is a loud stub. The block's RNG draws are
	// skipped with it.
	spd::javaLog(
		"VaultEnemyCenterRoom::paint(): UNPORTED enemy/treasure block "
		"(VaultLevel + Wave 33A vault mobs); terrain painted only");
}

// Java: @Override public boolean canPlaceItem(Point p, Level l) (:133-140)
bool VaultEnemyCenterRoom::canPlaceItem(const Point& p, Level& l) const {
	const Point c = center();
	if (spd::Math::abs(c.x - p.x) <= 2) return false;
	if (spd::Math::abs(c.y - p.y) <= 2) return false;
	return Room::canPlaceItem(p, l);
}

const char* VaultEnemyCenterRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredVaultEnemyCenterRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultEnemyCenterRoom",
	VaultEnemyCenterRoom);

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
