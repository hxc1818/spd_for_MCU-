// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultTokensRoom
// (SPN v4.0.3). See VaultTokensRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultTokensRoom.h"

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

void VaultTokensRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	const Point c = center();

	if (wide()) {
		int leftDoor = 0;
		int rightDoor = 0;
		for (const auto& door : connected.values().vec()) {
			if (door == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"VaultTokensRoom::paint(): connected room has no Door "
					"yet");
			}
			if (door->x < c.x) {
				leftDoor = 1;
				Painter::fill(level, left + 1, top + 1, (width() - 2) / 2,
				              height() - 2, Terrain::EMPTY);
			} else {
				rightDoor = 1;
				Painter::fill(level, c.x + 1, top + 1, (width() - 2) / 2,
				              height() - 2, Terrain::EMPTY);
			}
		}

		Painter::fillDiamond(level, left + 3, top + 1, 9, 9, Terrain::WALL);
		Painter::fillDiamond(level, left + 9, top + 1, 9, 9, Terrain::WALL);
		Painter::fillDiamond(level, left + 5, top + 1, 9, 9, Terrain::EMPTY_SP);
		Painter::fillDiamond(level, left + 7, top + 1, 9, 9, Terrain::EMPTY_SP);
		Painter::fill(level, left + 4 - leftDoor, c.y,
		              13 + leftDoor + rightDoor, 1, Terrain::EMPTY);
		Painter::fill(level, left + 4, c.y, 13, 1, Terrain::EMPTY_SP);
	} else {
		int topdoor = 0;
		int bottomDoor = 0;
		for (const auto& door : connected.values().vec()) {
			if (door == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"VaultTokensRoom::paint(): connected room has no Door "
					"yet");
			}
			if (door->y < c.y) {
				topdoor = 1;
				Painter::fill(level, left + 1, top + 1, width() - 2,
				              (height() - 2) / 2, Terrain::EMPTY);
			} else {
				bottomDoor = 1;
				Painter::fill(level, left + 1, c.y + 1, width() - 2,
				              (height() - 2) / 2, Terrain::EMPTY);
			}
		}

		Painter::fillDiamond(level, left + 1, top + 3, 9, 9, Terrain::WALL);
		Painter::fillDiamond(level, left + 1, top + 9, 9, 9, Terrain::WALL);
		Painter::fillDiamond(level, left + 1, top + 5, 9, 9, Terrain::EMPTY_SP);
		Painter::fillDiamond(level, left + 1, top + 7, 9, 9, Terrain::EMPTY_SP);
		Painter::fill(level, c.x, top + 4 - topdoor, 1,
		              13 + topdoor + bottomDoor, Terrain::EMPTY);
		Painter::fill(level, c.x, top + 4, 1, 13, Terrain::EMPTY_SP);
	}

	Painter::fillDiamond(level, c.x - 3, c.y - 3, 7, 7, Terrain::WALL);
	Painter::fill(level, c.x - 1, c.y - 1, 3, 3, Terrain::EMPTY_SP);

	Painter::fill(level, c.x - 2, c.y, 5, 1, Terrain::EMPTY_SP);
	Painter::fill(level, c.x, c.y - 1, 1, 5, Terrain::EMPTY_SP);

	Painter::set(level, c.x - 1, c.y - 1, Terrain::REGION_DECO_ALT);
	Painter::set(level, c.x + 1, c.y - 1, Terrain::REGION_DECO_ALT);

	// UNPORTED: the centre visuals.
	//   Carpet carpet = new Carpet(); carpet.setRect(c.x-1, c.y-1, 3, 3);
	//   carpet.overrideTile(0, 0, Carpet.CITY_PEDESTAL_TL); ...
	//   level.customTiles.add(carpet);
	// Carpet is not ported (it needs Assets/Texture and the noosa Tilemap).

	Painter::set(level, c.x, c.y + 3, Terrain::LOCKED_DOOR);

	// UNPORTED: the token-door mob and its visual.
	//   VaultTokenDoor door = new VaultTokenDoor();
	//   door.pos = c.x + (c.y+3)*level.width(); level.mobs.add(door);
	//   TokenDoorFloor doorFloor = new TokenDoorFloor();
	//   doorFloor.pos(door.pos, level); level.customTiles.add(doorFloor);
	// VaultTokenDoor is a Wave 33A registry stub and TokenDoorFloor needs
	// Assets.Environment.CITY_QUEST (unported).

	// UNPORTED: the mirror NPC.
	//   VaultMirror mirror = new VaultMirror();
	//   mirror.createReward(Dungeon.hero.heroClass);
	//   mirror.pos = c.x + (c.y-1)*level.width(); level.mobs.add(mirror);
	// VaultMirror is a Wave 33A registry stub.

	// Java: if (Random.Int(2) == 0) { drop(createEquipment(3), ...);
	//                                       drop(createConsumabe(3), ...); }
	//                                 else { the two swapped }
	// VaultLevel is a registry stub and Level::drop is a loud stub. The draw
	// is kept so the RNG stream stays aligned with Java.
	const int treasureSide = Random::Int(2);
	(void)treasureSide;
	// UNPORTED: ((VaultLevel) level).createEquipment(3) / createConsumabe(3)
	// and the two level.drop() calls on either side of the centre.

	// UNPORTED: the wandering enemy (:129-161).
	//   do { enemy = level.createMob();
	//       if (Char.hasProp(enemy, Char.Property.LARGE))
	//           toReturn.add(enemy.getClass());
	//   } while (Char.hasProp(enemy, Char.Property.LARGE));
	//   int[] wanderPositions = ... (Random.Int(2) picks the order);
	//   int idx = Random.Int(4); enemy.pos = wanderPositions[idx];
	//   enemy.setupStealthGameplayWanderPositions(wanderPositions, idx);
	//   enemy.state = enemy.WANDERING; level.mobs.add(enemy);
	//   for (Class<?extends Mob> cls : toReturn)
	//       ((VaultLevel) level).returnMob(cls);
	spd::javaLog(
		"VaultTokensRoom::paint(): UNPORTED token-door/mirror mobs and enemy "
		"spawn (VaultLevel + Wave 33A vault mobs); terrain painted only");
}

bool VaultTokensRoom::canPlaceItem(const Point& p, Level& l) const {
	return Room::canPlaceItem(p, l) &&
	       l.map[static_cast<size_t>(l.pointToCell(p))] != Terrain::EMPTY_SP;
}

bool VaultTokensRoom::canPlaceCharacter(const Point& p, Level& l) const {
	// No random placement in the inner area.
	return Room::canPlaceCharacter(p, l) &&
	       l.map[static_cast<size_t>(l.pointToCell(p))] != Terrain::EMPTY_SP;
}

const char* VaultTokensRoom::javaClassName() const { return JAVA_CLASS_NAME; }

namespace {

const bool kRegisteredVaultTokensRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultTokensRoom",
	VaultTokensRoom);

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
