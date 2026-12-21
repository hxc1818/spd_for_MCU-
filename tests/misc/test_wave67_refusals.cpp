// Wave 67 refusal-sweep tests (items/levels/actors).
//
// WHAT THIS PINS
//   CLOSED -- each call below used to be a loud unportedMethod() refusal; it
//   now runs, and the checked state is Java's:
//   1. Level::reset() (Level.java:356-364): every mob is asked reset(); a
//      false answer removes it from level.mobs, a true answer keeps it, and
//      createMobs() runs afterwards.
//   2. Level::seal()/unseal() (Level.java:651-665): the locked flag toggles
//      and the hero gains/loses the LockedFloor buff; both are idempotent.
//   3. Mob::yell() (Mob.java:1205-1208): GLog.newLine() dispatches "\n", then
//      GLog.n() dispatches "-- " + titleCase(name()) + ": \"str\" ".
//   STAYING -- one refusal that is still blocked, with its exact blocker:
//   4. Armor::Glyph::randomCurse() aborts; the glyph content family is still
//      unported, and it is CursingTrap::curse(armor)'s named blocker
//      (CursingTrap.cpp). spd::throwJavaException aborts and cannot be
//      caught, so it runs in a re-exec'd child (the tests/buffs/
//      test_buff_fatal.cpp pattern): the parent only accepts "the child died".
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Signal.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace game =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace levels = game::levels;
namespace mobs = actors::mobs;
namespace items = game::items;
namespace watabou = spd::game::com::watabou::utils;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

// The smallest concrete Level, with observable createMobs().
class Wave67Level : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testwave67.Wave67Level";
	}

	int mobsCreated = 0;

protected:
	bool build() override { return true; }
	void createMobs() override { ++mobsCreated; }
	void createItems() override {}
};

// A mob whose reset() answer is the test's.
class Wave67Mob : public mobs::Mob {
public:
	explicit Wave67Mob(bool resetResult) : resetResult(resetResult) {}

	bool resetResult;

	const char* javaClassName() const override {
		return "com.testwave67.Wave67Mob";
	}

	bool reset() override { return resetResult; }
};

// Collects everything GLog dispatches on its update signal.
class LogCapture : public watabou::Signal<spd::String>::Listener {
public:
	std::vector<spd::String> lines;

	bool onSignal(const spd::String& line) override {
		lines.push_back(line);
		return false;
	}
};

const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";

// 1. Level::reset() -- the mob.reset() loop and createMobs().
void testLevelReset() {
	const spd::Ref<Wave67Level> level = spd::makeRef<Wave67Level>();
	const spd::Ref<Wave67Mob> stays = spd::makeRef<Wave67Mob>(true);
	const spd::Ref<Wave67Mob> leaves = spd::makeRef<Wave67Mob>(false);
	level->mobs.add(stays);
	level->mobs.add(leaves);

	checkEq(level->mobs.size(), 2, "two mobs before reset()");
	level->reset();

	checkEq(level->mobs.size(), 1, "a mob whose reset() is false is removed");
	check(level->mobs.contains(stays), "a mob whose reset() is true stays");
	checkEq(level->mobsCreated, 1, "createMobs() runs after the loop");
}

// 2. Level::seal()/unseal() -- the LockedFloor buff and the locked flag.
void testSealUnseal() {
	const spd::Ref<hero::Hero> theHero = spd::makeRef<hero::Hero>();
	game::Dungeon::hero = theHero;
	const spd::Ref<Wave67Level> level = spd::makeRef<Wave67Level>();

	check(!level->locked, "a fresh level is unlocked");
	level->seal();
	check(level->locked, "seal() locks the level");
	const spd::Ref<buffs::Buff> attached = theHero->buff(kLockedFloor);
	check(attached != nullptr, "seal() attaches LockedFloor");

	level->seal();
	check(theHero->buff(kLockedFloor) == attached,
	      "a second seal() reuses the same buff");

	level->unseal();
	check(!level->locked, "unseal() unlocks the level");
	check(theHero->buff(kLockedFloor) == nullptr,
	      "unseal() detaches LockedFloor");

	level->unseal();
	check(!level->locked, "a second unseal() is a no-op");

	game::Dungeon::hero = nullptr;
}

// 3. Mob::yell() -- GLog.newLine() then GLog.n() with titleCase(name()).
void testMobYell() {
	const spd::Ref<Wave67Mob> mob = spd::makeRef<Wave67Mob>(true);
	const spd::Ref<LogCapture> capture = spd::makeRef<LogCapture>();

	game::utils::GLog::update.add(capture);
	mob->yell("hello");
	game::utils::GLog::update.remove(capture);

	checkEq(static_cast<long long>(capture->lines.size()), 2,
	        "yell() dispatches a newline and a message");
	if (capture->lines.size() == 2) {
		check(capture->lines[0] == "\n",
		      "the first dispatch is GLog.newLine()");
		const spd::String expected =
			spd::String("-- ") +
			game::messages::Messages::titleCase(mob->name()) +
			": \"hello\" ";
		check(capture->lines[1] == expected,
		      "the second dispatch is Java's \"%s: \\\"%s\\\" \" format");
	}
}

// 4. STAYING: Armor::Glyph::randomCurse() aborts (the glyph content family is
// unported). Run in a child process -- see the header.
void caseArmorGlyphRandomCurse() {
	items::armor::Armor::Glyph::randomCurse();
}

// -- re-exec plumbing (same shape as tests/buffs/test_buff_fatal.cpp) --------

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
	if (std::strcmp(name, "armor-glyph-random-curse") == 0) {
		std::fprintf(stderr, "fatal-case %s: entering\n", name);
		caseArmorGlyphRandomCurse();
		std::fprintf(stderr, "fatal-case %s: SURVIVED, expected abort\n",
		             name);
		return kSurvived;
	}
	std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
	return kBadCase;
}

int runParent(const std::string& exe) {
	const char* const name = "armor-glyph-random-curse";
	std::string cmd = "\"" + exe + "\" " + name;
	const int rc = std::system(cmd.c_str());
	const bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
	std::printf("  %-24s -> child exit %d (%s)\n", name, rc,
	            died ? "aborted as expected" : "DID NOT ABORT");
	return died ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) {
		return runChild(argv[1]);
	}

	testLevelReset();
	testSealUnseal();
	testMobYell();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		++g_failures;
	} else {
		g_failures += runParent(exe);
	}

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
