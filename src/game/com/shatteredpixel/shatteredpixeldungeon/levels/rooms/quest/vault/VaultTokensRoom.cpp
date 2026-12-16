// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultTokensRoom
// (SPN v4.0.3). See VaultTokensRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultTokensRoom.h"

#include <cstdint>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/VaultTokenDoor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/custom/Carpet.h"
#include "game/com/watabou/noosa/Tilemap.h"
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

namespace {

// Dungeon.level for Java's direct dereference.
Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes level.map unchecked and throws
// ArrayIndexOutOfBoundsException; std::vector would be undefined behaviour.
int32_t mapAt(const Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: map[%d], length %d", where, cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

void javaSet(std::vector<int>& a, int i, int value, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
}

}  // namespace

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

	// Java: Carpet carpet = new Carpet(); carpet.setRect(c.x-1, c.y-1, 3, 3);
	//       carpet.overrideTile(0, 0, Carpet.CITY_PEDESTAL_TL);
	//       carpet.overrideTile(2, 0, Carpet.CITY_PEDESTAL_TR);
	//       level.customTiles.add(carpet);
	spd::Ref<tiles::custom::Carpet> carpet =
		spd::makeRef<tiles::custom::Carpet>();
	carpet->setRect(c.x - 1, c.y - 1, 3, 3);
	carpet->overrideTile(0, 0, tiles::custom::Carpet::CITY_PEDESTAL_TL);
	carpet->overrideTile(2, 0, tiles::custom::Carpet::CITY_PEDESTAL_TR);
	level.customTiles.add(carpet);

	Painter::set(level, c.x, c.y + 3, Terrain::LOCKED_DOOR);

	// Java: VaultTokenDoor door = new VaultTokenDoor();
	//       door.pos = c.x + (c.y+3)*level.width(); level.mobs.add(door);
	spd::Ref<actors::mobs::npcs::VaultTokenDoor> door =
		spd::makeRef<actors::mobs::npcs::VaultTokenDoor>();
	door->pos = c.x + (c.y + 3) * level.width();
	level.mobs.add(door);

	// Java: TokenDoorFloor doorFloor = new TokenDoorFloor();
	//       doorFloor.pos(door.pos, level); level.customTiles.add(doorFloor);
	spd::Ref<TokenDoorFloor> doorFloor = spd::makeRef<TokenDoorFloor>();
	doorFloor->pos(door->pos, level);
	level.customTiles.add(doorFloor);

	// UNPORTED: the mirror NPC.
	//   VaultMirror mirror = new VaultMirror();
	//   mirror.createReward(Dungeon.hero.heroClass);
	//   mirror.pos = c.x + (c.y-1)*level.width(); level.mobs.add(mirror);
	// VaultMirror is ported, but createReward() reaches the loud stubs for
	// the hero's reward item (Armor.Glyph.random / Weapon.enchant) and needs a
	// live Dungeon.hero, so the block is left unwired.

	// Java: if (Random.Int(2) == 0) { drop(createEquipment(3), ...);
	//                                       drop(createConsumabe(3), ...); }
	//                                 else { the two swapped }
	// Level::drop is a loud stub and `level` is only a Level& here (Java casts
	// it to VaultLevel for the loot API; the port has no downcast seam). The
	// draw is kept so the RNG stream stays aligned with Java.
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
		"VaultTokensRoom::paint(): UNPORTED mirror/enemy spawn (VaultLevel "
		"downcast + guarded reward stubs); terrain and token door painted");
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

// ---------------------------------------------------------------------------
// TokenDoorFloor (:210-242)
// ---------------------------------------------------------------------------

// Java's instance initializer (:212-215):
//   texture = Assets.Environment.CITY_QUEST; tileW = tileH = 1;
VaultTokensRoom::TokenDoorFloor::TokenDoorFloor() {
	// TODO(Assets): Assets.Environment.CITY_QUEST is not ported, so `texture`
	// stays null; CustomTilemap::create() then refuses loudly.
	tileW = 1;
	tileH = 1;
}

// Java: @Override public Tilemap create() (:217-224)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
VaultTokensRoom::TokenDoorFloor::create() {
	// Java: Tilemap v = super.create();
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
		CustomTilemap::create();
	// Java: int[] data = new int[1]; updateCell(0, data); v.map(data, tileW);
	std::vector<int> data(1);
	updateCell(0, data);
	if (v != nullptr) {
		v->map(data, tileW);
	}
	return v;
}

// Java: @Override protected boolean updateCell(int cell, int[] data)
// (:226-235)
bool VaultTokensRoom::TokenDoorFloor::updateCell(int cell,
                                                 std::vector<int>& data) {
	Level& level = levelOrThrow("TokenDoorFloor::updateCell");
	cell = tileX + tileY * level.width();
	if (mapAt(level, cell, "TokenDoorFloor::updateCell") != Terrain::DOOR) {
		javaSet(data, 0, 16 * 9 + 1, "TokenDoorFloor::updateCell");
	} else {
		javaSet(data, 0, 16 * 9, "TokenDoorFloor::updateCell");
	}
	return true;
}

// Java: @Override protected void updateAll(int[] data) (:237-240)
void VaultTokensRoom::TokenDoorFloor::updateAll(std::vector<int>& data) {
	updateCell(0, data);
}

const char* VaultTokensRoom::TokenDoorFloor::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	       "VaultTokensRoom$TokenDoorFloor";
}

namespace {

const bool kRegisteredVaultTokensRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultTokensRoom",
	VaultTokensRoom);

const bool kRegisteredTokenDoorFloor = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
	"VaultTokensRoom$TokenDoorFloor",
	VaultTokensRoom::TokenDoorFloor);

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
