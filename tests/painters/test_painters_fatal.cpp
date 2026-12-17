// Fatal-path tests for the level-painter port's loud stubs.
//
// WHY A SUBPROCESS
//   spd::throwJavaException() logs and aborts the process; there is no
//   catching it. Each case re-executes this binary with the case name as
//   argv[1]; the child walks into the fatal call, and the parent only accepts
//   "the child died" as a pass. A child that survives returns the sentinel
//   42, so "the fatal call is missing" is distinguishable from "the child
//   crashed as expected".
//
// WHAT IS FATAL ON PURPOSE (all documented in the owning headers)
//   * RegularPainter::paintTraps() selecting a null trap class --
//     Reflection.newInstance(null) is a NullPointerException in Java too.
//     The pass itself is ported now: a normal level paints its traps.
//   * MiningLevelPainter::generateGold() walking a null heap Ref -- Java NPEs
//     on h.items. The DarkGold counting itself is ported; the case keeps the
//     null heap as its fatal input.
//   * RegularPainter::paintDoors() casting a merged room to StandardRoom --
//     Java ClassCastException for a non-standard room.
//   * RegularPainter::paintDoors() dereferencing a connected room's null Door
//     -- Java NullPointerException.

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "TestLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/MiningLevelPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/generated_standard_rooms.generated.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Rect.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace standard = rooms::standard;
namespace painters = levels::painters;
namespace watabou = spd::game::com::watabou::utils;

// Concrete painter with a no-op decorate; exposes paintDoors.
class ExposedPainter : public painters::RegularPainter {
public:
	using painters::RegularPainter::paintDoors;

protected:
	void decorate(levels::Level& level,
	              spd::ArrayList<rooms::Room*>& rooms) override {
		(void)level;
		(void)rooms;
	}
};

// A room that always allows merging, so RegularPainter reaches its
// `(StandardRoom) r` cast.
class MergeRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override { (void)level; }
	bool canMerge(levels::Level& l, rooms::Room& other,
	              const watabou::Point& p, int mergeTerrain) override {
		(void)l;
		(void)other;
		(void)p;
		(void)mergeTerrain;
		return true;
	}
	const char* javaClassName() const override { return "com.test.MergeRoom"; }
};

// A plain room that marks its doors REGULAR like a standard room.
class PlainRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override {
		(void)level;
		for (const spd::Ref<Door>& door : connected.values()) {
			door->set(Door::Type::REGULAR);
		}
	}
	const char* javaClassName() const override { return "com.test.PlainRoom"; }
};

// -- the cases: each one MUST abort ------------------------------------------

void caseRegularTraps() {
	testpainters::TestLevel level;
	level.makeLevel(10, 10);
	// The trap pass only places traps on EMPTY cells (and clamps to one per
	// five). Open a 3x3 area so the one configured trap is actually selected;
	// on an all-WALL level nTraps would clamp to 0 and nothing would abort --
	// which is also what Java does.
	for (int y = 4; y <= 6; y++) {
		for (int x = 4; x <= 6; x++) {
			level.map[static_cast<std::size_t>(x + y * 10)] =
				levels::Terrain::EMPTY;
		}
	}
	ExposedPainter p;
	std::vector<const spd::Class*> classes{nullptr};
	std::vector<float> chances{1.0f};
	p.setTraps(1, classes, chances);
	p.paint(level);  // paintTraps: Reflection.newInstance(null) -> NPE
}

void caseMiningDarkGoldHeap() {
	standard::EmptyRoom a;
	standard::EmptyRoom b;
	a.set(0, 0, 5, 5);
	b.set(5, 0, 10, 5);
	a.connect(b);

	spd::ArrayList<rooms::Room*> list;
	list.add(&a);
	list.add(&b);

	testpainters::TestLevel level;
	level.makeLevel(20, 20);
	level.heaps.put(0, spd::Ref<spdn::items::Heap>());

	painters::MiningLevelPainter p;
	p.setGold(1);
	p.paint(level, list);  // generateGold aborts on the heap
}

void caseStandardCast() {
	MergeRoom a;
	MergeRoom b;
	a.set(0, 0, 5, 5);
	b.set(5, 0, 10, 5);
	a.connect(b);

	spd::ArrayList<rooms::Room*> list;
	list.add(&a);
	list.add(&b);

	testpainters::TestLevel level;
	level.makeLevel(20, 20);

	ExposedPainter p;
	p.paint(level, list);  // paintDoors casts a MergeRoom to StandardRoom
}

void caseNullDoor() {
	PlainRoom a;
	PlainRoom b;
	a.set(0, 0, 5, 5);
	b.set(5, 0, 10, 5);
	a.connect(b);
	a.connected.put(&b, nullptr);
	b.connected.put(&a, nullptr);

	spd::ArrayList<rooms::Room*> list;
	list.add(&a);
	list.add(&b);

	testpainters::TestLevel level;
	level.makeLevel(20, 20);

	ExposedPainter p;
	p.paintDoors(level, list);  // Java NPEs on the null Door
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"regular-traps", caseRegularTraps},
	{"mining-darkgold-heap", caseMiningDarkGoldHeap},
	{"regular-standard-cast", caseStandardCast},
	{"regular-null-door", caseNullDoor},
};

// -- re-exec plumbing --------------------------------------------------------

std::string selfExePath() {
#if defined(_WIN32)
	char buf[MAX_PATH];
	DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
	if (n == 0 || n >= MAX_PATH) return std::string();
	return std::string(buf, n);
#else
	char buf[4096];
	ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
	if (n <= 0) return std::string();
	buf[n] = '\0';
	return std::string(buf, static_cast<size_t>(n));
#endif
}

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
	for (const Case& c : kCases) {
		if (std::string(c.name) == name) {
			std::fprintf(stderr, "fatal-case %s: entering\n", name);
			c.fn();
			std::fprintf(stderr, "fatal-case %s: SURVIVED, expected abort\n",
			             name);
			return kSurvived;
		}
	}
	std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
	return kBadCase;
}

int runParent(const std::string& exe) {
	int failures = 0;
	for (const Case& c : kCases) {
		// Quote the exe path: the build dir may contain spaces.
		std::string cmd = "\"" + exe + "\" " + c.name;
		int rc = std::system(cmd.c_str());
		bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-28s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	return runParent(exe);
}
