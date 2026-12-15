// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman
// and its nested RedShaman / BlueShaman / PurpleShaman.
//
// WHAT THIS PINS (Shaman.java v4.0.3, 194 lines)
//  1. The instance initializer (:46-55) for all three concrete subclasses:
//     HP == HT == 35, defenseSkill 15, EXP 8, maxLvl 16, the WAND loot
//     category, lootChance 0.03f, ENEMY alignment, their own '$' class name
//     and ShamanSprite$Red/Blue/Purple.
//  2. damageRoll(): exactly one NormalIntRange(5,10) draw per call (:57-60).
//  3. attackSkill(nullptr) == 18 (:62-65).
//  4. drRoll(): Char::drRoll() FIRST, then NormalIntRange(0,6), with the
//     following draw pinned so nothing else is consumed (:67-70).
//  5. canAttack(): adjacent is true through Mob::canAttack; a non-adjacent
//     enemy on a clear MAGIC_BOLT line is true through the ported Ballistica;
//     a char between them blocks the bolt and makes it false (:72-76).
//  6. lootChance(): scaled by (1/3)^SHAMAN_WAND.count (:78-83).
//  7. debuff(): each subclass prolongs exactly its own buff with its own
//     DURATION (:156-181). This also proves the linker anchors kept the
//     Weakness/Vulnerable/Hex registrations in the link.
//  8. doAttack(): an adjacent enemy takes the melee path (Mob::doAttack, no
//     debuff); a non-adjacent enemy on the bolt line takes zap(), whose exact
//     RNG replay proves the bolt damage and the Int(2) debuff coin flip
//     (:91-137).
//  9. random(): Random.Float thresholds 0.4/0.8 map to Red/Blue/Purple
//     (:184-193) -- replayed against the raw Float stream.
// 10. The three JVM binary names are registered, and a bundle round-trips
//     through one of them.
//
// FATAL PATH, NOT RUN IN-PROCESS
//   * doAttack(null) refuses with a NullPointerException; covered by re-exec,
//     never in process (same plumbing as tests/mobs/test_dm100.cpp).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Shaman.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/watabou/utils/Random.h"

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
namespace items = game::items;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;

const char* const kRedName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$RedShaman";
const char* const kBlueName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$BlueShaman";
const char* const kPurpleName = "com.shatteredpixel.shatteredpixeldungeon."
                               "actors.mobs.Shaman$PurpleShaman";
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
const char* const kVulnerable =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vulnerable";
const char* const kHex =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hex";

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

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, the default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	watabou::Random::resetGenerators();
}

// The open 8x8 level, installed as Dungeon.level (same helper shape as
// tests/mobs/test_dm100.cpp).
spd::Ref<testmobs::TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;
	return level;
}

// Test subclasses expose Java's protected debuff() so each subclass's
// Buff.prolong can be driven directly. The call still dispatches virtually to
// the subclass override.
class ExposedRedShaman : public mobs::Shaman::RedShaman {
public:
	void applyDebuff(actors::Char* enemy) { debuff(enemy); }
};

class ExposedBlueShaman : public mobs::Shaman::BlueShaman {
public:
	void applyDebuff(actors::Char* enemy) { debuff(enemy); }
};

class ExposedPurpleShaman : public mobs::Shaman::PurpleShaman {
public:
	void applyDebuff(actors::Char* enemy) { debuff(enemy); }
};

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void checkCommonDefaults(const mobs::Mob& shaman) {
	checkEq(shaman.HP, 35, "Shaman HP");
	checkEq(shaman.HT, 35, "Shaman HT");
	checkEq(shaman.defenseSkill_, 15, "Shaman defenseSkill field");
	checkEq(shaman.EXP, 8, "Shaman EXP");
	checkEq(shaman.maxLvl, 16, "Shaman maxLvl");
	check(shaman.loot == nullptr, "Shaman Class loot slot stays null");
	check(shaman.lootCategory.has_value() &&
	          *shaman.lootCategory == items::Generator::Category::WAND,
	      "Shaman lootCategory is WAND");
	check(shaman.lootChance_ == 0.03f, "Shaman lootChance is 0.03f");
	check(shaman.alignment == actors::Char::Alignment::ENEMY,
	      "Shaman alignment ENEMY (Mob's constructor)");
}

void testDefaults() {
	resetWorld();

	const auto red = spd::makeRef<mobs::Shaman::RedShaman>();
	checkCommonDefaults(*red);
	check(std::strcmp(red->javaClassName(), kRedName) == 0,
	      "RedShaman javaClassName");
	check(red->spriteClass != nullptr &&
	          std::strcmp(red->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "ShamanSprite$Red") == 0,
	      "RedShaman spriteClass is ShamanSprite$Red");

	const auto blue = spd::makeRef<mobs::Shaman::BlueShaman>();
	checkCommonDefaults(*blue);
	check(std::strcmp(blue->javaClassName(), kBlueName) == 0,
	      "BlueShaman javaClassName");
	check(blue->spriteClass != nullptr &&
	          std::strcmp(blue->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "ShamanSprite$Blue") == 0,
	      "BlueShaman spriteClass is ShamanSprite$Blue");

	const auto purple = spd::makeRef<mobs::Shaman::PurpleShaman>();
	checkCommonDefaults(*purple);
	check(std::strcmp(purple->javaClassName(), kPurpleName) == 0,
	      "PurpleShaman javaClassName");
	check(purple->spriteClass != nullptr &&
	          std::strcmp(purple->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "ShamanSprite$Purple") == 0,
	      "PurpleShaman spriteClass is ShamanSprite$Purple");
}

// ---------------------------------------------------------------------------
// 2. damageRoll: exactly NormalIntRange(5,10)
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto shaman = spd::makeRef<mobs::Shaman::RedShaman>();
	const int64_t seed = 0x5a3a11;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(shaman->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> second;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) second.push_back(shaman->damageRoll());
	watabou::Random::popGenerator();

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 5 && v <= 10;
	check(inRange, "damageRoll stays in [5,10] over 200 draws");
	check(first == second, "damageRoll is deterministic under one seed");

	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(5, 10));
	}
	watabou::Random::popGenerator();
	check(first == expected, "damageRoll is exactly NormalIntRange(5,10)");
}

// ---------------------------------------------------------------------------
// 3-4. attackSkill and drRoll draw order
// ---------------------------------------------------------------------------

void testAttackSkillAndDrRoll() {
	resetWorld();
	const auto shaman = spd::makeRef<mobs::Shaman::RedShaman>();

	checkEq(shaman->attackSkill(nullptr), 18, "Shaman attackSkill(null)");

	const int64_t seed = 0x5a3d401;
	// Java evaluates `super.drRoll() + Random.NormalIntRange(0, 6)` left to
	// right. Char::drRoll() itself consumes two draws (Barkskin's empty
	// range), so the qualified replay is the only faithful order.
	watabou::Random::pushGenerator(seed);
	const int32_t base = shaman->Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 6);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = shaman->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(got, base + extra,
	        "drRoll = Char::drRoll() then NormalIntRange(0,6)");
	checkEq(nextGot, nextExpected,
	        "drRoll consumes exactly the base and extra draws");
}

// ---------------------------------------------------------------------------
// 5. canAttack: melee reach or a clear MAGIC_BOLT line
// ---------------------------------------------------------------------------

void testCanAttack() {
	openLevel();
	const auto shaman = spd::makeRef<mobs::Shaman::RedShaman>();
	// Interior cells: Level::buildFlagMaps marks the outer ring solid and
	// Level::insideMap excludes it, so a bolt starting on cell 0 (the top-left
	// corner of an 8x8 level) has an empty path and collides with its source.
	shaman->pos = 9;  // (1,1)

	const auto adjacent = spd::makeRef<TestEnemy>();
	adjacent->pos = 10;
	check(shaman->canAttack(adjacent.get()),
	      "adjacent enemy is attackable via Mob::canAttack");

	// `far` is an empty macro in the Win32 headers, so the variable is
	// farEnemy (same for `near`, which this file does not use).
	const auto farEnemy = spd::makeRef<TestEnemy>();
	farEnemy->pos = 14;  // (6,1): five cells away, clear line
	actors::Actor::add(farEnemy);
	check(shaman->canAttack(farEnemy.get()),
	      "non-adjacent enemy on a clear MAGIC_BOLT line is attackable");

	// A char on the line stops the bolt before the target.
	const auto blocker = spd::makeRef<TestEnemy>();
	blocker->pos = 11;  // (3,1), between the shaman and farEnemy
	actors::Actor::add(blocker);
	check(!shaman->canAttack(farEnemy.get()),
	      "a char between shaman and enemy blocks the bolt, so canAttack "
	      "is false");
}

// ---------------------------------------------------------------------------
// 6. lootChance: 1/3 as likely per SHAMAN_WAND drop
// ---------------------------------------------------------------------------

void testLootChance() {
	resetWorld();
	const auto shaman = spd::makeRef<mobs::Shaman::RedShaman>();
	int& count = game::Dungeon::LimitedDrops::SHAMAN_WAND.count;
	const int saved = count;

	count = 0;
	check(shaman->lootChance() == 0.03f, "lootChance is 0.03 with no drops");
	count = 1;
	const float afterOne = shaman->lootChance();
	check(afterOne < 0.03f && afterOne > 0.0f,
	      "lootChance shrinks after one drop");
	count = 2;
	const float afterTwo = shaman->lootChance();
	check(afterTwo < afterOne, "lootChance shrinks again after two drops");

	// Exact formula: (float)Math.pow(1/3f, count) multiplied in.
	count = 3;
	const float factor = static_cast<float>(std::pow(
		static_cast<double>(1.0f / 3.0f), static_cast<double>(count)));
	check(shaman->lootChance() == 0.03f * factor,
	      "lootChance = base * (float)Math.pow(1/3f, count)");

	count = saved;
}

// ---------------------------------------------------------------------------
// 7. debuff: each subclass prolongs its own buff with its own DURATION
// ---------------------------------------------------------------------------

void checkProlonged(actors::Char& enemy, const char* buffName, float duration,
                    const char* what) {
	const spd::Ref<actors::buffs::Buff> buff = enemy.buff(buffName);
	check(buff != nullptr, what);
	if (buff != nullptr) {
		check(buff->cooldown() == duration,
		      "debuff duration is the buff's DURATION constant");
	}
}

void testDebuff() {
	resetWorld();
	{
		ExposedRedShaman shaman;
		const auto enemy = spd::makeRef<TestEnemy>();
		shaman.applyDebuff(enemy.get());
		checkProlonged(*enemy, kWeakness, 20.0f,
		               "RedShaman debuff attaches Weakness");
	}
	resetWorld();
	{
		ExposedBlueShaman shaman;
		const auto enemy = spd::makeRef<TestEnemy>();
		shaman.applyDebuff(enemy.get());
		checkProlonged(*enemy, kVulnerable, 20.0f,
		               "BlueShaman debuff attaches Vulnerable");
	}
	resetWorld();
	{
		ExposedPurpleShaman shaman;
		const auto enemy = spd::makeRef<TestEnemy>();
		shaman.applyDebuff(enemy.get());
		checkProlonged(*enemy, kHex, 30.0f,
		               "PurpleShaman debuff attaches Hex");
	}
}

// ---------------------------------------------------------------------------
// 8. doAttack: melee on adjacent, zap on the bolt line
// ---------------------------------------------------------------------------

void testDoAttackMelee() {
	openLevel();
	const auto shaman = spd::makeRef<mobs::Shaman::RedShaman>();
	shaman->pos = 0;
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 1;
	enemy->HP = 100;
	enemy->HT = 100;

	watabou::Random::pushGenerator(0x5a3e11e);
	const bool returned = shaman->doAttack(enemy.get());
	watabou::Random::popGenerator();

	check(returned, "adjacent doAttack returns Mob::doAttack's true");
	check(enemy->isAlive(), "adjacent enemy survives the melee hit");
	check(enemy->HP >= 90 && enemy->HP <= 95,
	      "adjacent enemy lost NormalIntRange(5,10) melee HP");
	check(enemy->buff(kWeakness) == nullptr,
	      "melee doAttack applies no shaman debuff");
	check(shaman->cooldown() == 1.0f,
	      "doAttack spends attackDelay() (1f with no Adrenaline)");
}

void testDoAttackZap() {
	openLevel();
	const auto shaman = spd::makeRef<mobs::Shaman::RedShaman>();
	// Interior cells, same reason as testCanAttack: the outer ring of a level
	// is solid and outside Level::insideMap, so a bolt cannot start or end there.
	shaman->pos = 9;  // (1,1)
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 14;  // (6,1): five cells away, clear line
	enemy->HP = 100;
	enemy->HT = 100;
	actors::Actor::add(enemy);
	// zap() reads this.enemy (Shaman.java:117), which the AI normally sets
	// before doAttack; aggro() is the public setter (Mob.java:922-927).
	shaman->aggro(enemy.get());

	// Find a seed whose bolt damage differs from the melee damageRoll, so the
	// HP loss proves which branch ran. Deterministic: both sequences are the
	// exact draws the two paths would consume.
	int64_t seed = 1;
	int32_t debuffRoll = 0;
	int32_t boltDmg = 0;
	int32_t meleeDmg = 0;
	while (seed < 10000) {
		watabou::Random::pushGenerator(seed);
		(void)watabou::Random::Float();  // hit: Float(attackSkill)
		(void)watabou::Random::Float();  // hit: Float(defenseSkill)
		debuffRoll = watabou::Random::Int(2);
		boltDmg = watabou::Random::NormalIntRange(6, 15);
		watabou::Random::popGenerator();

		// Char::attack draws the target's drRoll() BEFORE damageRoll().
		watabou::Random::pushGenerator(seed);
		(void)watabou::Random::Float();
		(void)watabou::Random::Float();
		(void)watabou::Random::NormalIntRange(0, 0);  // enemy drRoll
		meleeDmg = watabou::Random::NormalIntRange(5, 10);
		watabou::Random::popGenerator();

		if (boltDmg != meleeDmg) break;
		++seed;
	}
	check(seed < 10000, "found a seed that distinguishes bolt from melee");
	if (seed >= 10000) return;

	watabou::Random::pushGenerator(seed);
	const bool returned = shaman->doAttack(enemy.get());
	watabou::Random::popGenerator();

	check(returned, "bolt doAttack returns true (headless zap branch)");
	checkEq(100 - enemy->HP, boltDmg,
	        "non-adjacent doAttack dealt the bolt NormalIntRange(6,15), "
	        "not the melee damageRoll");
	check((enemy->buff(kWeakness) != nullptr) == (debuffRoll == 0),
	      "the Int(2)==0 coin flip controls the Weakness debuff");
	check(shaman->cooldown() == 1.0f, "zap spends 1f");
}

// ---------------------------------------------------------------------------
// 9. random(): the 0.4 / 0.8 thresholds
// ---------------------------------------------------------------------------

void testRandom() {
	resetWorld();
	const int64_t seed = 0x5a3a4d0;
	constexpr int kDraws = 256;

	std::vector<float> rolls;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) rolls.push_back(watabou::Random::Float());
	watabou::Random::popGenerator();

	bool mappingOk = true;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		const spd::Class* const cls = mobs::Shaman::random();
		const char* expected = rolls[static_cast<size_t>(i)] < 0.4f
		                           ? kRedName
		                           : (rolls[static_cast<size_t>(i)] < 0.8f
		                                  ? kBlueName
		                                  : kPurpleName);
		mappingOk = mappingOk && cls != nullptr &&
		            std::strcmp(cls->name, expected) == 0;
	}
	watabou::Random::popGenerator();
	check(mappingOk,
	      "Shaman::random maps Random.Float thresholds 0.4/0.8 to "
	      "Red/Blue/Purple");
}

// ---------------------------------------------------------------------------
// 10. Registry round-trips for the three '$' names
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the Shaman TU into this link: its static registrations live there,
	// and nothing else references a Shaman symbol at link time. A static
	// library drops unreferenced TUs.
	const auto probe = spd::makeRef<mobs::Shaman::RedShaman>();
	(void)probe;

	const char* const names[] = {kRedName, kBlueName, kPurpleName};
	for (const char* name : names) {
		spd::Bundlable* const raw = spd::newInstance(name);
		check(raw != nullptr, "Shaman subclass is registered");
		if (raw == nullptr) continue;
		auto* const asMob = static_cast<mobs::Mob*>(raw);
		check(std::strcmp(asMob->javaClassName(), name) == 0,
		      "registry built the Shaman subclass");
	}

	spd::Bundlable* const raw = spd::newInstance(kRedName);
	if (raw == nullptr) return;
	auto* const red = static_cast<mobs::Shaman::RedShaman*>(raw);
	red->maxLvl = 42;

	// putBundlable writes __className; get() resolves it through the table.
	spd::Bundle parent;
	parent.putBundlable("mob", red);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "RedShaman registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	checkEq(static_cast<mobs::Mob*>(raw2)->maxLvl, 42,
	        "RedShaman bundle field round-trips");
	checkEq(static_cast<mobs::Mob*>(raw2)->HT, 35, "RedShaman bundle HT");
}

// ---------------------------------------------------------------------------
// Fatal case: doAttack(null) refuses (re-exec)
// ---------------------------------------------------------------------------

void caseDoAttackNullEnemy() {
	openLevel();
	const auto shaman = spd::makeRef<mobs::Shaman::RedShaman>();
	shaman->doAttack(nullptr);
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"do-attack-null-enemy", caseDoAttackNullEnemy},
};

// -- re-exec plumbing (same shape as tests/mobs/test_dm100.cpp) --------------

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
		// Never rc > 0: Windows aborts can return negative NTSTATUS values.
		const bool died =
			rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-24s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testDefaults();
	testDamageRoll();
	testAttackSkillAndDrRoll();
	testCanAttack();
	testLootChance();
	testDebuff();
	testDoAttackMelee();
	testDoAttackZap();
	testRandom();
	testRegistryRoundTrip();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	g_failures += runParent(exe);

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
