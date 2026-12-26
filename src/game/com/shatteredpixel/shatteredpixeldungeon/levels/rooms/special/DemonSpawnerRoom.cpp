// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.DemonSpawnerRoom
// (SPN v4.0.3). See DemonSpawnerRoom.h for the scope and representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/DemonSpawnerRoom.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DemonSpawner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/noosa/Tilemap.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

using spd::game::com::watabou::utils::Point;

using painters::Painter;

namespace {

const char* const kDemonSpawnerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DemonSpawner";

// Java dereferences entrance() directly (a null Door is an NPE there, and an
// empty connection map is a NoSuchElementException before that).
spd::Ref<Room::Door> entranceOrThrow(const SpecialRoom& room,
                                    const char* where) {
	const spd::Ref<Room::Door> door = room.entrance();
	if (door == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: no entrance Door connected (SpecialRoom::entrance)", where);
	}
	return door;
}

// Java indexes int[] unchecked and throws ArrayIndexOutOfBoundsException;
// std::vector would be undefined behaviour.
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

void javaSet(std::vector<int32_t>& a, int32_t i, int32_t value,
             const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
}

}  // namespace

// ---------------------------------------------------------------------------
// The room
// ---------------------------------------------------------------------------

// Java: @Override public void paint(Level level) (:37-60)
void DemonSpawnerRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	const Point c = center();
	const int cx = c.x;
	const int cy = c.y;

	// Java: door.set(Door.Type.UNLOCKED); //cannot be hidden randomly under
	// any circumstance
	entranceOrThrow(*this, "DemonSpawnerRoom::paint")
		->set(Door::Type::UNLOCKED);

	// Java: DemonSpawner spawner = new DemonSpawner();
	const spd::Ref<actors::mobs::DemonSpawner> spawner =
		spd::makeRef<actors::mobs::DemonSpawner>();
	spawner->pos = cx + cy * level.width();
	Statistics::spawnersAlive++;
	spawner->spawnRecorded = true;
	// level.mobs is HashSet<Ref<Mob>>; the Ref converts to its base.
	level.mobs.add(spawner);

	// Java: CustomFloor vis = new CustomFloor();
	const spd::Ref<CustomFloor> vis = spd::makeRef<CustomFloor>();
	vis->setRect(left + 1, top + 1, width() - 2, height() - 2);
	level.customTiles.add(vis);
}

// Java: @Override public boolean connect(Room room) (:62-67)
bool DemonSpawnerRoom::connect(Room& room) {
	// cannot connect to entrance, otherwise works normally
	if (room.isExit()) {
		return false;
	}
	return Room::connect(room);
}

// Java: @Override public boolean canPlaceTrap(Point p) (:69-72)
bool DemonSpawnerRoom::canPlaceTrap(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canPlaceWater(Point p) (:74-77)
bool DemonSpawnerRoom::canPlaceWater(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canPlaceGrass(Point p) (:79-82)
bool DemonSpawnerRoom::canPlaceGrass(const Point& p) const {
	(void)p;
	return false;
}

bool DemonSpawnerRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

const char* DemonSpawnerRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// ---------------------------------------------------------------------------
// CustomFloor (:84-123)
// ---------------------------------------------------------------------------

// Java's instance initializer (:86-88): texture = Assets.Environment.HALLS_SP.
DemonSpawnerRoom::CustomFloor::CustomFloor() {
	textureAsset = shatteredpixeldungeon::Assets::Environment::HALLS_SP;
	// Java: texture = Assets.Environment.HALLS_SP.
	texture = watabou::noosa::Texture::get(
	    shatteredpixeldungeon::Assets::Environment::HALLS_SP);
}

// Java: @Override public Tilemap create() (:90-121). SHADOW of the
// non-virtual CustomTilemap::create (see the header note); the qualified call
// is Java's super.create().
spd::Ref<spd::game::com::watabou::noosa::Tilemap> DemonSpawnerRoom::CustomFloor::create() {
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> v =
		CustomTilemap::create();

	if (!Dungeon::level) {
		// Java: Dungeon.level.width() on null -> NPE.
		spd::throwJavaException(
			"NullPointerException",
			"DemonSpawnerRoom$CustomFloor::create: Dungeon.level is null");
	}
	Level& level = *Dungeon::level;

	int cell = tileX + tileY * level.width();
	const std::vector<int32_t>& map = level.map;
	std::vector<int32_t> data(
		static_cast<size_t>(tileW) * static_cast<size_t>(tileH), 0);

	for (int i = 0; i < static_cast<int>(data.size()); i++) {
		if (i % tileW == 0) {
			cell = tileX + (tileY + i / tileW) * level.width();
		}

		const spd::Ref<actors::mobs::Mob> mob = level.findMob(cell);
		// Java: Dungeon.level.findMob(cell) instanceof DemonSpawner.
		// DemonSpawner has no subclasses, so the exact class name is the
		// same answer as instanceof.
		if (mob != nullptr &&
		    std::strcmp(mob->javaClassName(), kDemonSpawnerName) == 0) {
			javaSet(data, i - 1, 5 + 4 * 8, "CustomFloor::create");
			javaSet(data, i, 6 + 4 * 8, "CustomFloor::create");
			javaSet(data, i + 1, 7 + 4 * 8, "CustomFloor::create");
			i++;
			cell++;
		} else if (javaGet(map, cell, "CustomFloor::create") ==
		           Terrain::EMPTY_DECO) {
			if (Statistics::amuletObtained) {
				javaSet(data, i, 31, "CustomFloor::create");
			} else {
				javaSet(data, i, 27, "CustomFloor::create");
			}
		} else {
			javaSet(data, i, 19, "CustomFloor::create");
		}

		cell++;
	}
	v->map(data, tileW);
	return v;
}

const char* DemonSpawnerRoom::CustomFloor::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	       "DemonSpawnerRoom$CustomFloor";
}

// The generated registry drops its unportedClass() stub for these names when
// these registrations exist (tools/gen_class_registry.py). The names are
// LITERALS on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"DemonSpawnerRoom",
	DemonSpawnerRoom);

const bool kRegisteredCustomFloor = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"DemonSpawnerRoom$CustomFloor",
	DemonSpawnerRoom::CustomFloor);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
