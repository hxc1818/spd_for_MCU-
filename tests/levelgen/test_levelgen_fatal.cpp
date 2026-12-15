// Fatal-path tests for the level-generation families.
//
// WHY A SUBPROCESS: spd::throwJavaException() logs and aborts; there is no
// catching it. The parent re-executes this binary with a case name and accepts
// only "the child died" as a pass (a child that survives returns 42).
//
// WHAT IS FATAL ON PURPOSE
//   * Generator selecting an unported item class (WAND: every wand is
//     unported) -- Generator.h.
//   * Generator hitting the exotic conversion guard for a class that is a key
//     of ExoticPotion.regToExo (PotionOfFrost) -- it must abort BEFORE the
//     Random.Float() the conversion would draw.
//   * ConnectionRoom.createRoom() on depth 0 (no chance row) -- the Java
//     chances[0] is null.
//   * StandardRoom.createRoom() on depth 5, where every weighted entry is an
//     unported room.
//   * RegularLevel.initRooms() at depth 0: EntranceRoom.createEntrance() has
//     no chance-table row for depth 0 (Java's chances[0] is null).

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/ConnectionRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/watabou/utils/Random.h"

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
namespace connection = rooms::connection;
namespace items = spdn::items;
namespace builders = levels::builders;
namespace painters = levels::painters;
namespace watabou = spd::game::com::watabou::utils;

using items::Generator;

class NoopPainter : public painters::Painter {
public:
	bool paint(levels::Level& level,
	           spd::ArrayList<rooms::Room*>& roomList) override {
		(void)level;
		(void)roomList;
		return true;
	}
};

class FatalRegularLevel : public levels::RegularLevel {
public:
	void triggerInitRooms() { initRooms(); }

	const char* javaClassName() const override {
		return "com.testlevelgen.FatalRegularLevel";
	}

protected:
	spd::Ref<painters::Painter> painter() override {
		return spd::makeRef<NoopPainter>();
	}
};

// The smallest concrete Level, used to reach Level::create()'s prelude.
class PreludeLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testlevelgen.PreludeLevel";
	}

protected:
	bool build() override {
		setSize(3, 3);
		return true;
	}
	void createMobs() override {}
	void createItems() override {}
};

void seedGenerator(int64_t seed) {
	watabou::Random::resetGenerators();
	watabou::Random::pushGenerator(seed);
	spdn::Dungeon::depth = 1;
	Generator::fullReset();
}

// -- the cases: each one MUST abort ------------------------------------------

void caseGeneratorUnportedWand() {
	seedGenerator(0x5EED);
	Generator::random(Generator::Category::WAND);
}

void caseGeneratorExoticGuard() {
	seedGenerator(0x5EED);
	Generator::CategoryInfo& potion =
		Generator::info(Generator::Category::POTION);
	potion.hasSeed = false;
	potion.probs.assign(potion.probs.size(), 0.0f);
	// PotionOfFrost is index 3 and is a key of ExoticPotion.regToExo.
	potion.probs[3] = 1.0f;
	Generator::random(Generator::Category::POTION);
}

void caseConnectionDepthZero() {
	watabou::Random::resetGenerators();
	watabou::Random::pushGenerator(0x5EED);
	spdn::Dungeon::depth = 0;
	connection::ConnectionRoom::createRoom();
}

void caseStandardRoomUnported() {
	watabou::Random::resetGenerators();
	watabou::Random::pushGenerator(0x5EED);
	spdn::Dungeon::depth = 5;
	standard::StandardRoom::createRoom();
}

void caseRegularLevelInitRooms() {
	FatalRegularLevel level;
	level.triggerInitRooms();
}

void caseLevelCreatePrelude() {
	watabou::Random::resetGenerators();
	watabou::Random::pushGenerator(0x5EED);
	// Level::create()'s prelude still aborts on the first item it asks for
	// whose class has no C++ port. Depth 4 makes that deterministic:
	//   * FOOD's only nonzero-weight entry is Food, which is now ported;
	//   * posNeeded()/souNeeded() ask for the strength potion and the upgrade
	//     scroll, both ported;
	//   * asNeeded() has one arcane stylus left this set and draws
	//     Random.Int(5 - 4) = Int(1) == 0, which is < 1, so it always asks
	//     for Stylus; Stylus has no C++ port, so the prelude aborts at that
	//     `new`, after exactly the draws Java makes before it.
	// (The old case used depth 1 and expected Generator.random(FOOD) to
	// abort; every FOOD entry used to be unported, but Food is ported now,
	// so the prelude completed.)
	spdn::Dungeon::depth = 4;
	spdn::Dungeon::branch = 0;
	PreludeLevel level;
	level.create();
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"generator-unported-wand", caseGeneratorUnportedWand},
	{"generator-exotic-guard", caseGeneratorExoticGuard},
	{"connection-depth-zero", caseConnectionDepthZero},
	{"standard-room-unported", caseStandardRoomUnported},
	{"regular-level-init-rooms", caseRegularLevelInitRooms},
	{"level-create-prelude", caseLevelCreatePrelude},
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
