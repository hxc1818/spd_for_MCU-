// Stage test for the RegularLevel build pipeline.
//
// A full Java map golden is not possible yet: RegularLevel.initRooms() starts
// with EntranceRoom.createEntrance() and then needs ShopRoom/SpecialRoom/
// SecretRoom, none of which are ported. This test therefore drives the part
// that IS complete -- shuffle, builder retry loop, painter, door placement,
// room painting -- through a test subclass that supplies a ported room list
// and the real LoopBuilder. The determinism check (same seed -> identical map,
// two runs) is the property that would catch an RNG-order regression here.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/LoopBuilder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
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
namespace exit_ = standard::exit;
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

}  // namespace

int main() {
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
