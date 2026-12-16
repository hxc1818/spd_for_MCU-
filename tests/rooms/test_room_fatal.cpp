// Fatal-path tests for the Room/StandardRoom/ExitRoom pilot's loud stubs.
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
//   * StandardRoom::createRoom() at depth 0 -- Java has no chance-table row
//     for depth 0 (chances[0] is null). Every room entry is ported now, so a
//     positive depth constructs a room instead of aborting.
//   * ExitRoom::createExit() at depth 0 -- Java has no chance-table row for
//     depth 0 (chances[0] is null).
//   * Room::edges() with a connected room that has no Door -- Java NPE.
//   * ExitRoom::paint() with a connected room that has no Door -- Java NPE.
//   * Room::set(self) -- Java ConcurrentModificationException, asserted here.
//   * Painter::set() outside the map -- Java ArrayIndexOutOfBoundsException.
//   * Painter::fill() with a negative width -- Java's Arrays.fill
//     IllegalArgumentException.

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "TestLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"
#include "game/com/watabou/utils/Point.h"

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
namespace exit_ = standard::exit;
namespace painters = levels::painters;
namespace watabou = spd::game::com::watabou::utils;

class PlainRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override { return "com.testrooms.PlainRoom"; }
};

// -- the cases: each one MUST abort ------------------------------------------

void caseStandardCreateRoom() {
	spdn::Dungeon::depth = 0;
	standard::StandardRoom::createRoom();
}

void caseExitCreateExit() {
	exit_::ExitRoom::createExit();
}

void caseRoomEdgesNullDoor() {
	PlainRoom a;
	PlainRoom b;
	a.set(0, 0, 5, 5);
	b.set(5, 0, 9, 5);
	a.addNeigbour(b);
	a.connected.put(&b, nullptr);
	spd::ArrayList<watabou::Node*> edges;
	a.edges(edges);  // Java NPEs on the null Door
}

void caseExitPaintNullDoor() {
	exit_::ExitRoom a;
	exit_::ExitRoom b;
	a.addNeigbour(b);
	a.connected.put(&b, nullptr);

	testrooms::TestLevel level;
	level.makeLevel(20, 20);
	a.paint(level);  // Java NPEs on the null Door
}

void caseRoomSetSelf() {
	PlainRoom r;
	r.set(0, 0, 2, 2);
	r.set(r);  // Java CME; the port asserts
}

void casePainterSetOutOfBounds() {
	testrooms::TestLevel level;
	level.makeLevel(10, 10);
	painters::Painter::set(level, 1000, 0);
}

void casePainterFillNegativeWidth() {
	testrooms::TestLevel level;
	level.makeLevel(10, 10);
	painters::Painter::fill(level, 0, 0, -1, 1, 0);
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"standard-createroom", caseStandardCreateRoom},
	{"exit-createexit", caseExitCreateExit},
	{"room-edges-null-door", caseRoomEdgesNullDoor},
	{"exit-paint-null-door", caseExitPaintNullDoor},
	{"room-set-self", caseRoomSetSelf},
	{"painter-set-oob", casePainterSetOutOfBounds},
	{"painter-fill-negative-width", casePainterFillNegativeWidth},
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
