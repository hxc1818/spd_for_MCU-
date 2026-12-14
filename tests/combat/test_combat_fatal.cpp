// Fatal-path tests for the combat family.
//
// WHY A SUBPROCESS
//   spd::throwJavaException() logs and aborts the process; there is no
//   catching it. This binary re-executes itself as a child with the case name
//   as argv[1]; the parent only accepts "the child died" as a pass. A child
//   that survives returns the sentinel 42, so a missing fatal call is
//   distinguishable from an expected crash.
//
// WHAT IS FATAL ON PURPOSE (each one pins a refusal Char.cpp documents):
//   * attack-preparation  -- Preparation's damage roll + talent tracker;
//   * attack-champion     -- the ChampionEnemy melee factor loop in hit();
//   * damage-lifelink     -- LifeLink's linked-damage split;
//   * damage-champion     -- the ChampionEnemy damage-taken loop;
//   * incoming-dot-champ  -- the same loop in incomingDOT();
//   * defense-proc-earth  -- Earthroot.Armor absorption.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#include "CombatFixture.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace actors = testcombat::actors;
namespace buffs = actors::buffs;

const char* const kChampionEnemy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ChampionEnemy";
const char* const kPreparation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Preparation";
const char* const kLifeLink =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LifeLink";
const char* const kEarthrootArmor =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Armor";

void attach(const spd::Ref<actors::Char>& ch, const char* name) {
	const auto b = spd::makeRef<testcombat::NamedBuff>(name);
	b->attachTo(*ch);
}

// -- the cases: each one MUST abort ------------------------------------------

void caseAttackPreparation() {
	testcombat::openLevel();
	const auto attacker = spd::makeRef<testcombat::CombatTestChar>();
	const auto defender = spd::makeRef<testcombat::CombatTestChar>();
	attacker->atkSkill = 10;
	defender->HP = defender->HT = 100;
	attach(attacker, kPreparation);
	attacker->attack(defender.get());
}

void caseAttackChampion() {
	testcombat::openLevel();
	const auto attacker = spd::makeRef<testcombat::CombatTestChar>();
	const auto defender = spd::makeRef<testcombat::CombatTestChar>();
	attacker->atkSkill = 10;
	defender->HP = defender->HT = 100;
	attach(attacker, kChampionEnemy);
	attacker->attack(defender.get());
}

void caseDamageLifeLink() {
	testcombat::resetWorld();
	const auto ch = spd::makeRef<testcombat::CombatTestChar>();
	ch->HP = ch->HT = 100;
	attach(ch, kLifeLink);
	ch->damage(1, actors::Char::DamageSource("com.spdtest.combat.Hit"));
}

void caseDamageChampion() {
	testcombat::resetWorld();
	const auto ch = spd::makeRef<testcombat::CombatTestChar>();
	ch->HP = ch->HT = 100;
	attach(ch, kChampionEnemy);
	ch->damage(1, actors::Char::DamageSource("com.spdtest.combat.Hit"));
}

void caseIncomingDotChampion() {
	testcombat::resetWorld();
	const auto ch = spd::makeRef<testcombat::CombatTestChar>();
	ch->HP = ch->HT = 100;
	attach(ch, kChampionEnemy);
	ch->incomingDOT();
}

void caseDefenseProcEarthroot() {
	testcombat::openLevel();
	const auto ch = spd::makeRef<testcombat::CombatTestChar>();
	const auto enemy = spd::makeRef<testcombat::CombatTestChar>();
	attach(ch, kEarthrootArmor);
	ch->defenseProc(enemy.get(), 5);
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"attack-preparation", caseAttackPreparation},
	{"attack-champion", caseAttackChampion},
	{"damage-lifelink", caseDamageLifeLink},
	{"damage-champion", caseDamageChampion},
	{"incoming-dot-champ", caseIncomingDotChampion},
	{"defense-proc-earth", caseDefenseProcEarthroot},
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
		std::printf("  %-22s -> child exit %d (%s)\n", c.name, rc,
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
