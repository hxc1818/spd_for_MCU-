// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.LastShopLevel (SPN v4.0.3).
// See LastShopLevel.h for what is ported and what is guarded.
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/LastShopLevel.h"

#include <cstddef>
#include <cstdint>
#include <vector>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/LineBuilder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/CityPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

namespace {

namespace entrance_ = rooms::standard::entrance;
namespace exit_ = rooms::standard::exit;

// Java indexes boolean[] directly; the port refuses loudly out of bounds.
bool boolAt(const spd::game::com::watabou::utils::BoolArray& a, int i) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "LastShopLevel: boolean index %d, length %d",
		                        i, static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// Messages.get(CityLevel.class, key): the class chain Java would walk on a
// miss (CityLevel -> RegularLevel -> Level -> Object), as MessageClass links.
const messages::MessageClass* cityLevelMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.Level", &kObjectClass};
	static const messages::MessageClass kRegularLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel",
		&kLevelClass};
	static const messages::MessageClass kCityLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.CityLevel",
		&kRegularLevelClass};
	return &kCityLevelClass;
}

}  // namespace

// Java: the instance initializer (:48-51)
LastShopLevel::LastShopLevel() {
	color1 = 0x4b6636;
	color2 = 0xf2f2f2;
}

const char* LastShopLevel::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.LastShopLevel";
}

// Java: @Override public String tilesTex() (:53-56)
const char* LastShopLevel::tilesTex() const {
	return Assets::Environment::TILES_CITY;
}

// Java: @Override public String waterTex() (:58-61)
const char* LastShopLevel::waterTex() const {
	return Assets::Environment::WATER_CITY;
}

// Java: @Override protected boolean build() (:63-78)
bool LastShopLevel::build() {
	feeling = Feeling::CHASM;
	if (RegularLevel::build()) {
		for (int i = 0; i < length(); i++) {
			if (map[static_cast<size_t>(i)] == Terrain::SECRET_DOOR) {
				map[static_cast<size_t>(i)] = Terrain::DOOR;
			}
		}
		return true;
	}
	return false;
}

// Java: @Override protected ArrayList<Room> initRooms() (:80-89)
LastShopLevel::RoomList LastShopLevel::initRooms() {
	// NAME DEVIATION: Java's local is `rooms`, which would shadow the
	// inherited rooms() method in C++.
	RoomList roomList;

	// Java: rooms.add(roomEntrance = new EntranceRoom());
	roomEntrance = spd::makeRef<entrance_::EntranceRoom>();
	roomList.add(roomEntrance);

	// unported: Java adds `new ImpShopRoom()`. ImpShopRoom is not ported; the
	// room's only map effect is its shop paint, whose stock and keeper are
	// unported too. The list is Java's minus that room (see the header).

	// Java: rooms.add(roomExit = new ExitRoom());
	roomExit = spd::makeRef<exit_::ExitRoom>();
	roomList.add(roomExit);

	return roomList;
}

// Java: @Override protected Builder builder() (:91-97)
spd::Ref<builders::Builder> LastShopLevel::builder() {
	spd::Ref<builders::LineBuilder> b = spd::makeRef<builders::LineBuilder>();
	b->setPathVariance(0.0f);
	b->setPathLength(1.0f, std::vector<float>{1.0f});
	b->setTunnelLength(std::vector<float>{0.0f, 0.0f, 1.0f},
	                  std::vector<float>{1.0f});
	return b;
}

// Java: @Override protected Painter painter() (:99-104)
spd::Ref<painters::Painter> LastShopLevel::painter() {
	spd::Ref<painters::CityPainter> p =
		spd::makeRef<painters::CityPainter>();
	p->setWater(0.10f, 4);
	p->setGrass(0.10f, 3);
	return p;
}

// Java: @Override public Mob createMob() (:106-109) -- null. C++ SHADOW.
spd::Ref<actors::mobs::Mob> LastShopLevel::createMob() {
	return nullptr;
}

// Java: @Override protected void createMobs() (:111-113) -- empty.
void LastShopLevel::createMobs() {}

// Java: public Actor addRespawner() (:115-117) -- null. C++ SHADOW.
spd::Ref<actors::Actor> LastShopLevel::addRespawner() {
	return nullptr;
}

// Java: @Override protected void createItems() (:119-133)
void LastShopLevel::createItems() {
	Random::pushGenerator(Random::Long());
	// unported: Bones.get() and the bones-item drop loop (Bones, Heap item
	// placement, Item sprites and the roomEntrance random cell). With no bones
	// Java's loop body is skipped; the generator push/pop is the representable
	// part and keeps the RNG stream exact for the null-bones case.
	Random::popGenerator();
}

// Java: @Override public int randomRespawnCell(Char ch) (:135-152)
int LastShopLevel::randomRespawnCell(actors::Char* ch) {
	std::vector<int32_t> candidates;

	if (roomEntrance == nullptr) {
		// Java dereferences the null room here.
		spd::throwJavaException(
			"NullPointerException",
			"LastShopLevel::randomRespawnCell(): roomEntrance is null");
	}

	for (const Point& p : roomEntrance->getPoints()) {
		const int cell = pointToCell(p);
		if (boolAt(passable, cell) && actors::Actor::findChar(cell) == nullptr &&
		    (!actors::Char::hasProp(ch, actors::Char::Property::LARGE) ||
		     boolAt(openSpace, cell))) {
			candidates.push_back(cell);
		}
	}

	if (candidates.empty()) {
		return -1;
	}
	return *Random::element(candidates);
}

// Java: @Override public String tileName(int tile) (:154-167)
spd::String LastShopLevel::tileName(int tile) {
	switch (tile) {
	case Terrain::WATER:
		return messages::Messages::get(cityLevelMessageClass(), "water_name");
	case Terrain::HIGH_GRASS:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "high_grass_name");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "region_deco_name");
	default:
		return Level::tileName(tile);
	}
}

// Java: @Override public String tileDesc(int tile) (:169-191)
spd::String LastShopLevel::tileDesc(int tile) {
	switch (tile) {
	case Terrain::ENTRANCE:
	case Terrain::ENTRANCE_SP:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "entrance_desc");
	case Terrain::EXIT:
		return messages::Messages::get(cityLevelMessageClass(), "exit_desc");
	case Terrain::WALL_DECO:
	case Terrain::EMPTY_DECO:
		return messages::Messages::get(cityLevelMessageClass(), "deco_desc");
	case Terrain::STATUE:
	case Terrain::STATUE_SP:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "statue_desc");
	case Terrain::BOOKSHELF:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "bookshelf_desc");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(cityLevelMessageClass(),
		                               "region_deco_desc");
	default:
		return Level::tileDesc(tile);
	}
}

// addVisuals()/addWallVisuals() (:193-205) are not ported: VFX need the noosa
// layer and Level has no `visuals` Group yet (Level.h lists it as unported).

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through a constant): tools/gen_class_registry.py
// recognises registrations by their string literal.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.LastShopLevel",
	LastShopLevel);

}  // namespace

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
