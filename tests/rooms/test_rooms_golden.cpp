// Java-golden test for the Room/StandardRoom/ExitRoom pilot.
//
// The golden (tests/rooms/room_golden.txt) is dumped by the REAL upstream
// Room/StandardRoom/ExitRoom Java code with a fixed RNG seed -- see
// tests/rooms/java/GenRoomGolden.java and gen_room_golden.py. This test
// replays the exact same construction/paint sequence on the C++ port and
// compares every line, so a divergence in inclusive room size, geometry,
// random-cell draw order or painting shows up as a numbered diff.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "TestLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace standard = rooms::standard;
namespace exit_ = standard::exit;
namespace features = levels::features;
namespace watabou = spd::game::com::watabou::utils;

// Minimal concrete Room for the intersect / set-copy checks (the Java golden
// uses the same shape). Constructing it draws no RNG.
class PlainRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override { return "com.testrooms.PlainRoom"; }
};

std::string optionalTypeName(
	const std::optional<features::LevelTransition::Type>& type) {
	if (!type.has_value()) return "null";
	return features::LevelTransition::TYPE_NAMES
		[static_cast<size_t>(*type)];
}

std::vector<std::string> readGolden(const char* path) {
	std::ifstream in(path);
	if (!in) {
		std::fprintf(stderr, "FAIL: cannot open golden %s\n", path);
		std::exit(1);
	}
	std::vector<std::string> lines;
	std::string line;
	while (std::getline(in, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.empty() || line[0] == '#') continue;
		lines.push_back(line);
	}
	return lines;
}

}  // namespace

int main() {
	const std::vector<std::string> want =
		readGolden(SPD_SOURCE_DIR "/tests/rooms/room_golden.txt");

	std::vector<std::string> got;
	std::ostringstream os;

	// Same fixed seed as the Java generator.
	const int64_t seed = 0x5EED;
	watabou::Random::pushGenerator(seed);
	os << "SEED " << seed << "\n";
	{
		exit_::ExitRoom room;

		os << "SIZE_CAT " << room.sizeCat->name << "\n";
		os << "FORCED " << (room.forceSize(7, 6) ? 1 : 0) << "\n";
		os << "RECT " << room.left << " " << room.top << " " << room.right
		   << " " << room.bottom << "\n";
		os << "WIDTH " << room.width() << "\n";
		os << "HEIGHT " << room.height() << "\n";

		const int probe[][2] = {{1, 2}, {2, 3}, {4, 4}, {7, 6}, {8, 7},
		                        {8, 4}, {2, 7}, {9, 9}, {0, 0}, {6, 5}};
		for (const auto& p : probe) {
			const watabou::Point pt(p[0], p[1]);
			os << "INSIDE " << p[0] << " " << p[1] << " "
			   << (room.inside(pt) ? 1 : 0) << "\n";
		}

		PlainRoom other;
		other.set(5, 4, 10, 9);
		const watabou::Rect inter = room.intersect(other);
		os << "INTERSECT " << inter.left << " " << inter.top << " "
		   << inter.right << " " << inter.bottom << "\n";

		PlainRoom copySource;
		copySource.set(11, 12, 14, 16);
		PlainRoom copy;
		copy.set(copySource);
		os << "SETCOPY " << copy.left << " " << copy.top << " " << copy.right
		   << " " << copy.bottom << "\n";

		// Connection logic: no RNG involved.
		PlainRoom na;
		na.set(0, 0, 4, 4);
		PlainRoom nb;
		nb.set(4, 0, 8, 4);
		os << "ADDNEIGHBOUR " << (na.addNeigbour(nb) ? 1 : 0) << "\n";
		os << "CANCONNECT " << (na.canConnect(nb) ? 1 : 0) << "\n";
		os << "CONNECT " << (na.connect(nb) ? 1 : 0) << "\n";
		os << "CURCONN " << na.curConnections(rooms::Room::ALL) << " "
		   << na.curConnections(rooms::Room::RIGHT) << " "
		   << na.curConnections(rooms::Room::LEFT) << " "
		   << na.curConnections(rooms::Room::TOP) << " "
		   << na.curConnections(rooms::Room::BOTTOM) << "\n";
		os << "REMCONN " << na.remConnections(rooms::Room::ALL) << " "
		   << na.remConnections(rooms::Room::RIGHT) << " "
		   << na.remConnections(rooms::Room::LEFT) << "\n";
		const spd::Ref<rooms::Room::Door> nd =
			spd::makeRef<rooms::Room::Door>(4, 2);
		na.connected.put(&nb, nd);
		nb.connected.put(&na, nd);
		spd::ArrayList<watabou::Node*> edges;
		na.edges(edges);
		os << "EDGES " << edges.size() << "\n";
		nd->set(rooms::Room::Door::Type::REGULAR);
		edges.clear();
		na.edges(edges);
		os << "EDGES " << edges.size() << "\n";
		nd->set(rooms::Room::Door::Type::LOCKED);
		edges.clear();
		na.edges(edges);
		os << "EDGES " << edges.size() << "\n";
		os << "DOORTYPE "
		   << rooms::Room::Door::TYPE_NAMES[static_cast<size_t>(nd->type)]
		   << "\n";
		na.clearConnections();
		os << "CLEARED " << na.neigbours.size() << " " << na.connected.size()
		   << " " << nb.neigbours.size() << " " << nb.connected.size() << "\n";

		for (int i = 0; i < 5; i++) {
			const watabou::Point p = room.random();
			os << "RANDOM " << p.x << " " << p.y << "\n";
		}
		for (int i = 0; i < 5; i++) {
			const watabou::Point p = room.random(2);
			os << "RANDOM2 " << p.x << " " << p.y << "\n";
		}
		const watabou::Point c = room.center();
		os << "CENTER " << c.x << " " << c.y << "\n";

		testrooms::TestLevel level;
		level.makeLevel(20, 20);  // WALL-filled, like Level.setSize

		spdn::Dungeon::depth = 1;
		spdn::Dungeon::branch = 0;
		room.paint(level);

		for (int i = 0; i < level.length(); i++) {
			os << "CELL " << i << " " << level.map[static_cast<size_t>(i)]
			   << "\n";
		}

		const spd::Ref<features::LevelTransition> t = level.transitions.get(0);
		os << "TRANSITION " << t->centerCell << " "
		   << optionalTypeName(t->type) << " " << t->destDepth << " "
		   << t->destBranch << " " << optionalTypeName(t->destType) << "\n";
		os << "EXIT " << level.exit() << "\n";

		const watabou::Point ep = level.cellToPoint(t->centerCell);
		os << "CANPLACE " << ep.x << " " << ep.y << " "
		   << (room.canPlaceCharacter(ep, level) ? 1 : 0) << "\n";
		const watabou::Point ip(2, 2);
		os << "CANPLACE " << ip.x << " " << ip.y << " "
		   << (room.canPlaceCharacter(ip, level) ? 1 : 0) << "\n";
		const watabou::Point wp(0, 0);
		os << "CANPLACE " << wp.x << " " << wp.y << " "
		   << (room.canPlaceCharacter(wp, level) ? 1 : 0) << "\n";
	}
	watabou::Random::popGenerator();

	std::istringstream in(os.str());
	std::string line;
	while (std::getline(in, line)) got.push_back(line);

	int failures = 0;
	const size_t n = want.size() > got.size() ? want.size() : got.size();
	for (size_t i = 0; i < n; i++) {
		const std::string w = i < want.size() ? want[i] : std::string("<missing>");
		const std::string g = i < got.size() ? got[i] : std::string("<missing>");
		if (w != g) {
			std::fprintf(stderr, "FAIL line %d:\n  java: %s\n  c++ : %s\n",
			             static_cast<int>(i + 1), w.c_str(), g.c_str());
			failures++;
		}
	}

	if (failures == 0) {
		std::printf("PASS: %d golden lines match\n", static_cast<int>(n));
		return 0;
	}
	std::fprintf(stderr, "FAIL: %d golden line(s) differ\n", failures);
	return 1;
}
