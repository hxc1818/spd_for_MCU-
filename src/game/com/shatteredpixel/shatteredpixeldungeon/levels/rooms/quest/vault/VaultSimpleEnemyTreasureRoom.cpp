// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.
// VaultSimpleEnemyTreasureRoom (SPN v4.0.3). See
// VaultSimpleEnemyTreasureRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultSimpleEnemyTreasureRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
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

void VaultSimpleEnemyTreasureRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	int enemyPos = 0;
	int treasurePos = 0;
	// The switch's single Random.Int(4) draw decides the alcove, exactly as in
	// Java.
	switch (Random::Int(4)) {
	case 0:
		Painter::fill(level, left + 2, top + 2, 6, 6, Terrain::WALL);
		Painter::fill(level, left + 3, top + 3, 4, 4, Terrain::EMPTY_SP);
		Painter::fill(level, left + 4, top + 7, 2, 1, Terrain::EMPTY_SP);
		Painter::fill(level, left + 7, top + 4, 1, 2, Terrain::EMPTY_SP);
		enemyPos = level.pointToCell(Point(left + 4, top + 4));
		treasurePos = level.pointToCell(Point(left + 3, top + 3));
		break;
	case 1:
		Painter::fill(level, left + 3, top + 2, 6, 6, Terrain::WALL);
		Painter::fill(level, left + 4, top + 3, 4, 4, Terrain::EMPTY_SP);
		Painter::fill(level, left + 5, top + 7, 2, 1, Terrain::EMPTY_SP);
		Painter::fill(level, left + 3, top + 4, 1, 2, Terrain::EMPTY_SP);
		enemyPos = level.pointToCell(Point(right - 4, top + 4));
		treasurePos = level.pointToCell(Point(right - 3, top + 3));
		break;
	case 2:
		Painter::fill(level, left + 3, top + 3, 6, 6, Terrain::WALL);
		Painter::fill(level, left + 4, top + 4, 4, 4, Terrain::EMPTY_SP);
		Painter::fill(level, left + 5, top + 3, 2, 1, Terrain::EMPTY_SP);
		Painter::fill(level, left + 3, top + 5, 1, 2, Terrain::EMPTY_SP);
		enemyPos = level.pointToCell(Point(right - 4, bottom - 4));
		treasurePos = level.pointToCell(Point(right - 3, bottom - 3));
		break;
	case 3:
		Painter::fill(level, left + 2, top + 3, 6, 6, Terrain::WALL);
		Painter::fill(level, left + 3, top + 4, 4, 4, Terrain::EMPTY_SP);
		Painter::fill(level, left + 4, top + 3, 2, 1, Terrain::EMPTY_SP);
		Painter::fill(level, left + 7, top + 5, 1, 2, Terrain::EMPTY_SP);
		enemyPos = level.pointToCell(Point(left + 4, bottom - 4));
		treasurePos = level.pointToCell(Point(left + 3, bottom - 3));
		break;
	default:
		break;  // Java's switch has no default; Int(4) is 0..3.
	}
	(void)enemyPos;
	(void)treasurePos;

	// UNPORTED: the enemy/treasure block (:82-124).
	//   no T1 mobs: do { enemy = level.createMob();
	//       for (Class<?extends Mob> cls : VaultLevel.T1Mobs)
	//           if (cls.equals(enemy.getClass())) { valid = false;
	//               toReturn.add(...); }
	//   } while (!valid);
	//   for (Class<?extends Mob> cls : toReturn)
	//       ((VaultLevel) level).returnMob(cls);
	//   int tier = ... VaultLevel.T2Mobs/T3Mobs, Elemental ...;
	//   Item treasure = ((VaultLevel)level).createEquipment(tier);
	//   level.drop(treasure, treasurePos).type = Heap.Type.CHEST;
	//   doors -> REGULAR; enemy.pos = enemyPos; level.mobs.add(enemy);
	// VaultLevel is a registry stub at this commit, the vault mobs are Wave
	// 33A stubs, and Level::drop is a loud stub. The block's RNG draws
	// (createMob) are skipped with it.
	spd::javaLog(
		"VaultSimpleEnemyTreasureRoom::paint(): UNPORTED enemy/treasure "
		"block (VaultLevel + Wave 33A vault mobs); terrain painted only");

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"VaultSimpleEnemyTreasureRoom::paint(): connected room has no "
				"Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}
}

bool VaultSimpleEnemyTreasureRoom::canPlaceItem(const Point& p,
                                                Level& l) const {
	const Point c = center();
	if (spd::Math::abs(c.x - p.x) <= 2) return false;
	if (spd::Math::abs(c.y - p.y) <= 2) return false;
	return Room::canPlaceItem(p, l);
}

const char* VaultSimpleEnemyTreasureRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredVaultSimpleEnemyTreasureRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultSimpleEnemyTreasureRoom",
	VaultSimpleEnemyTreasureRoom);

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
