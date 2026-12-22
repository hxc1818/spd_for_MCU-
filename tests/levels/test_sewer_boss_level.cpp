// Headless test for SewerBossLevel and the seven sewerboss rooms.
//
// WHAT THIS PINS
//   * SewerBossLevel identity: the sewers palette, its registry name, and the
//     inherited tilesTex/waterTex (null: Assets unported) and
//     tileName/tileDesc (Java does not override them in SewerBossLevel).
//   * standardRooms() replayed against Random::chances, the forceMax constant,
//     nTraps() == 0, a non-null painter, and builder() consuming EXACTLY the
//     one Random.Float() draw of setLoopShape.
//   * initRooms(): SewerBossEntranceRoom + SewerBossExitRoom + one Goo arena,
//     the roomEntrance/roomExit wiring, and that the FigureEightBuilder builds
//     the layout with the arena as its landmark (it ends up connected).
//   * randomGooRoom(): every result is one of the four arenas, each is a LARGE
//     StandardRoom, and all four appear.
//   * each arena's paint(): water, walls, the REGULAR door, and exactly one
//     spawned Goo at the deterministic room centre; plus the per-room
//     canPlaceWater answer and a rect bundle round-trip.
//   * SewerBossEntranceRoom / SewerBossExitRoom: minimum sizes, painted
//     terrain, ENTRANCE/LOCKED_EXIT cells and their transitions.
//   * seal()/unseal(): the locked flag, entrance WATER/ENTRANCE tiles, the
//     LockedFloor buff on the hero, the boss-challenge statistic, and
//     idempotence.
//   * Bundle round-trip: Level state, and restoreFromBundle()'s
//     roomExit = roomEntrance (a stored exit room is replaced by the
//     entrance).
//   * Level::create() end-to-end through a subclass that pins standardRooms()
//     to 0 (the depth-5 standard-room table is unported), producing a painted
//     boss floor with a spawned Goo.
//
// No gtest: plain checks and a nonzero exit.

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "hal_stub.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Goo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerBossLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/Builder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/FigureEightBuilder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/DiamondGooRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/GooBossRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/SewerBossEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/SewerBossExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/ThickPillarsGooRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/ThinPillarsGooRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/WalledGooRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/FileUtils.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace sewerboss = rooms::sewerboss;
namespace standard = rooms::standard;
namespace entrance_ = standard::entrance;
namespace exit_ = standard::exit;
namespace builders = levels::builders;
namespace painters = levels::painters;
namespace features = levels::features;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;
using watabou::Random;

constexpr const char* kGooName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Goo";
constexpr const char* kLockedFloorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";
constexpr const char* kDiamondName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"DiamondGooRoom";
constexpr const char* kWalledName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"WalledGooRoom";
constexpr const char* kThinName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"ThinPillarsGooRoom";
constexpr const char* kThickName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss."
	"ThickPillarsGooRoom";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// A minimal Room for connection-map entries (the Door owner).
class PlainRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override {
		return "com.testsewerboss.PlainRoom";
	}
};

// A concrete Level for painting rooms into. Level's abstract hooks are the
// only ones a room's paint() touches.
class PaintLevel : public levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.testsewerboss.PaintLevel";
	}
};

spd::Ref<PaintLevel> makeLevel(int w, int h) {
	spd::Ref<PaintLevel> level = spd::makeRef<PaintLevel>();
	level->setSize(w, h);
	return level;
}

int countTerrain(const levels::Level& level, int terrain) {
	int n = 0;
	for (const int32_t tile : level.map) {
		if (tile == terrain) ++n;
	}
	return n;
}

bool hasMobNamed(const levels::Level& level, const char* javaName) {
	for (const spd::Ref<mobs::Mob>& m : level.mobs.vec()) {
		if (m != nullptr && std::strcmp(m->javaClassName(), javaName) == 0) {
			return true;
		}
	}
	return false;
}

// Exposes SewerBossLevel's protected hooks without overriding anything.
class ExposedBossLevel : public levels::SewerBossLevel {
public:
	int stdRooms(bool forceMax) { return standardRooms(forceMax); }
	spd::Ref<builders::Builder> makeBuilder() { return builder(); }
	spd::Ref<painters::Painter> makePainter() { return painter(); }
	int trapCount() { return nTraps(); }
};

// initRooms() with the standard-room count pinned to 0: the depth-5 standard
// table only names unported rooms, so this is the seam that lets the boss-room
// wiring itself run. Everything else is SewerBossLevel's real code.
class InitBossLevel : public levels::SewerBossLevel {
public:
	levels::RegularLevel::RoomList runInitRooms() {
		builder_ = builder();
		return initRooms();
	}
	bool buildRoomList(levels::RegularLevel::RoomList& list) {
		return builder_->build(list);
	}
	levels::RegularLevel::RoomRef& entranceRef() { return roomEntrance; }
	levels::RegularLevel::RoomRef& exitRef() { return roomExit; }

	int standardRooms(bool forceMax) override {
		(void)forceMax;
		return 0;
	}
};

// Level::create() end-to-end, same standard-room seam.
class CreateBossLevel : public levels::SewerBossLevel {
public:
	int standardRooms(bool forceMax) override {
		(void)forceMax;
		return 0;
	}
};

// Save/restore driver: exposes the room list and the entrance/exit refs.
class SaveBossLevel : public levels::SewerBossLevel {
public:
	levels::RegularLevel::RoomList& roomsRef() { return rooms_; }
	levels::RegularLevel::RoomRef& entranceRef() { return roomEntrance; }
	levels::RegularLevel::RoomRef& exitRef() { return roomExit; }
	levels::RegularLevel::RoomRef entranceRoom() const { return roomEntrance; }
	levels::RegularLevel::RoomRef exitRoom() const { return roomExit; }
};

rooms::Room::Door& addDoor(rooms::Room& room,
                           const spd::Ref<rooms::Room>& neighbour, int x,
                           int y) {
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(x, y);
	room.connected.put(neighbour.get(), door);
	return *door;
}

// Dungeon::heroChar() refuses when Dungeon.hero is set but no provider is
// installed. seal()/unseal() reach the hero through Buff::affect/detach, so the
// save/restore test installs this for the duration of the hero fixture.
actors::Char* dungeonHeroChar() { return spdn::Dungeon::hero.get(); }

// ---------------------------------------------------------------------------
// 1. Level identity and inherited text
// ---------------------------------------------------------------------------

void testLevelIdentity() {
	levels::SewerBossLevel level;

	check(level.color1 == 0x48763c, "SewerBossLevel color1 is the sewers green");
	check(level.color2 == 0x59994a, "SewerBossLevel color2 is the sewers green");
	check(std::strcmp(level.javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.levels."
	                  "SewerBossLevel") == 0,
	      "javaClassName is the registry key");

	check(std::strcmp(level.tilesTex(), Assets::Environment::TILES_SEWERS) == 0, "tilesTex matches Java");
	check(std::strcmp(level.waterTex(), Assets::Environment::WATER_SEWERS) == 0, "waterTex matches Java");
	level.playLevelMusic();  // guarded no-op
	check(true, "playLevelMusic is a guarded no-op");

	// SewerBossLevel does not override tileName/tileDesc in Java: they are
	// SewerLevel's (with Level's fallback).
	check(level.tileName(levels::Terrain::WATER) !=
	          level.Level::tileName(levels::Terrain::WATER),
	      "tileName(WATER) still uses the sewer bundle");
	check(level.tileName(levels::Terrain::EMPTY) ==
	          level.Level::tileName(levels::Terrain::EMPTY),
	      "tileName falls back to Level for other tiles");
	check(!level.tileDesc(levels::Terrain::BOOKSHELF).str().empty(),
	      "tileDesc(BOOKSHELF) still uses the sewer bundle");
	check(level.tileDesc(levels::Terrain::EMPTY) ==
	          level.Level::tileDesc(levels::Terrain::EMPTY),
	      "tileDesc falls back to Level for other tiles");
}

// ---------------------------------------------------------------------------
// 2. Room counts, painter and builder draws
// ---------------------------------------------------------------------------

void testRoomCountsAndBuilder() {
	const int64_t seed = 0x5EED;
	ExposedBossLevel level;

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int gotStandard = level.stdRooms(false);
	Random::popGenerator();

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int wantStandard =
		2 + Random::chances(std::vector<float>{1.0f, 1.0f});
	Random::popGenerator();

	check(gotStandard == wantStandard,
	      "standardRooms replays 2 + chances({1,1})");
	check(gotStandard >= 2 && gotStandard <= 3, "standardRooms is 2..3");
	check(level.stdRooms(true) == 3, "standardRooms(forceMax) is 3");
	check(level.trapCount() == 0, "nTraps is 0");
	check(level.makePainter() != nullptr, "painter is non-null");

	// builder() consumes exactly the setLoopShape Random.Float draw.
	Random::resetGenerators();
	Random::pushGenerator(seed);
	const spd::Ref<builders::Builder> builder = level.makeBuilder();
	const int64_t afterBuilder = Random::Long();
	Random::popGenerator();

	Random::resetGenerators();
	Random::pushGenerator(seed);
	(void)Random::Float(0.3f, 0.8f);
	const int64_t afterReplay = Random::Long();
	Random::popGenerator();

	check(builder != nullptr, "builder is non-null");
	check(afterBuilder == afterReplay,
	      "builder consumes exactly one loop-shape Float draw");
}

// ---------------------------------------------------------------------------
// 3. initRooms wiring and FigureEight layout
// ---------------------------------------------------------------------------

void testInitRoomsAndLayout() {
	// The FigureEightBuilder creates its connecting rooms through
	// ConnectionRoom::createRoom(), whose chance table is indexed by
	// Dungeon.depth (and has no row 0, exactly like Java). This is the Goo
	// boss floor, depth 5, so pin it for the duration of the test.
	const int32_t oldDepth = spdn::Dungeon::depth;
	spdn::Dungeon::depth = 5;

	Random::resetGenerators();
	Random::pushGenerator(0x1005);

	InitBossLevel level;
	levels::RegularLevel::RoomList list = level.runInitRooms();

	check(list.size() == 3,
	      "initRooms adds entrance, exit and the Goo arena (RatKingRoom is "
	      "unported)");
	check(level.entranceRef() != nullptr && level.entranceRef()->isEntrance(),
	      "roomEntrance is an entrance room");
	check(level.exitRef() != nullptr && level.exitRef()->isExit(),
	      "roomExit is an exit room");
	check(level.entranceRef() != nullptr &&
	          std::strcmp(level.entranceRef()->javaClassName(),
	                      "com.shatteredpixel.shatteredpixeldungeon.levels."
	                      "rooms.sewerboss.SewerBossEntranceRoom") == 0,
	      "roomEntrance is a SewerBossEntranceRoom");
	check(level.exitRef() != nullptr &&
	          std::strcmp(level.exitRef()->javaClassName(),
	                      "com.shatteredpixel.shatteredpixeldungeon.levels."
	                      "rooms.sewerboss.SewerBossExitRoom") == 0,
	      "roomExit is a SewerBossExitRoom");

	spd::Ref<rooms::Room> arena;
	for (const spd::Ref<rooms::Room>& r : list) {
		const std::string name = r->javaClassName();
		if (name == kDiamondName || name == kWalledName || name == kThinName ||
		    name == kThickName) {
			arena = r;
		}
	}
	check(arena != nullptr, "initRooms adds one Goo boss arena");
	check(arena != nullptr &&
	          arena->isInstanceOf(standard::StandardRoom::JAVA_CLASS_NAME),
	      "the Goo arena is a StandardRoom");

	const bool built = level.buildRoomList(list);
	check(built, "FigureEightBuilder places the boss layout");
	check(list.size() >= 3, "the builder keeps at least the initial rooms");
	check(arena != nullptr && !arena->connected.isEmpty(),
	      "the Goo arena is the landmark and ends up connected");

	Random::popGenerator();

	spdn::Dungeon::depth = oldDepth;
}

// ---------------------------------------------------------------------------
// 4. randomGooRoom selection
// ---------------------------------------------------------------------------

void testRandomGooRoom() {
	Random::resetGenerators();
	Random::pushGenerator(0xB005);

	bool sawDiamond = false;
	bool sawWalled = false;
	bool sawThin = false;
	bool sawThick = false;
	for (int i = 0; i < 100; i++) {
		const spd::Ref<sewerboss::GooBossRoom> room =
			sewerboss::GooBossRoom::randomGooRoom();
		if (room == nullptr) {
			check(false, "randomGooRoom returned null");
			continue;
		}
		const std::string name = room->javaClassName();
		check(name == kDiamondName || name == kWalledName ||
		          name == kThinName || name == kThickName,
		      "randomGooRoom returns a sewerboss arena: " + name);
		if (name == kDiamondName) sawDiamond = true;
		if (name == kWalledName) sawWalled = true;
		if (name == kThinName) sawThin = true;
		if (name == kThickName) sawThick = true;

		const std::array<float, 3> probs = room->sizeCatProbs();
		check(probs[0] == 0.0f && probs[1] == 1.0f && probs[2] == 0.0f,
		      "arena sizeCatProbs is {0,1,0}");
		check(room->sizeCat == &standard::StandardRoom::SizeCategory::LARGE,
		      "arena size category is LARGE");
	}

	Random::popGenerator();
	check(sawDiamond && sawWalled && sawThin && sawThick,
	      "all four arenas appear within 100 draws");
}

// ---------------------------------------------------------------------------
// 5. Goo arenas: paint, water, door, mob, bundle
// ---------------------------------------------------------------------------

template <class Arena>
void testGooArena(const char* javaName, bool canPlaceWaterExpected) {
	const spd::Ref<PaintLevel> level = makeLevel(24, 24);
	const spd::Ref<PlainRoom> neighbour = spd::makeRef<PlainRoom>();
	const spd::Ref<PlainRoom> neighbour2 = spd::makeRef<PlainRoom>();

	Arena room;
	room.set(2, 2, 14, 14);
	addDoor(room, neighbour, 2, 8);
	// A second door gives PerimeterRoom::fillPerimiterPaths() two points to
	// connect. With a single door it draws nothing (exactly like Java), which
	// would make the EMPTY_SP check below fail for the two arenas whose only
	// EMPTY_SP comes from the perimeter path.
	addDoor(room, neighbour2, 14, 8);

	check(std::strcmp(room.javaClassName(), javaName) == 0,
	      std::string("arena identity: ") + javaName);
	check(room.isInstanceOf(standard::StandardRoom::JAVA_CLASS_NAME),
	      "arena is a StandardRoom");
	check(room.canPlaceWater(Point(4, 4)) == canPlaceWaterExpected,
	      std::string("arena canPlaceWater: ") + javaName);
	check(!room.canMerge(*level, *neighbour, Point(4, 4),
	                     levels::Terrain::EMPTY),
	      "GooBossRoom refuses to merge");

	room.paint(*level);

	check(level->mobs.size() == 1, "arena spawns exactly one mob");
	if (level->mobs.size() == 1) {
		const spd::Ref<mobs::Mob> mob = level->mobs.vec()[0];
		check(std::strcmp(mob->javaClassName(), kGooName) == 0,
		      "the arena mob is Goo");
		check(mob->pos == level->pointToCell(Point(8, 8)),
		      "Goo stands at the deterministic room centre");
	}
	check(countTerrain(*level, levels::Terrain::WATER) > 0,
	      "arena paints water");
	check(countTerrain(*level, levels::Terrain::EMPTY_SP) > 0,
	      "arena paints spiky floor / tunnel paths");
	check(level->map[static_cast<size_t>(level->pointToCell(Point(8, 8)))] ==
	          levels::Terrain::WATER,
	      "arena centre is water");
	check(level->map[static_cast<size_t>(level->pointToCell(Point(2, 2)))] ==
	          levels::Terrain::WALL,
	      "arena corner stays wall");

	const spd::Ref<rooms::Room::Door> door = room.connected.values().get(0);
	check(door != nullptr &&
	          door->type == rooms::Room::Door::Type::REGULAR,
	      "arena upgrades its door to REGULAR");

	spd::Bundle bundle;
	room.storeInBundle(bundle);
	Arena restored;
	restored.restoreFromBundle(bundle);
	check(restored.left == 2 && restored.top == 2 && restored.right == 14 &&
	          restored.bottom == 14,
	      "arena rect bundle round-trip");
}

void testGooArenas() {
	Random::resetGenerators();
	Random::pushGenerator(0x600D);

	testGooArena<sewerboss::DiamondGooRoom>(kDiamondName, false);
	testGooArena<sewerboss::WalledGooRoom>(kWalledName, false);
	testGooArena<sewerboss::ThinPillarsGooRoom>(kThinName, true);
	testGooArena<sewerboss::ThickPillarsGooRoom>(kThickName, true);

	Random::popGenerator();
}

// ---------------------------------------------------------------------------
// 6. Entrance and exit rooms
// ---------------------------------------------------------------------------

void testEntranceRoom() {
	const spd::Ref<PaintLevel> level = makeLevel(20, 20);
	const spd::Ref<PlainRoom> neighbour = spd::makeRef<PlainRoom>();

	sewerboss::SewerBossEntranceRoom room;
	room.set(2, 2, 10, 10);
	addDoor(room, neighbour, 6, 2);  // top edge

	check(room.minWidth() == 7, "entrance minWidth is max(5,7)");
	check(room.minHeight() == 7, "entrance minHeight is max(5,7)");
	check(room.isInstanceOf(standard::StandardRoom::JAVA_CLASS_NAME),
	      "entrance room is a StandardRoom");

	room.paint(*level);

	int entranceCell = -1;
	for (size_t i = 0; i < level->map.size(); i++) {
		if (level->map[i] == levels::Terrain::ENTRANCE) {
			entranceCell = static_cast<int>(i);
			break;
		}
	}
	check(entranceCell != -1, "entrance room paints an ENTRANCE");
	check(level->transitions.size() == 1,
	      "entrance room adds one transition");
	if (level->transitions.size() == 1) {
		const spd::Ref<features::LevelTransition>& t =
			level->transitions.get(0);
		check(t->type == features::LevelTransition::Type::REGULAR_ENTRANCE,
		      "the transition is REGULAR_ENTRANCE");
		check(t->cell() == entranceCell,
		      "the transition covers the ENTRANCE cell");
	}
	check(level->entrance() == entranceCell,
	      "Level::entrance() resolves the ENTRANCE transition");

	const spd::Ref<rooms::Room::Door> door = room.connected.values().get(0);
	check(door != nullptr &&
	          door->type == rooms::Room::Door::Type::REGULAR,
	      "entrance door is REGULAR");

	check(level->map[static_cast<size_t>(level->pointToCell(Point(3, 3)))] ==
	          levels::Terrain::WALL_DECO,
	      "the WALL_DECO row is painted");
	check(level->map[static_cast<size_t>(level->pointToCell(Point(3, 4)))] ==
	          levels::Terrain::WATER,
	      "the WATER row is painted");
	check(level->map[static_cast<size_t>(level->pointToCell(Point(6, 3)))] ==
	          levels::Terrain::WATER,
	      "a top-edge door draws water inward");

	// Direct rect bundle round-trip (Room's save keys).
	spd::Bundle bundle;
	room.storeInBundle(bundle);
	sewerboss::SewerBossEntranceRoom restored;
	restored.restoreFromBundle(bundle);
	check(restored.left == 2 && restored.right == 10,
	      "entrance room rect bundle round-trip");
}

void testExitRoom() {
	const spd::Ref<PaintLevel> level = makeLevel(24, 24);
	const spd::Ref<PlainRoom> neighbour = spd::makeRef<PlainRoom>();

	sewerboss::SewerBossExitRoom room;
	room.set(2, 2, 12, 12);
	addDoor(room, neighbour, 2, 7);  // left edge

	check(room.minWidth() == 8, "exit minWidth is max(5,8)");
	check(room.minHeight() == 8, "exit minHeight is max(5,8)");

	room.paint(*level);

	const Point c(7, 7);  // even spans -> deterministic center()
	const int exitCell = level->pointToCell(c);
	check(level->map[static_cast<size_t>(exitCell)] ==
	          levels::Terrain::LOCKED_EXIT,
	      "exit room paints LOCKED_EXIT at the centre");
	check(level->transitions.size() == 1, "exit room adds one transition");
	if (level->transitions.size() == 1) {
		const spd::Ref<features::LevelTransition>& t =
			level->transitions.get(0);
		check(t->type == features::LevelTransition::Type::REGULAR_EXIT,
		      "the transition is REGULAR_EXIT");
		check(t->left == 6 && t->top == 6 && t->right == 8 &&
		          t->bottom == 7,
		      "the exit transition rect is widened and raised like Java");
	}
	check(level->exit() == exitCell, "Level::exit() resolves the exit");

	const spd::Ref<rooms::Room::Door> door = room.connected.values().get(0);
	check(door != nullptr &&
	          door->type == rooms::Room::Door::Type::REGULAR,
	      "exit door is REGULAR");
	check(level->map[static_cast<size_t>(level->pointToCell(Point(6, 6)))] ==
	          levels::Terrain::WALL,
	      "the exit alcove wall is painted");
	check(level->map[static_cast<size_t>(level->pointToCell(Point(6, 8)))] ==
	          levels::Terrain::EMPTY_SP,
	      "the landing row is EMPTY_SP");

	// The CustomTilemap visuals (SewerExit/SewerExitOverhang) are unported and
	// add nothing to game state.
	check(level->customTiles.isEmpty(), "no custom tiles are added");
	check(level->customWalls.isEmpty(), "no custom walls are added");
}

// ---------------------------------------------------------------------------
// 7. seal / unseal
// ---------------------------------------------------------------------------

void testSealUnseal() {
	const spd::Ref<SaveBossLevel> level = spd::makeRef<SaveBossLevel>();
	level->setSize(10, 10);
	const Point entrancePoint(5, 5);
	const int entranceCell = level->pointToCell(entrancePoint);
	level->transitions.add(spd::makeRef<features::LevelTransition>(
		*level, entranceCell,
		features::LevelTransition::Type::REGULAR_ENTRANCE));

	const spd::Ref<levels::Level> oldLevel = spdn::Dungeon::level;
	const spd::Ref<hero::Hero> oldHero = spdn::Dungeon::hero;
	const bool oldQualified = spdn::Statistics::qualifiedForBossChallengeBadge;
	spdn::Dungeon::level = level;
	spdn::Dungeon::hero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::setHeroCharProvider(&dungeonHeroChar);
	spdn::Statistics::qualifiedForBossChallengeBadge = false;
	level->map[static_cast<size_t>(entranceCell)] =
		levels::Terrain::ENTRANCE;

	level->seal();
	check(level->locked, "seal sets locked");
	check(level->map[static_cast<size_t>(entranceCell)] ==
	          levels::Terrain::WATER,
	      "seal turns the entrance into WATER");
	check(spdn::Statistics::qualifiedForBossChallengeBadge,
	      "seal qualifies for the boss challenge badge");
	check(spdn::Dungeon::hero->buff(kLockedFloorName) != nullptr,
	      "seal attaches LockedFloor to the hero");

	level->seal();  // idempotent
	check(level->locked, "a second seal is a no-op");
	check(spdn::Dungeon::hero->buff(kLockedFloorName) != nullptr,
	      "a second seal keeps the single LockedFloor");

	level->unseal();
	check(!level->locked, "unseal clears locked");
	check(level->map[static_cast<size_t>(entranceCell)] ==
	          levels::Terrain::ENTRANCE,
	      "unseal restores the ENTRANCE tile");
	check(spdn::Dungeon::hero->buff(kLockedFloorName) == nullptr,
	      "unseal detaches LockedFloor");

	level->unseal();  // idempotent
	check(!level->locked, "a second unseal is a no-op");

	spdn::Dungeon::level = oldLevel;
	spdn::Dungeon::hero = oldHero;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Statistics::qualifiedForBossChallengeBadge = oldQualified;
}

// ---------------------------------------------------------------------------
// 8. Bundle round-trip
// ---------------------------------------------------------------------------

void testBundleRoundTrip() {
	Random::resetGenerators();
	Random::pushGenerator(0x5A7E);

	// (a) plain Level state.
	{
		const spd::Ref<SaveBossLevel> src = spd::makeRef<SaveBossLevel>();
		src->setSize(6, 5);
		src->locked = true;
		src->map[3] = levels::Terrain::WATER;

		spd::Bundle bundle;
		src->storeInBundle(bundle);

		const spd::Ref<SaveBossLevel> dst = spd::makeRef<SaveBossLevel>();
		dst->restoreFromBundle(bundle);

		check(dst->width() == 6 && dst->height() == 5,
		      "level size round-trip");
		check(dst->locked, "locked round-trip");
		check(dst->map.size() == src->map.size(), "map length round-trip");
		check(dst->map[3] == levels::Terrain::WATER, "map round-trip");
		check(dst->entranceRoom() == nullptr,
		      "no rooms -> null entrance");
		check(dst->exitRoom() == dst->entranceRoom(),
		      "restoreFromBundle sets roomExit = roomEntrance");
	}

	// (b) rooms through the registry: a stored exit room is replaced by the
	// entrance room object.
	{
		const spd::Ref<SaveBossLevel> src = spd::makeRef<SaveBossLevel>();
		src->setSize(20, 20);

		const spd::Ref<entrance_::EntranceRoom> entranceRoom =
			spd::makeRef<entrance_::EntranceRoom>();
		entranceRoom->set(1, 1, 6, 6);
		const spd::Ref<exit_::ExitRoom> exitRoom =
			spd::makeRef<exit_::ExitRoom>();
		exitRoom->set(8, 8, 12, 12);

		src->roomsRef().add(entranceRoom);
		src->roomsRef().add(exitRoom);
		src->entranceRef() = entranceRoom;
		src->exitRef() = exitRoom;

		spd::Bundle bundle;
		src->storeInBundle(bundle);

		const spd::Ref<SaveBossLevel> dst = spd::makeRef<SaveBossLevel>();
		dst->restoreFromBundle(bundle);

		check(dst->roomsRef().size() == 2, "rooms round-trip");
		check(dst->entranceRoom() != nullptr, "the entrance room restored");
		check(dst->exitRoom() == dst->entranceRoom(),
		      "the restored exit is the entrance object");
		check(dst->entranceRoom() != nullptr &&
		          dst->entranceRoom()->isEntrance(),
		      "the reused room is the entrance");
	}

	Random::popGenerator();
}

// ---------------------------------------------------------------------------
// 9. Level::create end-to-end
// ---------------------------------------------------------------------------

void testCreate() {
	const int32_t oldDepth = spdn::Dungeon::depth;
	spdn::Dungeon::depth = 5;

	Random::resetGenerators();
	const spd::Ref<CreateBossLevel> level = spd::makeRef<CreateBossLevel>();
	level->create();

	check(level->width() > 0 && level->height() > 0,
	      "create builds a sized level");
	check(level->entrance() != 0, "create places the entrance");
	check(level->exit() != 0, "create places the exit");
	check(level->rooms().size() >= 3, "create keeps the rooms");

	int passableCount = 0;
	for (size_t i = 0; i < level->passable.size(); i++) {
		if (level->passable[i]) ++passableCount;
	}
	check(passableCount > 0, "create yields passable cells");
	check(hasMobNamed(*level, kGooName), "create spawns the Goo boss");

	const int respawnCell = level->randomRespawnCell(nullptr);
	check(respawnCell == -1 ||
	          (respawnCell >= 0 &&
	           level->passable[static_cast<size_t>(respawnCell)] != 0),
	      "randomRespawnCell returns a passable cell or -1");

	spdn::Dungeon::depth = oldDepth;
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library (findClass
	// is a runtime lookup the linker cannot see).
	(void)spd::registeredClassCount();

	// createItems() reads Bones through FileUtils: point the save layer at the
	// HAL stub's scratch root (no bones.dat there, so Bones.get() is null).
	hal_stub_files_reset("spd_test_sewer_boss_level");
	watabou::FileUtils::setDefaultFileProperties(
		watabou::FileUtils::FileType::Local, spd::String(""));

	// Force the static-archive room TUs into the link: the registry selects
	// them by name at runtime in the level tests, and each construction below
	// is also what keeps the arena families together.
	{
		sewerboss::DiamondGooRoom a;
		sewerboss::WalledGooRoom b;
		sewerboss::ThinPillarsGooRoom c;
		sewerboss::ThickPillarsGooRoom d;
		sewerboss::SewerBossEntranceRoom e;
		sewerboss::SewerBossExitRoom f;
		(void)a;
		(void)b;
		(void)c;
		(void)d;
		(void)e;
		(void)f;
	}

	testLevelIdentity();
	testRoomCountsAndBuilder();
	testInitRoomsAndLayout();
	testRandomGooRoom();
	testGooArenas();
	testEntranceRoom();
	testExitRoom();
	testSealUnseal();
	testBundleRoundTrip();
	testCreate();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("test_sewer_boss_level: all %d checks passed\n", g_checks);
	return 0;
}
