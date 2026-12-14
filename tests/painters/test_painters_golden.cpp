// Java-golden test for the level-painter port.
//
// The golden (tests/painters/painter_golden.txt) is dumped by the REAL
// upstream Java painters with a fresh fixed RNG seed per scenario -- see
// tests/painters/java/GenPainterGolden.java and gen_painter_golden.py. This
// test replays the exact same room construction/connection/paint sequence on
// the C++ port and compares every line, so a divergence in room shifting, door
// placement, hidden-door decisions, patch painting, merge seams or RNG draw
// order shows up as a numbered diff.
//
// The POST line is the draw-order tripwire: after paint() the generator stack
// is balanced again, so the next four Int and two Float draws must match Java
// even if the painted map happens to agree.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "TestLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/CavesPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/CityPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/HallsPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/MiningLevelPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/PrisonPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/SewerPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CirclePitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/generated_standard_rooms.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace standard = rooms::standard;
namespace exit_ = standard::exit;
namespace painters = levels::painters;
namespace watabou = spd::game::com::watabou::utils;

// Concrete painter for Java's paint(level, null) path; decorate does nothing.
class PlainPainter : public painters::RegularPainter {
protected:
	void decorate(levels::Level& level,
	              spd::ArrayList<rooms::Room*>& rooms) override {
		(void)level;
		(void)rooms;
	}
};

// Owns the rooms of one scenario and keeps the Java list order.
struct RoomSet {
	std::vector<std::unique_ptr<rooms::Room>> owned;
	spd::ArrayList<rooms::Room*> list;

	template <class T>
	T& make() {
		std::unique_ptr<T> p = std::make_unique<T>();
		T& ref = *p;
		owned.push_back(std::move(p));
		list.add(&ref);
		return ref;
	}
};

void connect(rooms::Room& a, rooms::Room& b) {
	if (!a.connect(b)) {
		std::fprintf(stderr, "setup: connect failed\n");
		std::exit(1);
	}
}

void neighbour(rooms::Room& a, rooms::Room& b) {
	if (!a.addNeigbour(b)) {
		std::fprintf(stderr, "setup: addNeigbour failed\n");
		std::exit(1);
	}
}

const char* sizeCatName(rooms::Room& r) {
	if (r.isInstanceOf(standard::StandardRoom::JAVA_CLASS_NAME)) {
		return static_cast<standard::StandardRoom&>(r).sizeCat->name;
	}
	return "none";
}

int indexOf(RoomSet& rooms, rooms::Room* r) {
	for (int i = 0; i < rooms.list.size(); i++) {
		if (rooms.list.get(i) == r) return i;
	}
	return -1;
}

void dump(std::ostringstream& os, const char* name, levels::Level& level,
          RoomSet& set) {
	os << "SCENARIO " << name << "\n";
	os << "DEPTH " << spdn::Dungeon::depth << "\n";
	os << "FEELING "
	   << levels::Level::FEELING_NAMES[static_cast<size_t>(level.feeling)]
	   << "\n";
	os << "WIDTH " << level.width() << "\n";
	os << "HEIGHT " << level.height() << "\n";

	os << "ROOMS " << set.list.size() << "\n";
	for (int i = 0; i < set.list.size(); i++) {
		rooms::Room& r = *set.list.get(i);
		os << "ROOM " << i << " " << r.left << " " << r.top << " " << r.right
		   << " " << r.bottom << " " << sizeCatName(r) << "\n";
	}

	int doorCount = 0;
	for (rooms::Room* r : set.list) doorCount += r->connected.size();
	os << "DOORS " << doorCount << "\n";
	for (int i = 0; i < set.list.size(); i++) {
		rooms::Room& r = *set.list.get(i);
		for (rooms::Room* n : r.connected.keySet()) {
			const spd::Ref<rooms::Room::Door> d = r.connected.get(n);
			os << "DOOR " << i << " " << indexOf(set, n) << " ";
			if (d == nullptr) {
				os << "null";
			} else {
				os << d->x << " " << d->y << " "
				   << rooms::Room::Door::TYPE_NAMES[
						  static_cast<size_t>(d->type)];
			}
			os << "\n";
		}
	}

	for (int y = 0; y < level.height(); y++) {
		os << "MAP " << y;
		for (int x = 0; x < level.width(); x++) {
			os << " " << level.map[static_cast<size_t>(x + y * level.width())];
		}
		os << "\n";
	}

	os << "POST";
	for (int i = 0; i < 4; i++) {
		os << " " << watabou::Random::Int(1000);
	}
	for (int i = 0; i < 2; i++) {
		const float f = watabou::Random::Float();
		int32_t bits = 0;
		std::memcpy(&bits, &f, sizeof bits);
		os << " " << bits;
	}
	os << "\n";
}

// ---- scenarios: each mirrors one method of GenPainterGolden.java exactly ---

void sewer(std::ostringstream& os) {
	watabou::Random::pushGenerator(0x5EED);
	{
		RoomSet s;
		standard::EmptyRoom& r0 = s.make<standard::EmptyRoom>();
		r0.set(2, 3, 13, 10);
		standard::CircleWallRoom& r1 = s.make<standard::CircleWallRoom>();
		r1.set(13, 3, 22, 11);
		standard::SkullsRoom& r2 = s.make<standard::SkullsRoom>();
		r2.set(13, 11, 21, 19);
		exit_::ExitRoom& r3 = s.make<exit_::ExitRoom>();
		r3.set(4, 11, 13, 19);
		standard::CirclePitRoom& r4 = s.make<standard::CirclePitRoom>();
		r4.set(22, 3, 31, 12);

		connect(r0, r1);
		connect(r1, r2);
		connect(r2, r3);
		connect(r1, r4);

		spdn::Dungeon::depth = 4;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::seed = 0x5EED;

		painters::SewerPainter p;
		p.setWater(0.35f, 3).setGrass(0.25f, 2);

		testpainters::TestLevel level;
		p.paint(level, s.list);
		dump(os, "Sewer", level, s);
	}
	watabou::Random::popGenerator();
}

void prison(std::ostringstream& os) {
	watabou::Random::pushGenerator(0x5EEE1);
	{
		RoomSet s;
		standard::EmptyRoom& r0 = s.make<standard::EmptyRoom>();
		r0.set(3, 4, 12, 12);
		standard::CirclePitRoom& r1 = s.make<standard::CirclePitRoom>();
		r1.set(12, 4, 21, 13);
		standard::SkullsRoom& r2 = s.make<standard::SkullsRoom>();
		r2.set(12, 13, 20, 20);
		standard::EmptyRoom& r3 = s.make<standard::EmptyRoom>();
		r3.set(4, 12, 12, 20);

		connect(r0, r1);
		connect(r1, r2);
		connect(r2, r3);
		neighbour(r0, r3);

		spdn::Dungeon::depth = 8;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::seed = 0x5EEE1;

		testpainters::TestLevel level;
		level.feeling = levels::Level::Feeling::CHASM;
		painters::PrisonPainter p;
		p.paint(level, s.list);
		dump(os, "Prison", level, s);
	}
	watabou::Random::popGenerator();
}

void caves(std::ostringstream& os) {
	watabou::Random::pushGenerator(0x5EEE2);
	{
		RoomSet s;
		standard::EmptyRoom& r0 = s.make<standard::EmptyRoom>();
		r0.set(3, 4, 14, 12);
		standard::EmptyRoom& r1 = s.make<standard::EmptyRoom>();
		r1.set(14, 4, 24, 12);
		standard::SkullsRoom& r2 = s.make<standard::SkullsRoom>();
		r2.set(14, 12, 23, 20);
		standard::CirclePitRoom& r3 = s.make<standard::CirclePitRoom>();
		r3.set(4, 12, 14, 21);
		standard::EmptyRoom& r4 = s.make<standard::EmptyRoom>();
		r4.set(24, 4, 31, 12);

		connect(r0, r1);
		connect(r1, r2);
		connect(r2, r3);
		connect(r1, r4);
		neighbour(r0, r3);

		spdn::Dungeon::depth = 10;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::seed = 0x5EEE2;

		testpainters::TestLevel level;
		painters::CavesPainter p;
		p.paint(level, s.list);
		dump(os, "Caves", level, s);
	}
	watabou::Random::popGenerator();
}

void city(std::ostringstream& os) {
	watabou::Random::pushGenerator(0x5EEE3);
	{
		RoomSet s;
		standard::EmptyRoom& r0 = s.make<standard::EmptyRoom>();
		r0.set(3, 4, 14, 11);
		standard::CircleWallRoom& r1 = s.make<standard::CircleWallRoom>();
		r1.set(14, 4, 24, 12);
		standard::SkullsRoom& r2 = s.make<standard::SkullsRoom>();
		r2.set(14, 12, 23, 20);

		connect(r0, r1);
		connect(r1, r2);

		spdn::Dungeon::depth = 14;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::seed = 0x5EEE3;

		testpainters::TestLevel level;
		painters::CityPainter p;
		p.paint(level, s.list);
		dump(os, "City", level, s);
	}
	watabou::Random::popGenerator();
}

void cityDeep(std::ostringstream& os) {
	watabou::Random::pushGenerator(0x5EEE4);
	{
		RoomSet s;
		standard::EmptyRoom& r0 = s.make<standard::EmptyRoom>();
		r0.set(5, 5, 12, 12);

		spdn::Dungeon::depth = 25;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::seed = 0x5EEE4;

		testpainters::TestLevel level;
		painters::CityPainter p;
		p.paint(level, s.list);
		dump(os, "CityDeep", level, s);
	}
	watabou::Random::popGenerator();
}

void halls(std::ostringstream& os) {
	watabou::Random::pushGenerator(0x5EEE5);
	{
		RoomSet s;
		standard::EmptyRoom& r0 = s.make<standard::EmptyRoom>();
		r0.set(3, 4, 14, 12);
		standard::CircleWallRoom& r1 = s.make<standard::CircleWallRoom>();
		r1.set(14, 4, 23, 12);
		standard::SkullsRoom& r2 = s.make<standard::SkullsRoom>();
		r2.set(14, 12, 22, 20);
		standard::CirclePitRoom& r3 = s.make<standard::CirclePitRoom>();
		r3.set(4, 12, 14, 21);

		connect(r0, r1);
		connect(r1, r2);
		connect(r2, r3);
		neighbour(r0, r3);

		spdn::Dungeon::depth = 16;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::seed = 0x5EEE5;

		testpainters::TestLevel level;
		painters::HallsPainter p;
		p.paint(level, s.list);
		dump(os, "Halls", level, s);
	}
	watabou::Random::popGenerator();
}

void mining(std::ostringstream& os) {
	watabou::Random::pushGenerator(0x5EEE6);
	{
		RoomSet s;
		standard::EmptyRoom& r0 = s.make<standard::EmptyRoom>();
		r0.set(3, 4, 14, 11);
		standard::EmptyRoom& r1 = s.make<standard::EmptyRoom>();
		r1.set(14, 4, 24, 12);
		standard::CircleWallRoom& r2 = s.make<standard::CircleWallRoom>();
		r2.set(14, 12, 23, 20);
		standard::EmptyRoom& r3 = s.make<standard::EmptyRoom>();
		r3.set(4, 12, 14, 21);

		connect(r0, r1);
		connect(r1, r2);
		connect(r2, r3);

		spdn::Dungeon::depth = 17;
		spdn::Dungeon::branch = 1;
		spdn::Dungeon::seed = 0x5EEE6;

		painters::MiningLevelPainter p;
		p.setGold(60);

		testpainters::TestLevel level;
		p.paint(level, s.list);
		dump(os, "Mining", level, s);
	}
	watabou::Random::popGenerator();
}

void sewerSecrets(std::ostringstream& os) {
	watabou::Random::pushGenerator(0x5EEE8);
	{
		RoomSet s;
		standard::EmptyRoom& r0 = s.make<standard::EmptyRoom>();
		r0.set(2, 3, 13, 10);
		standard::CircleWallRoom& r1 = s.make<standard::CircleWallRoom>();
		r1.set(13, 3, 22, 11);
		standard::SkullsRoom& r2 = s.make<standard::SkullsRoom>();
		r2.set(13, 11, 21, 19);
		standard::EmptyRoom& r3 = s.make<standard::EmptyRoom>();
		r3.set(2, 11, 13, 19);

		connect(r0, r1);
		connect(r1, r2);
		connect(r2, r3);

		spdn::Dungeon::depth = 6;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::seed = 0x5EEE8;

		testpainters::TestLevel level;
		level.feeling = levels::Level::Feeling::SECRETS;
		painters::SewerPainter p;
		p.setWater(0.2f, 2);
		p.paint(level, s.list);
		dump(os, "SewerSecrets", level, s);
	}
	watabou::Random::popGenerator();
}

void regularNoRooms(std::ostringstream& os) {
	watabou::Random::pushGenerator(0x5EEE7);
	{
		spdn::Dungeon::depth = 5;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::seed = 0x5EEE7;

		testpainters::TestLevel level;
		level.makeLevel(25, 20);

		PlainPainter p;
		p.setWater(0.4f, 3).setGrass(0.3f, 2);
		p.paint(level);

		RoomSet s;
		dump(os, "RegularNoRooms", level, s);
	}
	watabou::Random::popGenerator();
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
		readGolden(SPD_SOURCE_DIR "/tests/painters/painter_golden.txt");

	std::ostringstream os;
	sewer(os);
	prison(os);
	caves(os);
	city(os);
	cityDeep(os);
	halls(os);
	mining(os);
	sewerSecrets(os);
	regularNoRooms(os);

	std::vector<std::string> got;
	{
		std::istringstream in(os.str());
		std::string line;
		while (std::getline(in, line)) got.push_back(line);
	}

	int failures = 0;
	const size_t n = want.size() > got.size() ? want.size() : got.size();
	for (size_t i = 0; i < n; i++) {
		const std::string w =
			i < want.size() ? want[i] : std::string("<missing>");
		const std::string g =
			i < got.size() ? got[i] : std::string("<missing>");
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
