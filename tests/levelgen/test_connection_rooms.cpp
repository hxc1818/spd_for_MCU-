// Java-golden test for the connection-room family table.
//
// tests/levelgen/connection_golden.txt is dumped by the REAL upstream
// ConnectionRoom.createRoom() running on the real com.watabou.utils.Random
// (tests/levelgen/java/GenConnectionGolden.java). This test replays the same
// depths/seeds and compares the selected class and a probe Long() after each
// draw.
//
// It also constructs one of each concrete connection room, which both checks
// the class identity chains and forces their registration translation units
// into the link (a static library would otherwise prune them and createRoom()
// would abort on a "missing" class that is merely unlinked).
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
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
namespace connection = spdn::levels::rooms::connection;
namespace watabou = spd::game::com::watabou::utils;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

}  // namespace

int main() {
	// Force the six registration TUs into the link and check their identity.
	{
		connection::TunnelRoom a;
		connection::BridgeRoom b;
		connection::PerimeterRoom c;
		connection::WalkwayRoom d;
		connection::RingTunnelRoom e;
		connection::RingBridgeRoom f;
		connection::ConnectionRoom* all[] = {&a, &b, &c, &d, &e, &f};
		for (connection::ConnectionRoom* r : all) {
			check(spd::findClass(r->javaClassName()) != nullptr,
			      std::string("registered: ") + r->javaClassName());
			check(r->isInstanceOf(connection::ConnectionRoom::JAVA_CLASS_NAME),
			      std::string("is ConnectionRoom: ") + r->javaClassName());
		}
		check(b.isInstanceOf(a.JAVA_CLASS_NAME),
		      "BridgeRoom is a TunnelRoom");
		check(d.isInstanceOf(c.JAVA_CLASS_NAME),
		      "WalkwayRoom is a PerimeterRoom");
		check(f.isInstanceOf(e.JAVA_CLASS_NAME),
		      "RingBridgeRoom is a RingTunnelRoom");
	}

	std::ifstream in(SPD_SOURCE_DIR "/tests/levelgen/connection_golden.txt");
	if (!in) {
		std::fprintf(stderr, "FAIL: cannot open connection golden\n");
		return 1;
	}

	int currentDepth = -1;
	std::string line;
	while (std::getline(in, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.empty() || line[0] == '#') continue;
		std::istringstream ss(line);
		std::string tag;
		int depth = 0;
		int i = 0;
		std::string className;
		int64_t probe = 0;
		ss >> tag >> depth >> i >> className >> probe;
		if (tag != "CONN") {
			std::fprintf(stderr, "FAIL: bad golden line %s\n", line.c_str());
			++g_failures;
			continue;
		}
		if (depth != currentDepth) {
			currentDepth = depth;
			watabou::Random::resetGenerators();
			watabou::Random::pushGenerator(static_cast<int64_t>(0x5EED) + depth);
			spdn::Dungeon::depth = depth;
		}
		const spd::Ref<connection::ConnectionRoom> room =
			connection::ConnectionRoom::createRoom();
		check(std::string(room->javaClassName()) == className,
		      "depth " + std::to_string(depth) + " draw " + std::to_string(i) +
		          " class (got " + room->javaClassName() + ")");
		check(watabou::Random::Long() == probe,
		      "depth " + std::to_string(depth) + " draw " + std::to_string(i) +
		          " probe");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("connection rooms golden: %d checks passed\n", g_checks);
	return 0;
}
