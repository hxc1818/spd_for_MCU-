// Fatal-path tests for the Mob core.
//
// WHY A SUBPROCESS
//   spd::throwJavaException() logs and aborts the process; there is no
//   catching it. This binary re-executes itself as a child with the case name
//   as argv[1]; the parent only accepts "the child died" as a pass. A child
//   that survives returns the sentinel 42, so a missing fatal call is
//   distinguishable from an expected crash.
//
// WHAT IS FATAL ON PURPOSE (each one pins a refusal Mob.cpp documents):
//   * sprite()            -- CharSprite/Reflection are unported;
//   * destroy-hero        -- the hero-gated kill tail (Badges, Bestiary,
//                            AscensionChallenge, Hero exp) is unported;
//   * createLoot          -- items are unported (a concurrent batch owns them);
//   * fov-hero            -- Level::updateFieldOfView's Hero sight family;
//   * doAttack            -- the combat family (attack, Invisibility);
//   * damage              -- Char.damage and the src instanceof hierarchy;
//   * rollToDropLoot      -- createLoot/Dungeon.level.drop/rings.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#include "MobFixture.h"
#include "TestLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;

using testmobs::MobTestMob;
using testmobs::TestEnemy;
using testmobs::TestHero;

void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
}

spd::Ref<testmobs::TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;
	return level;
}

// -- the cases: each one MUST abort ------------------------------------------

void caseSprite() {
	openLevel();
	const auto mob = spd::makeRef<MobTestMob>();
	mob->sprite();
}

void caseDestroyHero() {
	openLevel();
	const auto hero = spd::makeRef<TestHero>();
	hero->pos = 10;
	hero->HP = 10;
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);

	const auto mob = spd::makeRef<MobTestMob>();
	mob->pos = 27;
	mob->HP = 5;
	mob->HT = 5;
	mob->destroy();
}

void caseCreateLoot() {
	openLevel();
	const auto mob = spd::makeRef<MobTestMob>();
	mob->createLoot();
}

void caseFovHero() {
	openLevel();
	const auto hero = spd::makeRef<TestHero>();
	hero->pos = 27;
	hero->HP = 10;
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);

	hero->fieldOfView.assign(game::Dungeon::level->length(), 0);
	game::Dungeon::level->updateFieldOfView(*hero, hero->fieldOfView);
}

void caseDoAttack() {
	openLevel();
	const auto mob = spd::makeRef<MobTestMob>();
	const auto champ =
		spd::makeRef<testmobs::bufftest::NamedBuff>(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
			"ChampionEnemy");
	champ->attachTo(*mob);
	TestEnemy enemy;
	enemy.pos = 28;
	enemy.HT = 10;
	enemy.HP = 10;
	mob->doAttack(&enemy);
}

void caseDamage() {
	openLevel();
	const auto mob = spd::makeRef<MobTestMob>();
	mob->HP = 10;
	mob->HT = 10;
	// A Wand source reaches the hero-aggro branch of Mob::damage, which is the
	// unported part; a plain source would now run Char::damage fully.
	mob->damage(1, actors::Char::DamageSource(
		"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand"));
}

void caseRollToDropLoot() {
	openLevel();
	const auto mob = spd::makeRef<MobTestMob>();
	mob->rollToDropLoot();
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"sprite", caseSprite},
	{"destroy-hero", caseDestroyHero},
	{"create-loot", caseCreateLoot},
	{"fov-hero", caseFovHero},
	{"do-attack", caseDoAttack},
	{"damage", caseDamage},
	{"roll-to-drop-loot", caseRollToDropLoot},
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
		const std::string cmd = "\"" + exe + "\" " + c.name;
		const int rc = std::system(cmd.c_str());
		const bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-20s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	return runParent(exe);
}
