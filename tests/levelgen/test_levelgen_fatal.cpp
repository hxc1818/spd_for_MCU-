// Fatal-path tests for the level-generation families.
//
// WHY A SUBPROCESS: spd::throwJavaException() logs and aborts; there is no
// catching it. The parent re-executes this binary with a case name and accepts
// only "the child died" as a pass (a child that survives returns 42).
//
// WHAT IS FATAL ON PURPOSE
//   * ConnectionRoom.createRoom() on depth 0 (no chance row) -- the Java
//     chances[0] is null.
//   * StandardRoom.createRoom() on depth 0 (no chance row) -- the Java
//     chances[0] is null. Every weighted room entry is ported now, so a
//     positive depth constructs a room instead of aborting.
//   * RegularLevel.initRooms() at depth 0: EntranceRoom.createEntrance() has
//     no chance-table row for depth 0 (Java's chances[0] is null).
//
// Generator selecting a melee weapon and Level::reset() with a mob are no
// longer fatal: Weapon::random() and Level's mob loop are ported, so they are
// positive checks in runPositiveChecks().

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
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

void caseConnectionDepthZero() {
	watabou::Random::resetGenerators();
	watabou::Random::pushGenerator(0x5EED);
	spdn::Dungeon::depth = 0;
	connection::ConnectionRoom::createRoom();
}

void caseStandardRoomDepthZero() {
	watabou::Random::resetGenerators();
	watabou::Random::pushGenerator(0x5EED);
	spdn::Dungeon::depth = 0;
	standard::StandardRoom::createRoom();
}

void caseRegularLevelInitRooms() {
	FatalRegularLevel level;
	level.triggerInitRooms();
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"connection-depth-zero", caseConnectionDepthZero},
	{"standard-room-depth-zero", caseStandardRoomDepthZero},
	{"regular-level-init-rooms", caseRegularLevelInitRooms},
};

// -- positive checks for cases whose refusal closed --------------------------

int runPositiveChecks() {
	int failures = 0;

	// generator-unported-weapon is no longer fatal: Weapon::random() is
	// ported, so WEP_T1 generates a real tier-1 melee weapon.
	seedGenerator(0x5EED);
	const spd::Ref<items::Item> generated =
		Generator::random(Generator::Category::WEP_T1);
	if (generated == nullptr ||
	    !generated->isInstanceOf(
	        "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	        "MeleeWeapon")) {
		std::fprintf(stderr,
		             "FAIL: Generator::random(WEP_T1) is not a melee weapon\n");
		++failures;
	} else if (static_cast<items::weapon::melee::MeleeWeapon&>(*generated)
	               .tier != 1) {
		std::fprintf(stderr,
		             "FAIL: Generator::random(WEP_T1) is not tier 1\n");
		++failures;
	}

	// level-reset-mob is no longer fatal: Level::reset() runs Mob::reset()
	// and removes a mob that refuses to reset (Mob::reset is false by
	// default; Rat does not override it).
	{
		PreludeLevel level;
		level.mobs.add(spd::makeRef<spdn::actors::mobs::Rat>());
		level.reset();
		if (!level.mobs.isEmpty()) {
			std::fprintf(
				stderr,
				"FAIL: Level::reset() kept a mob that refused to reset\n");
			++failures;
		}
	}

	return failures == 0 ? 0 : 1;
}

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
	const int positiveFailures = runPositiveChecks();
	const int fatalFailures = runParent(exe);
	return positiveFailures == 0 && fatalFailures == 0 ? 0 : 1;
}
