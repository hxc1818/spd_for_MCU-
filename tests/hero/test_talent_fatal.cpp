// Fatal-path tests for the Talent port and the Hero talent seam.
//
// WHY A SUBPROCESS
//   spd::throwJavaException() logs and aborts the process; there is no
//   catching it. This binary re-executes itself as a child with the case name
//   as argv[1]; the parent only accepts "the child died" as a pass. A child
//   that survives returns the sentinel 42, so a missing fatal call is
//   distinguishable from an expected crash.
//
// WHAT IS FATAL ON PURPOSE (each one pins a refusal Talent.cpp documents):
//   * hero-icon-no-hero      -- HEROIC_ENERGY's icon with neither Dungeon.hero
//                               nor GamesInProgress.selectedClass (Java's
//                               switch on the null enum throws);
//   * rejuvenating-no-hero   -- the fade reads Dungeon.hero.pointsInTalent;
//   * artifact-enhanced-rings -- EnhancedRings;
//   * talent-value-of-unknown -- Enum.valueOf's IllegalArgumentException;
//   * save-without-talents   -- Talent.storeTalentsInBundle indexes four tiers
//                               (Java's AIOOBE on an uninitialised hero).
//
// ArmorAbility::icon() is no longer fatal: the base returns HeroIcon.NONE
// (ArmorAbility.java:107-109) and test_wave43_hero_forms pins that value.
//
// armor-ability-use-targeting is no longer fatal either: GameScene::selectCell
// is wired (wave40), and tests/hero/test_wave40_hero_targeting.cpp pins the
// targeting listener install.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#include "HeroFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"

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
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace talent = hero::talent;

using actors::Actor;
using actors::Char;
using buffs::Buff;
using hero::Hero;
using hero::Talent;

spd::Ref<testhero::TestHero> makeHero() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestHero> h =
		spd::makeRef<testhero::TestHero>();
	game::Dungeon::hero = h;
	return h;
}

void giveTalent(Hero& h, Talent t) {
	h.upgradeTalent(t);
}

// -- the cases: each one MUST abort ------------------------------------------

void caseHeroIconNoHero() {
	testhero::resetWorld();
	hero::talentIcon(Talent::HEROIC_ENERGY);
}

void caseRejuvenatingNoHero() {
	testhero::resetWorld();
	const auto b = spd::makeRef<talent::RejuvenatingStepsCooldown>();
	b->iconFadePercent();
}

void caseArtifactEnhancedRings() {
	const spd::Ref<testhero::TestHero> h = makeHero();
	h->heroClass = hero::HeroClass::ROGUE;
	talent::initClassTalents(*h);
	giveTalent(*h, Talent::ENHANCED_RINGS);
	talent::onArtifactUsed();
}

void caseTalentValueOfUnknown() {
	hero::talentValueOf("NOT_A_TALENT");
}

void caseSaveWithoutTalents() {
	Hero h;
	spd::Bundle bundle;
	h.storeInBundle(bundle);
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"hero-icon-no-hero", caseHeroIconNoHero},
	{"rejuvenating-no-hero", caseRejuvenatingNoHero},
	{"artifact-enhanced-rings", caseArtifactEnhancedRings},
	{"talent-value-of-unknown", caseTalentValueOfUnknown},
	{"save-without-talents", caseSaveWithoutTalents},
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
	return runParent(exe);
}
