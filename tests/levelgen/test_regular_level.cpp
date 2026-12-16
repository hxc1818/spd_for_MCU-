// Stage test for the RegularLevel build pipeline.
//
// RegularLevel.initRooms() wires EntranceRoom, ExitRoom, ShopRoom,
// SpecialRoom and SecretRoom (the concrete special/secret rooms are ported).
// This test checks that wiring through a subclass that calls the
// real initRooms(), and separately drives the rest of the pipeline -- shuffle,
// builder retry loop, painter, door placement, room painting -- through a
// subclass that supplies a ported room list and the real LoopBuilder. The
// determinism check (same seed -> identical map, two runs) is the property
// that would catch an RNG-order regression here.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/LoopBuilder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ShopRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/generated_standard_rooms.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/BridgeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/ConnectionRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/PerimeterRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/RingBridgeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/RingTunnelRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/TunnelRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/WalkwayRoom.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace standard = rooms::standard;
namespace entrance_ = standard::entrance;
namespace exit_ = standard::exit;
namespace secret_ = rooms::secret;
namespace special_ = rooms::special;
namespace builders = levels::builders;
namespace painters = levels::painters;
namespace features = levels::features;
namespace watabou = spd::game::com::watabou::utils;

using RoomList = levels::RegularLevel::RoomList;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

// Stand-in for the unported EntranceRoom: same paint shape minus the guidebook
// pages (which need Document/Guidebook/Level::drop).
class EntranceLikeRoom : public standard::EmptyRoom {
public:
	bool isEntrance() const override { return true; }
	const char* javaClassName() const override {
		return "com.testlevelgen.EntranceLikeRoom";
	}
	void paint(levels::Level& level) override {
		painters::Painter::fill(level, *this, levels::Terrain::WALL);
		painters::Painter::fill(level, *this, 1, levels::Terrain::EMPTY);
		for (const auto& entry : connected.entries()) {
			entry.value->set(Door::Type::REGULAR);
		}
		const int entrance = level.pointToCell(random(2));
		painters::Painter::set(level, entrance, levels::Terrain::ENTRANCE);
		level.transitions.add(spd::makeRef<features::LevelTransition>(
			level, entrance,
			features::LevelTransition::Type::REGULAR_ENTRANCE));
	}
};

class StagePainter : public painters::RegularPainter {
protected:
	void decorate(levels::Level& level,
	              spd::ArrayList<rooms::Room*>& roomList) override {
		(void)level;
		(void)roomList;
	}
};

class StageLevel : public levels::RegularLevel {
public:
	RoomList roomsToInit;

	bool runBuild() {
		if (!build()) return false;
		// Level::create()'s post-build steps; needed for passable/openSpace.
		buildFlagMaps();
		cleanWalls();
		return true;
	}

	const char* javaClassName() const override {
		return "com.testlevelgen.StageLevel";
	}

protected:
	RoomList initRooms() override { return roomsToInit; }

	spd::Ref<builders::Builder> builder() override {
		spd::Ref<builders::LoopBuilder> b =
			spd::makeRef<builders::LoopBuilder>();
		b->setLoopShape(2, 0.40f, 0.10f);
		return b;
	}

	spd::Ref<painters::Painter> painter() override {
		return spd::makeRef<StagePainter>();
	}
};

// Registry names used by the initRooms() wiring test. The test clears the
// real factory table and registers stand-ins under real registry names so the
// special/secret queues resolve to rooms it controls (the same seam
// tests/levels/test_special_secret_rooms.cpp uses).
constexpr const char* kInitSpecialName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.GardenRoom";
constexpr const char* kInitSecretName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretGardenRoom";

class FakeInitSpecialRoom : public special_::SpecialRoom {
public:
	explicit FakeInitSpecialRoom(const char* name) : name_(name) {}
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override { return name_; }

private:
	const char* name_;
};

class FakeInitSecretRoom : public secret_::SecretRoom {
public:
	explicit FakeInitSecretRoom(const char* name) : name_(name) {}
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override { return name_; }

private:
	const char* name_;
};

// Calls the REAL RegularLevel::initRooms() with no standard rooms and one
// special room, so the base wiring (entrance, exit, special, secret) is what
// is under test.
class InitRoomsLevel : public levels::RegularLevel {
public:
	RoomList runInitRooms() { return initRooms(); }
	RoomRef entranceRoom() const { return roomEntrance; }
	RoomRef exitRoom() const { return roomExit; }
	const char* javaClassName() const override {
		return "com.testlevelgen.InitRoomsLevel";
	}

protected:
	int standardRooms(bool forceMax) override {
		(void)forceMax;
		return 0;
	}
	int specialRooms(bool forceMax) override {
		(void)forceMax;
		return 1;
	}
	spd::Ref<painters::Painter> painter() override {
		return spd::makeRef<StagePainter>();
	}
};

RoomList makeRooms() {
	// Constructed under the run's generator, exactly like Java's initRooms().
	RoomList list;
	list.add(spd::makeRef<EntranceLikeRoom>());
	list.add(spd::makeRef<exit_::ExitRoom>());
	for (int i = 0; i < 3; i++) {
		list.add(spd::makeRef<standard::EmptyRoom>());
	}
	return list;
}

uint32_t hashMap(const levels::Level& level) {
	uint32_t h = 2166136261u;
	for (int v : level.map) {
		h ^= static_cast<uint32_t>(v);
		h *= 16777619u;
	}
	h ^= static_cast<uint32_t>(level.width());
	h *= 16777619u;
	h ^= static_cast<uint32_t>(level.height());
	return h;
}

struct RunResult {
	bool built = false;
	uint32_t mapHash = 0;
	int roomCount = 0;
	int length = 0;
	int width = 0;
	int height = 0;
	int passable = 0;
	int transitions = 0;
	int entrance = 0;
	int exit = 0;
};

RunResult run(int64_t seed) {
	watabou::Random::resetGenerators();
	watabou::Random::pushGenerator(seed);
	spdn::Dungeon::depth = 1;

	StageLevel level;
	level.roomsToInit = makeRooms();

	RunResult result;
	result.built = level.runBuild();
	result.mapHash = hashMap(level);
	result.roomCount = level.rooms().size();
	result.length = level.length();
	result.width = level.width();
	result.height = level.height();
	for (size_t i = 0; i < level.passable.size(); i++) {
		if (level.passable[i]) result.passable++;
	}
	result.transitions = level.transitions.size();
	result.entrance = level.entrance();
	result.exit = level.exit();

	watabou::Random::popGenerator();
	return result;
}

// Drives the real RegularLevel::initRooms() and checks it creates the entrance,
// exit, a SpecialRoom and a SecretRoom. Depth 9 is the last floor of a region,
// so secretsForFloor() hands out the whole remaining region budget; setting the
// lab counter to the current region keeps LaboratoryRoom out of the special
// queue.
void testInitRoomsWiring() {
	const int32_t oldDepth = spdn::Dungeon::depth;
	const int oldLab = spdn::Dungeon::LimitedDrops::LAB_ROOM.count;
	spdn::Dungeon::depth = 9;
	spdn::Dungeon::LimitedDrops::LAB_ROOM.count = 2;

	special_::SpecialRoom::clearRoomFactoriesForTest();
	check(special_::SpecialRoom::registerRoomFactory(
	          kInitSpecialName, []() -> special_::SpecialRoom* {
		          return new FakeInitSpecialRoom(kInitSpecialName);
	          }),
	      "special factory registered");
	check(special_::SpecialRoom::registerRoomFactory(
	          kInitSecretName, []() -> special_::SpecialRoom* {
		          return new FakeInitSecretRoom(kInitSecretName);
	          }),
	      "secret factory registered");

	watabou::Random::resetGenerators();
	watabou::Random::pushGenerator(0x5EED);

	secret_::SecretRoom::initForRun();  // seeds the per-region secret budget
	secret_::SecretRoom::runSecrets.clear();
	secret_::SecretRoom::runSecrets.add(spd::findClass(kInitSecretName));
	special_::SpecialRoom::runSpecials.clear();
	special_::SpecialRoom::runSpecials.add(spd::findClass(kInitSpecialName));

	InitRoomsLevel level;
	const RoomList list = level.runInitRooms();

	int specials = 0;
	int secrets = 0;
	for (const auto& r : list) {
		if (r->isInstanceOf(secret_::SecretRoom::JAVA_CLASS_NAME)) {
			secrets++;
		} else if (r->isInstanceOf(special_::SpecialRoom::JAVA_CLASS_NAME)) {
			specials++;
		}
	}

	check(level.entranceRoom() != nullptr, "initRooms sets roomEntrance");
	check(level.entranceRoom()->isInstanceOf(
	          entrance_::EntranceRoom::JAVA_CLASS_NAME),
	      "roomEntrance is an EntranceRoom");
	check(level.exitRoom() != nullptr, "initRooms sets roomExit");
	check(specials >= 1, "initRooms creates a SpecialRoom");
	check(secrets >= 1, "initRooms creates a SecretRoom");
	check(list.size() >= 4,
	      "initRooms returns entrance, exit, special and secret");

	// On a shop floor (6/11/16) initRooms adds exactly one ShopRoom. Depth 6
	// keeps the same region as depth 9; the secret budget may be exhausted by
	// the run above, so only the shop is asserted here.
	spdn::Dungeon::depth = 6;
	InitRoomsLevel shopLevel;
	const RoomList shopList = shopLevel.runInitRooms();
	int shops = 0;
	for (const auto& r : shopList) {
		if (r->isInstanceOf(special_::ShopRoom::JAVA_CLASS_NAME)) shops++;
	}
	check(shops == 1, "initRooms creates one ShopRoom on a shop floor");

	watabou::Random::popGenerator();

	special_::SpecialRoom::clearRoomFactoriesForTest();
	spdn::Dungeon::depth = oldDepth;
	spdn::Dungeon::LimitedDrops::LAB_ROOM.count = oldLab;
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see.
	(void)spd::registeredClassCount();

	// Force the connection-room registration TUs into the link: the builder
	// selects them by registry name at runtime, which the static-library
	// linker cannot see (same reason test_connection_rooms constructs them).
	{
		rooms::connection::TunnelRoom a;
		rooms::connection::BridgeRoom b;
		rooms::connection::PerimeterRoom c;
		rooms::connection::WalkwayRoom d;
		rooms::connection::RingTunnelRoom e;
		rooms::connection::RingBridgeRoom f;
		(void)a; (void)b; (void)c; (void)d; (void)e; (void)f;
	}

	testInitRoomsWiring();

	const RunResult a = run(0x5EED);
	const RunResult b = run(0x5EED);
	const RunResult c = run(0x1234);

	check(a.built, "seed 0x5EED builds");
	check(a.length > 0, "level has a size");
	check(a.passable > 0, "level has passable cells");
	check(a.transitions >= 2, "entrance and exit transitions exist");
	check(a.entrance != 0, "entrance cell is set");
	check(a.exit != 0, "exit cell is set");
	check(a.roomCount > 0, "rooms were kept");

	check(a.mapHash == b.mapHash, "same seed -> identical map");
	check(a.roomCount == b.roomCount, "same seed -> identical room count");
	check(a.length == b.length, "same seed -> identical size");
	// Not a hard guarantee, but a different seed producing the same map would
	// mean the seed is not reaching the builder at all.
	check(a.mapHash != c.mapHash, "different seed -> different map");

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf(
		"regular level stage test: %d checks passed "
		"(seed 0x5EED: %dx%d, %d rooms, %d passable, hash %08x)\n",
		g_checks, a.width, a.height, a.roomCount, a.passable, a.mapHash);
	return 0;
}
