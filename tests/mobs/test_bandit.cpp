// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bandit.
//
// WHAT THIS PINS (Bandit.java v4.0.3, 61 lines)
//  1. The instance initializer (:38-43) layered on Thief's: HP/HT 20,
//     defenseSkill 12, EXP 5, maxLvl 11, ENEMY alignment and UNDEAD from the
//     Thief constructor; then BanditSprite replaces ThiefSprite and
//     lootChance 1f replaces Thief's 0.03f. The single Thief constructor RNG
//     draw (Random.oneOf over RING, ARTIFACT) is replayed exactly.
//  2. lootChance(): 1f * (float)Math.pow(1/3f, THEIF_MISC.count), i.e. the
//     guaranteed first drop divided by 3 for every later one.
//  3. The shadowed `item` field (:36): Bandit::item hides Thief::item, so
//     Thief's inherited speed()/storeInBundle() keep reading Thief::item.
//  4. attackProc() on a non-hero enemy (inherited Thief behaviour).
//  5. Registry round-trip through spd::newInstance and the dotted class name.
//
// REFUSALS (fatal, so they run in a re-executed child, never in-process):
//  * Bandit::steal() delegates to Thief::steal() first, which refuses because
//    Belongings::randomUnequipped is unported.
//  * The tail after a successful steal needs Blindness (unported) and
//    Dungeon.observe() (a loud stub).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#include "MobFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bandit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Thief.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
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

const char* const kBanditName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bandit";
const char* const kBanditSprite =
	"com.shatteredpixel.shatteredpixeldungeon.sprites.BanditSprite";
const char* const kGoldName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Gold";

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

int32_t bits(float f) {
	int32_t b;
	std::memcpy(&b, &f, sizeof(b));
	return b;
}

void checkBits(float got, int32_t wantBits, const char* what) {
	++g_checks;
	if (bits(got) != wantBits) {
		std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
		             static_cast<unsigned>(bits(got)),
		             static_cast<unsigned>(wantBits));
		++g_failures;
	}
}

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, no limited drops, the default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	watabou::Random::resetGenerators();
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults (the Java instance initializer)
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const int64_t seed = 0x7a1e5eed;

	// Thief's constructor consumes exactly one Int(2) for
	// Random.oneOf(RING, ARTIFACT); Bandit adds no draw of its own.
	watabou::Random::pushGenerator(seed);
	const int32_t expectedIdx = watabou::Random::Int(2);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const auto bandit = spd::makeRef<mobs::Bandit>();
	watabou::Random::popGenerator();

	// Inherited from Thief's initializer, untouched by Bandit.
	checkEq(bandit->HP, 20, "Bandit HP");
	checkEq(bandit->HT, 20, "Bandit HT");
	checkEq(bandit->defenseSkill_, 12, "Bandit defenseSkill field");
	checkEq(bandit->EXP, 5, "Bandit EXP");
	checkEq(bandit->maxLvl, 11, "Bandit maxLvl");
	check(bandit->state == bandit->SLEEPING,
	      "Bandit starts SLEEPING (Mob's constructor)");
	check(bandit->properties().contains(actors::Char::Property::UNDEAD),
	      "Bandit has the UNDEAD property");
	check(bandit->alignment == actors::Char::Alignment::ENEMY,
	      "Bandit alignment ENEMY (Mob's constructor)");

	// Bandit's own initializer.
	check(bandit->spriteClass != nullptr &&
	          std::strcmp(bandit->spriteClass, kBanditSprite) == 0,
	      "Bandit spriteClass is BanditSprite");
	checkBits(bandit->lootChance_, bits(1.0f),
	          "Bandit lootChance field is the guaranteed 1f");
	check(bandit->loot == nullptr, "Bandit keeps the Class loot slot null");
	check(bandit->lootCategory.has_value(), "Bandit drew a loot category");
	if (bandit->lootCategory.has_value()) {
		const items::Generator::Category cat = *bandit->lootCategory;
		const items::Generator::Category want =
			expectedIdx == 0 ? items::Generator::Category::RING
			                 : items::Generator::Category::ARTIFACT;
		checkEq(static_cast<long long>(cat), static_cast<long long>(want),
		        "lootCategory replays Thief's Random.oneOf(RING, ARTIFACT)");
	}

	// Both fields start null; they are distinct objects.
	check(bandit->item == nullptr, "Bandit::item starts null");
	check(static_cast<const mobs::Thief&>(*bandit).item == nullptr,
	      "Thief::item starts null");

	check(std::strcmp(bandit->javaClassName(), kBanditName) == 0,
	      "Bandit javaClassName");
}

// ---------------------------------------------------------------------------
// 2. lootChance
// ---------------------------------------------------------------------------

void testLootChance() {
	resetWorld();
	const auto bandit = spd::makeRef<mobs::Bandit>();
	int& count = game::Dungeon::LimitedDrops::THEIF_MISC.count;
	const int saved = count;

	for (int n = 0; n <= 3; ++n) {
		count = n;
		// Java: super.lootChance() * (float)Math.pow(1/3f, count), with
		// Bandit's super.lootChance() == 1f (Thief's field was overwritten).
		const float expected = 1.0f * static_cast<float>(std::pow(
		                                 static_cast<double>(1.0f / 3.0f),
		                                 static_cast<double>(n)));
		checkBits(bandit->lootChance(), bits(expected),
		          n == 0 ? "lootChance with no THEIF_MISC drops"
		                 : "lootChance scales by 1/3 per THEIF_MISC drop");

		// Each drop makes future drops 1/3 as likely (the Java comment).
		if (n > 0) check(bandit->lootChance() < 1.0f, "lootChance shrinks");
	}

	// Bandit's guaranteed base is not Thief's 0.03f.
	count = 0;
	checkBits(bandit->lootChance(), bits(1.0f),
	          "lootChance at count 0 is exactly 1f");

	count = saved;
}

// ---------------------------------------------------------------------------
// 3. The shadowed item field
// ---------------------------------------------------------------------------

void testItemShadow() {
	resetWorld();
	const auto bandit = spd::makeRef<mobs::Bandit>();
	mobs::Thief& asThief = *bandit;
	mobs::Mob& asMob = *bandit;

	// Setting Bandit's field does not touch Thief's.
	bandit->item = spd::makeRef<items::Gold>();
	check(bandit->item != nullptr &&
	          std::strcmp(bandit->item->javaClassName(), kGoldName) == 0,
	      "Bandit::item holds the Gold instance");
	check(asThief.item == nullptr,
	      "Bandit::item does not touch Thief::item");

	// Thief::speed() reads Thief::item, which is still null.
	checkBits(bandit->speed(), bits(asMob.Mob::speed()),
	          "speed ignores Bandit::item (Thief::speed reads Thief::item)");

	// The inherited save method also reads Thief::item only.
	{
		spd::Bundle bundle;
		bandit->storeInBundle(bundle);
		check(!bundle.contains("item"),
		      "inherited storeInBundle writes Thief::item (null)");
	}

	// Setting Thief's field drives the inherited behaviour.
	asThief.item = spd::makeRef<items::Gold>();
	const float base = asMob.Mob::speed();
	checkBits(bandit->speed(), bits((5.0f * base) / 6.0f),
	          "speed sees Thief::item through the base field");
	check(bandit->item != nullptr, "Bandit::item is still the first Gold");
	{
		spd::Bundle bundle;
		bandit->storeInBundle(bundle);
		check(bundle.contains("item"),
		      "inherited storeInBundle writes Thief::item");
	}
}

// ---------------------------------------------------------------------------
// 4. attackProc on a non-hero enemy
// ---------------------------------------------------------------------------

void testAttackProcNonHero() {
	resetWorld();
	const auto bandit = spd::makeRef<mobs::Bandit>();
	TestEnemy enemy;
	enemy.pos = 3;

	checkEq(bandit->attackProc(&enemy, 7), 7,
	        "attackProc on a non-hero returns Char::attackProc's damage");

	// Bandit::item is invisible to Thief::attackProc (it reads Thief::item).
	bandit->item = spd::makeRef<items::Gold>();
	checkEq(bandit->attackProc(&enemy, 7), 7,
	        "attackProc with Bandit::item still returns the damage");
}

// ---------------------------------------------------------------------------
// 5. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the Bandit TU into this link: its static registration lives there.
	const auto probe = spd::makeRef<mobs::Bandit>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kBanditName);
	check(raw != nullptr, "Bandit is registered");
	if (raw == nullptr) return;

	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), kBanditName) == 0,
	      "registry built the Bandit");
	auto* const bandit = static_cast<mobs::Bandit*>(asMob);
	bandit->maxLvl = 42;
	bandit->item = spd::makeRef<items::Gold>();

	// putBundlable writes __className; get() resolves it through the table.
	spd::Bundle parent;
	parent.putBundlable("mob", bandit);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "Bandit registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::Mob*>(raw2);
	checkEq(restored->maxLvl, 42, "Bandit bundle field round-trips");
	checkEq(restored->HT, 20, "Bandit bundle HT");
	check(std::strcmp(restored->javaClassName(), kBanditName) == 0,
	      "restored Bandit javaClassName");
}

// ---------------------------------------------------------------------------
// 6. steal() refusal, in a re-executed child
// ---------------------------------------------------------------------------

// Frees the protected steal() the way a Java test in the same package would.
class TestBandit : public mobs::Bandit {
public:
	using Bandit::steal;
};

void caseSteal() {
	resetWorld();
	const auto bandit = spd::makeRef<TestBandit>();
	const auto hero = spd::makeRef<actors::hero::Hero>();
	// Thief::steal refuses (Belongings::randomUnequipped is unported) before
	// the Blindness/Poison/Cripple tail is reached.
	bandit->steal(*hero);
}

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"steal", caseSteal},
};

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

void testStealRefusal() {
	const std::string exe = selfExePath();
	check(!exe.empty(), "locate this binary for the steal subprocess");
	if (exe.empty()) return;

	const std::string cmd = "\"" + exe + "\" steal";
	const int rc = std::system(cmd.c_str());
	// -1 means the child could not even be launched, which is not an abort.
	// On Windows an aborted child yields a negative NTSTATUS exit code
	// (0xc0000409 as a signed int), so compare against 0 instead of rc > 0.
	const bool died = rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
	check(died, "Bandit::steal aborts in the child (Thief::steal refuses)");
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testDefaults();
	testLootChance();
	testItemShadow();
	testAttackProcNonHero();
	testRegistryRoundTrip();
	testStealRefusal();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
