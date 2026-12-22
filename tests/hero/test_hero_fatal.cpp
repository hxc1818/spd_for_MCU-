// Fatal-path tests for the Hero core.
//
// WHY A SUBPROCESS
//   spd::throwJavaException() logs and aborts the process; there is no
//   catching it. This binary re-executes itself as a child with the case name
//   as argv[1]; the parent only accepts "the child died" as a pass. A child
//   that survives returns the sentinel 42, so a missing fatal call is
//   distinguishable from an expected crash.
//
// WHAT IS FATAL ON PURPOSE (each one pins a refusal Hero.cpp documents):
//   * act-no-level        -- Dungeon.level dereference with no level;
//   * search              -- the unported search body;
//   * die/resurrect/live  -- the death and revival families;
//   * operate-complete    -- the skeleton key's isCursed() seam in
//                            onOperateComplete (the bare call is now legal);
//   * visible-empty       -- index % 0 on an empty visible list;
//   * belongings-restore-artifact -- a save carrying an unported Artifact slot;
//   * earn-exp-level      -- the level-up tail (Badges);
//   * preview             -- GamesInProgress::Info;
//   * hero-char-unwired   -- Dungeon.hero set with no heroChar provider.
//
// attack-skill and act-visible-mob are no longer fatal: Hero::attackSkill
// (RingOfForce::fightingUnarmed included) and checkVisibleMobs are ported, so
// they are positive checks in runPositiveChecks() below.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#include "HeroFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/SkeletonKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfForce.h"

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
namespace hero = actors::hero;
namespace mobs = actors::mobs;
namespace items = game::items;

// A concrete Mob for the visible-enemy case (Mob's javaClassName is pure).
class FatalMob : public mobs::Mob {
public:
	const char* javaClassName() const override {
		return "com.testhero.FatalMob";
	}
};

// -- the cases: each one MUST abort ------------------------------------------

void caseActNoLevel() {
	testhero::resetWorld();
	hero::Hero h;
	h.act();
}

void caseSearch() {
	hero::Hero h;
	h.search(true);
}

void caseDie() {
	hero::Hero h;
	h.die();
}

void caseResurrect() {
	hero::Hero h;
	h.resurrect();
}

void caseLive() {
	hero::Hero h;
	h.live();
}

void caseOperateComplete() {
	// The bare call is now Java's legal flow (curAction null -> super), so the
	// case pins the remaining refusal inside onOperateComplete: a skeleton
	// key's keyRecharge buff, whose isCursed() is Artifact$ArtifactBuff's and
	// not ported.
	testhero::resetWorld();
	const auto h = spd::makeRef<hero::Hero>();
	game::Dungeon::hero = h;
	testhero::makeOpenLevel(8, 8);
	h->curAction = spd::makeRef<hero::HeroAction::Unlock>(27);
	actors::buffs::Buff::affect<
		items::artifacts::SkeletonKey::keyRecharge>(
		h,
		"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
		"SkeletonKey$keyRecharge");
	h->onOperateComplete();
}

void caseVisibleEmpty() {
	hero::Hero h;
	h.visibleEnemy(0);
}

void caseBelongingsRestoreArtifact() {
	hero::Hero h;
	spd::Bundle bundle;
	spd::Bundle artifact;
	artifact.putString("__className",
	                   "com.shatteredpixel.shatteredpixeldungeon.items."
	                   "artifacts.AlchemistsToolkit");
	bundle.putBundle("artifact", artifact);
	h.belongings.restoreFromBundle(bundle);
}

void caseEarnExpLevel() {
	hero::Hero h;
	// lvl 1 maxExp is 10: exactly enough to level up and hit the tail.
	h.earnExp(10, nullptr);
}

void casePreview() {
	spd::Bundle bundle;
	hero::Hero::preview(bundle);
}

void caseHeroCharUnwired() {
	testhero::resetWorld();
	game::Dungeon::hero = spd::makeRef<hero::Hero>();
	game::Dungeon::setHeroCharProvider(nullptr);
	game::Dungeon::heroChar();
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"act-no-level", caseActNoLevel},
	{"search", caseSearch},
	{"die", caseDie},
	{"resurrect", caseResurrect},
	{"live", caseLive},
	{"operate-complete", caseOperateComplete},
	{"visible-empty", caseVisibleEmpty},
	{"belongings-restore-artifact", caseBelongingsRestoreArtifact},
	{"earn-exp-level", caseEarnExpLevel},
	{"preview", casePreview},
	{"hero-char-unwired", caseHeroCharUnwired},
};

// -- positive checks for cases whose refusal closed --------------------------

int runPositiveChecks() {
	int failures = 0;
	auto check = [&failures](bool ok, const char* what) {
		if (!ok) {
			std::fprintf(stderr, "FAIL: %s\n", what);
			++failures;
		}
	};

	// attack-skill: Hero::attackSkill is fully ported, RingOfForce::
	// fightingUnarmed included. A Dagger has ACC 1.0 and no talent multiplies
	// it, so with no encumbrance the default 10 is the result.
	{
		hero::Hero h;
		h.STR_ = 100;  // no encumbrance: accuracyFactor stays 1.0
		h.belongings.weapon_ =
			spd::makeRef<items::weapon::melee::Dagger>();
		check(!items::rings::RingOfForce::fightingUnarmed(h),
		      "a Dagger is not an unarmed attack");
		check(h.attackSkill(nullptr) == 10,
		      "attackSkill with a Dagger is the base 10");
	}

	// act-visible-mob: checkVisibleMobs fills the visible-enemy list.
	{
		testhero::resetWorld();
		const auto level = testhero::makeOpenLevel(8, 8);
		level->heroFOV[27] = 1;

		const auto mob = spd::makeRef<FatalMob>();
		mob->pos = 27;
		level->mobs.add(mob);

		testhero::TestHero h;
		h.pos = 26;
		h.ready_ = true;
		h.act();

		const auto visible = h.getVisibleEnemies();
		check(visible.size() == 1 && visible.get(0).get() == mob.get(),
		      "checkVisibleMobs collects the FOV enemy");
		testhero::resetWorld();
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
		const std::string cmd = "\"" + exe + "\" " + c.name;
		const int rc = std::system(cmd.c_str());
		const bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-24s -> child exit %d (%s)\n", c.name, rc,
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
	const int positiveFailures = runPositiveChecks();
	const int fatalFailures = runParent(exe);
	return positiveFailures == 0 && fatalFailures == 0 ? 0 : 1;
}
