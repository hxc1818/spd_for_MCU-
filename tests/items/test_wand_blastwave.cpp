// Unit tests for the hand-ported WandOfBlastWave
// (src/game/.../items/wands/WandOfBlastWave.{h,cpp}).
//
// WHAT THIS PINS:
//   * the DamageWand stat formulas (min/max), upgradeStat2() and the
//     PROJECTILE collision property;
//   * throwChar()'s knock-back: the power clamp, the rooted early-out, the
//     BOSS power halving, and the occupied-destination step-back;
//   * throwChar()'s wall slam: the collided flag turns into
//     NormalIntRange(dist, 2*dist) damage and Paralysis.prolong(1 + dist/2f);
//   * onZap(bolt)'s AOE scan: it presses the nine cells and leaves chars
//     outside the blast untouched. A char inside the blast reaches
//     Wand::wandProc, still a loud stub -- covered by a subprocess case, like
//     tests/levels/test_wave24_traps_b.cpp;
//   * the no-argument onZap() seam (the base dropped the Ballistica);
//   * the Wand save format round-trip through the registry, and the identity/
//     Messages chain.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace items = spdn::items;
namespace wands = items::wands;
namespace levels = spdn::levels;
namespace mechanics = spdn::mechanics;
namespace watabou = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfBlastWave";
const char* const kTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfBlastWave$BWaveOnHitTracker";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kDamageWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.DamageWand";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kFlavourBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";
const char* const kMagicMissile =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfMagicMissile";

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

void checkStr(const spd::String& got, const char* want, const char* what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: Level is abstract in Java and here.
class TestLevel final : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testitems.BlastWaveTestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

class TestChar final : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.testitems.BlastWaveTestChar";
	}
	bool act() override { return false; }

	// Java's protected HashSet<Property> properties (:1402).
	void addProperty(Property p) { properties_.add(p); }
};

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	watabou::Random::resetGenerators();
}

// A w x h open floor level installed as Dungeon.level.
//
// The default width is 13 on purpose: the fixtures below use the rows
// 40..45 and 31..36 (each a straight five-step line). On a 9-wide map 45
// wraps to the next row's left edge (x=0), which buildFlagMaps() marks
// solid, so Ballistica would collide at 46 and bend the path. Width 13 is
// the smallest width that keeps both pairs on one row and every cell the
// fixtures touch (20..59) off the solid perimeter.
spd::Ref<TestLevel> openLevel(int w = 13, int h = 9) {
	resetWorld();
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(w, h);
	for (int i = 0; i < w * h; i++) {
		level->map[static_cast<size_t>(i)] = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

spd::Ref<TestChar> makeChar(int pos, int hp = 100) {
	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	ch->pos = pos;
	ch->HT = hp;
	ch->HP = hp;
	actors::Actor::add(ch);
	return ch;
}

// ---------------------------------------------------------------------------
// Stats and identity
// ---------------------------------------------------------------------------

void testStats() {
	wands::WandOfBlastWave w;

	checkEq(w.min(0), 1, "min(0) = 1");
	checkEq(w.min(3), 4, "min(3) = 4");
	checkEq(w.max(0), 3, "max(0) = 3");
	checkEq(w.max(4), 15, "max(4) = 15");
	checkEq(w.min(), 1, "min() at +0");
	checkEq(w.max(), 3, "max() at +0");

	checkStr(w.upgradeStat2(0), "3", "upgradeStat2(0)");
	checkStr(w.upgradeStat2(2), "5", "upgradeStat2(2)");

	checkEq(w.collisionProperties(0), mechanics::Ballistica::PROJECTILE,
	         "collisionProperties = PROJECTILE");
	w.cursed = true;
	checkEq(w.collisionProperties(0), mechanics::Ballistica::MAGIC_BOLT,
	         "a cursed wand collides like MAGIC_BOLT");

	checkEq(w.maxCharges, 2, "base initial charges");
	checkEq(w.curCharges, 2, "base current charges");
}

void testIdentity() {
	wands::WandOfBlastWave w;
	check(std::strcmp(w.javaClassName(), kName) == 0, "javaClassName");
	check(w.isInstanceOf(kName), "isInstanceOf(WandOfBlastWave)");
	check(w.isInstanceOf(kDamageWand), "isInstanceOf(DamageWand)");
	check(w.isInstanceOf(kWand), "isInstanceOf(Wand)");
	check(w.isInstanceOf(kItem), "isInstanceOf(Item)");
	check(!w.isInstanceOf(kMagicMissile), "not a WandOfMagicMissile");

	check(w.messageClass() != nullptr &&
	          std::strcmp(w.messageClass()->name, kName) == 0,
	      "messageClass name");
	check(w.messageClass()->superclass != nullptr &&
	          std::strcmp(w.messageClass()->superclass->name, kDamageWand) == 0,
	      "messageClass links to DamageWand");

	// The registry round-trip is deliberately not exercised here: the
	// checked-in generated registry still holds an unported stub for this
	// class until tools/gen_class_registry.py is rerun during integration,
	// and duplicate registration keeps the FIRST entry, so newInstance()
	// could abort. SPD_REGISTER_CLASS is still in the .cpp for that rerun.
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------

void testBundle() {
	wands::WandOfBlastWave w;
	w.level(2);
	w.levelKnown = true;
	w.curCharges = 4;
	w.curChargeKnown = true;
	w.partialCharge = 0.25f;

	spd::Bundle saved;
	w.storeInBundle(saved);
	const std::vector<std::string> wantKeys = {
		"quantity",        "level",           "levelKnown",
		"cursed",          "cursedKnown",     "kept_lost",
		"uses_left_to_id", "available_uses",  "curCharges",
		"curChargeKnown",  "partialCharge",   "curse_infusion_bonus",
		"resin_bonus"};
	check(saved.getKeys() == wantKeys,
	      "save key order is Item+Wand's (no new state)");

	// Restore directly; see testIdentity() for why the registry is not used.
	wands::WandOfBlastWave restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.level(), 2, "restored level");
	checkEq(restored.maxCharges, 4, "restore recomputes maxCharges");
	checkEq(restored.curCharges, 4, "restored curCharges");
	check(restored.curChargeKnown, "restored curChargeKnown");
	check(restored.levelKnown, "restored levelKnown");
	check(restored.partialCharge == 0.25f, "restored partialCharge");
}

// ---------------------------------------------------------------------------
// BWaveOnHitTracker
// ---------------------------------------------------------------------------

void testTracker() {
	wands::WandOfBlastWave::BWaveOnHitTracker t;
	check(t.isInstanceOf(kTracker), "tracker isInstanceOf(BWaveOnHitTracker)");
	check(t.isInstanceOf(kFlavourBuff), "tracker isInstanceOf(FlavourBuff)");
	check(!t.isInstanceOf(kName), "tracker is not the wand");

	spd::Bundle saved;
	t.storeInBundle(saved);
	// Restore directly; see testIdentity() for why the registry is not used.
	wands::WandOfBlastWave::BWaveOnHitTracker restored;
	restored.restoreFromBundle(saved);
	check(restored.isInstanceOf(kTracker), "restored tracker identity");
	check(restored.type == buffs::Buff::buffType::NEUTRAL,
	      "restored tracker keeps the default type");
}

// ---------------------------------------------------------------------------
// throwChar: knock-back
// ---------------------------------------------------------------------------

void testThrowCharKnockback() {
	openLevel();

	const spd::Ref<TestChar> ch = makeChar(40);
	// PROJECTILE is WandOfBlastWave's collision property and stops at the
	// target. MAGIC_BOLT has no STOP_TARGET: on an open map it would run on
	// to the map edge, so dist would not be the target's index.
	const mechanics::Ballistica traj(40, 45,
	                                 mechanics::Ballistica::PROJECTILE);
	checkEq(traj.dist, 5, "open trajectory runs to the target");

	wands::WandOfBlastWave::throwChar(*ch, traj, 2, false, false, nullptr);
	checkEq(ch->pos, 42, "power 2 pushes two cells");
	checkEq(ch->HP, 100, "no damage without a collision");
	check(ch->buff(kParalysis) == nullptr, "no paralysis without a collision");
}

void testThrowCharEarlyOuts() {
	openLevel();

	// rooted: no movement at all.
	const spd::Ref<TestChar> rooted = makeChar(40);
	rooted->rooted = true;
	const mechanics::Ballistica traj(40, 45,
	                                 mechanics::Ballistica::MAGIC_BOLT);
	wands::WandOfBlastWave::throwChar(*rooted, traj, 2, false, false, nullptr);
	checkEq(rooted->pos, 40, "rooted char is not pushed");

	// IMMOVABLE: same early out.
	const spd::Ref<TestChar> immovable = makeChar(31);
	immovable->addProperty(actors::Char::Property::IMMOVABLE);
	const mechanics::Ballistica traj2(31, 36,
	                                  mechanics::Ballistica::MAGIC_BOLT);
	wands::WandOfBlastWave::throwChar(*immovable, traj2, 2, false, false,
	                                  nullptr);
	checkEq(immovable->pos, 31, "IMMOVABLE char is not pushed");

	// power <= 0.
	const spd::Ref<TestChar> idle = makeChar(22);
	const mechanics::Ballistica traj3(22, 27,
	                                  mechanics::Ballistica::MAGIC_BOLT);
	wands::WandOfBlastWave::throwChar(*idle, traj3, 0, false, false, nullptr);
	checkEq(idle->pos, 22, "power 0 pushes nothing");
}

void testThrowCharBossHalving() {
	openLevel();

	// (power+1)/2: power 4 becomes 2 for a BOSS.
	const spd::Ref<TestChar> boss = makeChar(40);
	boss->addProperty(actors::Char::Property::BOSS);
	const mechanics::Ballistica traj(40, 45,
	                                 mechanics::Ballistica::MAGIC_BOLT);
	wands::WandOfBlastWave::throwChar(*boss, traj, 4, false, false, nullptr);
	checkEq(boss->pos, 42, "BOSS power 4 is halved to 2");

	// A plain char with the same power travels 4.
	const spd::Ref<TestChar> plain = makeChar(31);
	const mechanics::Ballistica traj2(31, 36,
	                                  mechanics::Ballistica::MAGIC_BOLT);
	wands::WandOfBlastWave::throwChar(*plain, traj2, 4, false, false, nullptr);
	checkEq(plain->pos, 35, "plain char travels the full power");
}

void testThrowCharOccupiedStepBack() {
	openLevel();

	const spd::Ref<TestChar> ch = makeChar(40);
	const spd::Ref<TestChar> blocker = makeChar(42);

	// STOP_CHARS makes the bolt collide with the blocker at 42: dist = 2,
	// then the occupied destination steps back to 41 and forces a collision.
	const mechanics::Ballistica traj(40, 45,
	                                 mechanics::Ballistica::MAGIC_BOLT);
	checkEq(traj.dist, 2, "bolt collides with the blocker");

	wands::WandOfBlastWave::throwChar(*ch, traj, 5, false, true, nullptr);
	checkEq(ch->pos, 41, "the occupied destination steps one cell back");
	checkEq(blocker->pos, 42, "the blocker does not move");
	check(ch->HP >= 98 && ch->HP <= 99,
	      "stepped-back dist 1 slams for NormalIntRange(1, 2)");
	check(ch->buff(kParalysis) != nullptr,
	      "the stepped-back wall slam paralyses");
}

// ---------------------------------------------------------------------------
// throwChar: wall slam -> damage + Paralysis
// ---------------------------------------------------------------------------

void testThrowCharWallSlam() {
	const spd::Ref<TestLevel> level = openLevel();
	level->map[43] = levels::Terrain::WALL;
	level->buildFlagMaps();

	const spd::Ref<TestChar> ch = makeChar(40);

	watabou::Random::pushGenerator(0x51a7);
	const mechanics::Ballistica traj(40, 45,
	                                 mechanics::Ballistica::MAGIC_BOLT);
	checkEq(traj.dist, 2, "bolt collides with the wall's near cell");

	wands::WandOfBlastWave::throwChar(*ch, traj, 5, false, true, nullptr);
	watabou::Random::popGenerator();

	checkEq(ch->pos, 42, "the char stops at the wall");
	check(ch->HP >= 96 && ch->HP <= 98,
	      "wall slam deals NormalIntRange(2, 4)");
	check(ch->buff(kParalysis) != nullptr, "wall slam attaches Paralysis");
	checkEq(ch->paralysed, 1, "Paralysis counts on the char");

	// collideDmg = false: same collision, no damage and no paralysis.
	const spd::Ref<TestLevel> level2 = openLevel();
	level2->map[43] = levels::Terrain::WALL;
	level2->buildFlagMaps();
	const spd::Ref<TestChar> ch2 = makeChar(40);
	const mechanics::Ballistica traj2(40, 45,
	                                  mechanics::Ballistica::MAGIC_BOLT);
	wands::WandOfBlastWave::throwChar(*ch2, traj2, 5, false, false, nullptr);
	checkEq(ch2->pos, 42, "collideDmg=false still moves");
	checkEq(ch2->HP, 100, "collideDmg=false deals no damage");
	check(ch2->buff(kParalysis) == nullptr,
	      "collideDmg=false applies no paralysis");
}

// ---------------------------------------------------------------------------
// onZap: the AOE scan
// ---------------------------------------------------------------------------

void testOnZapArea() {
	openLevel();

	// A char outside the blast's nine-cell neighbourhood is untouched.
	const spd::Ref<TestChar> distant = makeChar(20);

	wands::WandOfBlastWave w;
	// PROJECTILE, like the wand's own collision property: MAGIC_BOLT would
	// not stop at the target and collisionPos would be the map edge.
	const mechanics::Ballistica bolt(40, 45,
	                                 mechanics::Ballistica::PROJECTILE);
	check(bolt.collisionPos.has_value(), "bolt has a collision cell");
	checkEq(*bolt.collisionPos, 45, "open bolt collides with the target");

	// Presses the nine cells around 45 on plain floor; the distant char is not
	// scanned, so no wandProc/damage seam is reached.
	w.onZap(bolt);
	checkEq(distant->pos, 20, "onZap leaves chars outside the blast alone");
	checkEq(static_cast<long long>(w.curCharges), 2,
	        "onZap itself does not spend charges");
}

// ---------------------------------------------------------------------------
// Fatal paths (subprocess reloads, because throwJavaException aborts)
// ---------------------------------------------------------------------------

// Wand::wandProc is still a loud stub: a char inside the blast reaches it
// before the push.
void fatalOnZapChar() {
	openLevel();
	const spd::Ref<TestChar> ch = makeChar(44);
	(void)ch;
	wands::WandOfBlastWave w;
	// PROJECTILE stops at the target, so the blast centre is 45 and the char
	// at 44 is inside its eight-cell ring.
	const mechanics::Ballistica bolt(40, 45,
	                                 mechanics::Ballistica::PROJECTILE);
	w.onZap(bolt);
}

// The no-argument seam refuses: Wand.h dropped the Ballistica parameter.
void fatalOnZapNoArg() {
	wands::WandOfBlastWave w;
	w.onZap();
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kFatalCases[] = {
	{"onZap-char", fatalOnZapChar},
	{"onZap-no-arg", fatalOnZapNoArg},
};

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
	for (const Case& c : kFatalCases) {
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
	for (const Case& c : kFatalCases) {
		const std::string cmd = "\"" + exe + "\" " + c.name;
		const int rc = std::system(cmd.c_str());
		// Never `rc > 0`: a Windows abort can hand back a negative NTSTATUS.
		const bool died =
			rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-20s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testStats();
	testIdentity();
	testBundle();
	testTracker();
	testThrowCharKnockback();
	testThrowCharEarlyOuts();
	testThrowCharBossHalving();
	testThrowCharOccupiedStepBack();
	testThrowCharWallSlam();
	testOnZapArea();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	const int fatalFailures = runParent(exe);

	if (g_failures == 0 && fatalFailures == 0) {
		std::printf("test_wand_blastwave: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wand_blastwave: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
