// Unit tests for the Wave 29A elemental beam wands:
//   * WandOfCorrosion
//     (src/game/.../items/wands/WandOfCorrosion.{h,cpp});
//   * WandOfDisintegration (.../WandOfDisintegration.{h,cpp});
//   * WandOfFrost (.../WandOfFrost.{h,cpp}) with its nested FrostProc;
//   * WandOfPrismaticLight (.../WandOfPrismaticLight.{h,cpp}).
//
// WHAT THIS PINS
//   1. construction/identity/stats of all four wands and their
//      collision-properties bitmasks;
//   2. the stat/description formulas: corrosion's statsDesc and
//      upgradeStat1/2, disintegration's distance() and beam damage level,
//      frost's Chill-scaled damage and Chill duration, prismatic light's
//      upgradeStat2/3 (with and without the Darkness challenge);
//   3. the zap effects that are reachable without Wand::wandProc(): the
//      CorrosiveGas seed, the penetrating beam's terrain destruction, the
//      Fire clearing and the Light prolong;
//   4. the MagesStaff onHit procs: Ooze for corrosion, the delayed FrostProc
//      for frost, Cripple for prismatic light;
//   5. the affectMap/affectTarget halves of prismatic light (mapped cells,
//      secret discovery, plain vs demonic damage);
//   6. bundle round-trips for all four wands and for FrostProc.
//
// Things that abort in this build are not driven: Wand::wandProc(), the
// DamageWand damage stub (probes override damageRoll(int)), the unported
// visual/audio tail, and Dungeon::observe() (its test hook is installed where
// the wand calls it).
//
// All actors stand on interior cells of a 13x9 open map. No gtest, no
// exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// Rule order: java_string/java_list before java_math.
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfCorrosion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfDisintegration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfPrismaticLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace wands = spdn::items::wands;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace levels = spdn::levels;
namespace mechanics = spdn::mechanics;
namespace watabou = spd::game::com::watabou::utils;

const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kDamageWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.DamageWand";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";

const char* const kCorrosionWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorrosion";
const char* const kDisintegrationWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfDisintegration";
const char* const kFrostWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfFrost";
const char* const kPrismaticWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfPrismaticLight";

const char* const kFrostProc =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfFrost$FrostProc";
const char* const kCorrosiveGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kChill =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kFrost =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kLight =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Light";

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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got > want ? got - want : want - got;
	if (diff > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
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

// The smallest concrete Level: a w x h open floor (duplicated in every suite
// because check_includes forbids `../` includes).
class Wave29TestLevel final : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave29TestLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) {
			tile = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A plain Char that only exists so Actor.findChar() can report its cell.
class TestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave29TestChar";
	}
	bool act() override { return false; }

	// Char's protected properties set (:1402), for the demonic/undead test.
	void addProperty(Property p) { properties_.add(p); }
};

// Chill with a public cooldown setter (Actor::postpone is protected).
class TestChill : public buffs::Chill {
public:
	void setCooldown(float turns) { postpone(turns); }
};

class CorrosionProbe : public wands::WandOfCorrosion {
public:
	// Item::buffedLvl() refuses once Dungeon.hero exists; the wand level is
	// the whole answer with no charger attached.
	int buffedLvl() override { return level(); }
};

class DisintegrationProbe : public wands::WandOfDisintegration {
public:
	using wands::WandOfDisintegration::beamDamageLevel;
	using wands::WandOfDisintegration::distance;

	int buffedLvl() override { return level(); }
};

class FrostProbe : public wands::WandOfFrost {
public:
	using wands::WandOfFrost::chillDuration;
	using wands::WandOfFrost::chillScaledDamage;

	static constexpr int32_t kDamage = 10;

	int buffedLvl() override { return level(); }
	int damageRoll(int32_t lvl) override {
		(void)lvl;
		return kDamage;
	}
};

class PrismaticProbe : public wands::WandOfPrismaticLight {
public:
	using wands::WandOfPrismaticLight::affectMap;
	using wands::WandOfPrismaticLight::affectTarget;

	int buffedLvl() override { return level(); }

	int damageRoll(int32_t lvl) override {
		(void)lvl;
		return kDamage;
	}

	static constexpr int32_t kDamage = 10;

	static void setCurUser(actors::hero::Hero* hero) { curUser = hero; }
	static void clearCurUser() { curUser = nullptr; }
};

spd::Ref<Wave29TestLevel> g_level;
spd::Ref<actors::hero::Hero> g_hero;
actors::Char* g_heroChar = nullptr;
int32_t g_challenges = 0;
int g_observeCalls = 0;

int32_t challengesProvider() {
	return g_challenges;
}

actors::Char* heroProvider() {
	return g_heroChar;
}

void observeHook() {
	++g_observeCalls;
}

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::setObserveHookForTest(nullptr);
	spdn::Challenges::setChallengesProvider(nullptr);
	PrismaticProbe::clearCurUser();
	g_heroChar = nullptr;
	g_hero = nullptr;
	g_level = nullptr;
	g_challenges = 0;
	g_observeCalls = 0;
	watabou::Random::resetGenerators();
}

void openLevel() {
	resetWorld();
	g_level = spd::makeRef<Wave29TestLevel>();
	g_level->open(13, 9);
	// discoverable is allocated lazily by cleanWalls() in the game; the
	// wand tests index it directly.
	g_level->discoverable.assign(g_level->length(), 0);
	spdn::Dungeon::level = g_level;
}

int cell(int x, int y) {
	return x + y * 13;
}

spd::Ref<actors::hero::Hero> installHero() {
	g_hero = spd::makeRef<actors::hero::Hero>();
	spdn::Dungeon::hero = g_hero;
	g_heroChar = g_hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	return g_hero;
}

std::vector<std::string> wandSaveKeys() {
	return {"quantity",          "level",           "levelKnown",
	        "cursed",            "cursedKnown",     "kept_lost",
	        "uses_left_to_id",   "available_uses",  "curCharges",
	        "curChargeKnown",    "partialCharge",   "curse_infusion_bonus",
	        "resin_bonus"};
}

// The shared Wand save format: Item's keys plus Wand's seven, no new state.
void checkWandBundle(wands::Wand& wand, const char* className) {
	wand.level(2);
	wand.levelKnown = true;
	wand.curCharges = 3;
	wand.curChargeKnown = true;
	wand.partialCharge = 0.25f;

	spd::Bundle saved;
	wand.storeInBundle(saved);
	check(saved.getKeys() == wandSaveKeys(),
	      "save keys are Item's plus Wand's seven");

	saved.putString("__className", className);
	spd::Bundle parent;
	parent.putBundle("it", saved);
	spd::Bundlable* const raw = parent.get("it");
	check(raw != nullptr, "Bundle.get restores through the registry");
	if (raw == nullptr) {
		return;
	}
	const spd::Ref<wands::Wand> restored(static_cast<wands::Wand*>(raw));
	checkEq(restored->level(), 2, "restored level");
	checkEq(restored->maxCharges, 4, "restore recomputes maxCharges");
	checkEq(restored->curCharges, 3, "restored curCharges");
	check(restored->curChargeKnown, "restored curChargeKnown");
	checkNear(restored->partialCharge, 0.25f, "restored partialCharge");
}

// ---------------------------------------------------------------------------
// WandOfCorrosion
// ---------------------------------------------------------------------------

void testCorrosionStats() {
	openLevel();

	const spd::Ref<wands::WandOfCorrosion> wand =
		spd::makeRef<wands::WandOfCorrosion>();
	check(std::strcmp(wand->javaClassName(), kCorrosionWand) == 0,
	      "WandOfCorrosion javaClassName");
	check(wand->isInstanceOf(kCorrosionWand), "isInstanceOf itself");
	check(wand->isInstanceOf(kWand), "isInstanceOf Wand");
	check(wand->isInstanceOf(kItem), "isInstanceOf Item");
	check(!wand->isInstanceOf(kDamageWand),
	      "WandOfCorrosion is not a DamageWand");

	checkEq(wand->collisionProperties(0),
	        mechanics::Ballistica::STOP_TARGET |
	            mechanics::Ballistica::STOP_SOLID,
	        "collision properties are STOP_TARGET | STOP_SOLID");

	checkStr(wand->upgradeStat1(0), "2", "upgradeStat1(0)");
	checkStr(wand->upgradeStat1(3), "5", "upgradeStat1(3)");
	checkStr(wand->upgradeStat2(0), "1x", "upgradeStat2(0)");
	checkStr(wand->upgradeStat2(3), "1.6x", "upgradeStat2(3)");
	checkStr(wand->upgradeStat2(5), "2x", "upgradeStat2(5)");

	const spd::String desc = wand->statsDesc();
	check(!desc.isEmpty(), "statsDesc has text");
	checkStr(desc,
	         spdn::messages::Messages::get(wand->messageClass(), "stats_desc",
	                                       2).c_str(),
	         "unidentified statsDesc uses the level-0 strength");

	wand->levelKnown = true;
	wand->level(3);
	checkStr(wand->statsDesc(),
	         spdn::messages::Messages::get(wand->messageClass(), "stats_desc",
	                                       5).c_str(),
	         "identified statsDesc uses 2+buffedLvl");
}

void testCorrosionZapSeedsGas() {
	openLevel();

	CorrosionProbe wand;
	const int32_t target = cell(5, 4);
	const mechanics::Ballistica bolt(cell(3, 4), target,
	                                 mechanics::Ballistica::STOP_TARGET);

	wand.onZap(bolt);

	const spd::Class* const gasClass = spd::findClass(kCorrosiveGas);
	check(gasClass != nullptr, "CorrosiveGas is registered");
	if (gasClass == nullptr) {
		return;
	}
	const spd::Ref<actors::blobs::Blob> gas =
		g_level->blobs.get(gasClass);
	check(gas != nullptr, "the bolt seeds a CorrosiveGas blob");
	if (gas != nullptr) {
		checkEq(gas->volume, 50, "seed volume is 50 at +0");
		checkEq(gas->cur[static_cast<size_t>(target)], 50,
		        "the gas sits on the collision cell");
	}

	// A second cast on the same cell adds 10 per wand level.
	wand.level(2);
	wand.onZap(bolt);
	if (gas != nullptr) {
		checkEq(gas->volume, 50 + 70, "a +2 cast adds 50+10*2 volume");
	}
}

void testCorrosionOnHitAppliesOoze() {
	openLevel();

	CorrosionProbe wand;
	const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();

	// lvl 0 proc chance is 1/3; 300 draws cannot miss with any real stream.
	for (int i = 0; i < 300 && defender->buff(kOoze) == nullptr; ++i) {
		wand.onHit(attacker.get(), defender.get(), 0);
	}
	const spd::Ref<buffs::Buff> ooze = defender->buff(kOoze);
	check(ooze != nullptr, "onHit eventually applies Ooze");
	if (ooze != nullptr) {
		check(ooze->isInstanceOf(kOoze), "the applied buff is Ooze");
	}
}

void testCorrosionBundle() {
	openLevel();
	const spd::Ref<wands::WandOfCorrosion> wand =
		spd::makeRef<wands::WandOfCorrosion>();
	checkWandBundle(*wand, kCorrosionWand);

	// The class restores from the registry with no extra state.
	spd::Bundle saved;
	wand->storeInBundle(saved);
	saved.putString("__className", kCorrosionWand);
	spd::Bundle parent;
	parent.putBundle("it", saved);
	spd::Bundlable* const raw = parent.get("it");
	check(raw != nullptr, "the registry restores WandOfCorrosion");
	if (raw != nullptr) {
		check(std::strcmp(raw->javaClassName(), kCorrosionWand) == 0,
		      "the restored class is WandOfCorrosion");
	}
}

// ---------------------------------------------------------------------------
// WandOfDisintegration
// ---------------------------------------------------------------------------

void testDisintegrationStats() {
	openLevel();

	const spd::Ref<wands::WandOfDisintegration> wand =
		spd::makeRef<wands::WandOfDisintegration>();
	check(std::strcmp(wand->javaClassName(), kDisintegrationWand) == 0,
	      "WandOfDisintegration javaClassName");
	check(wand->isInstanceOf(kDisintegrationWand), "isInstanceOf itself");
	check(wand->isInstanceOf(kDamageWand), "isInstanceOf DamageWand");
	check(wand->isInstanceOf(kWand), "isInstanceOf Wand");

	checkEq(wand->collisionProperties(0), mechanics::Ballistica::WONT_STOP,
	        "collision properties are WONT_STOP");
	checkEq(wand->min(0), 2, "min(0)");
	checkEq(wand->min(3), 5, "min(3)");
	checkEq(wand->max(0), 8, "max(0)");
	checkEq(wand->max(3), 20, "max(3)");

	checkEq(wand->targetingPos(nullptr, 42), 42,
	        "an uncursed wand targets the destination");

	checkStr(wand->upgradeStat2(0), "6", "upgradeStat2(0)");
	checkStr(wand->upgradeStat2(3), "12", "upgradeStat2(3)");

	DisintegrationProbe probe;
	checkEq(probe.distance(), 6, "distance at +0 is 6");
	probe.level(2);
	checkEq(probe.distance(), 10, "distance at +2 is 10");

	checkEq(DisintegrationProbe::beamDamageLevel(3, 1, 0), 3,
	        "one char, no terrain bonus");
	checkEq(DisintegrationProbe::beamDamageLevel(3, 3, 2), 7,
	        "three chars and 2 terrain bonus levels");
	checkEq(DisintegrationProbe::beamDamageLevel(0, 1, 5), 5,
	        "terrain bonus alone");
}

void testDisintegrationBeamDestroysTerrain() {
	openLevel();

	spdn::Dungeon::setObserveHookForTest(&observeHook);

	const int32_t grass = cell(5, 4);
	g_level->map[static_cast<size_t>(grass)] = levels::Terrain::GRASS;
	g_level->buildFlagMaps();

	DisintegrationProbe wand;
	const mechanics::Ballistica beam(cell(2, 4), cell(8, 4),
	                                 mechanics::Ballistica::WONT_STOP);
	wand.onZap(beam);

	checkEq(g_level->map[static_cast<size_t>(grass)],
	        levels::Terrain::EMBERS,
	        "the beam destroys flammable terrain in its path");
	check(g_observeCalls > 0, "a terrain change re-observes the level");

	spdn::Dungeon::setObserveHookForTest(nullptr);
}

void testDisintegrationBundle() {
	openLevel();
	const spd::Ref<wands::WandOfDisintegration> wand =
		spd::makeRef<wands::WandOfDisintegration>();
	checkWandBundle(*wand, kDisintegrationWand);
}

// ---------------------------------------------------------------------------
// WandOfFrost
// ---------------------------------------------------------------------------

void testFrostStats() {
	openLevel();

	const spd::Ref<wands::WandOfFrost> wand =
		spd::makeRef<wands::WandOfFrost>();
	check(std::strcmp(wand->javaClassName(), kFrostWand) == 0,
	      "WandOfFrost javaClassName");
	check(wand->isInstanceOf(kFrostWand), "isInstanceOf itself");
	check(wand->isInstanceOf(kDamageWand), "isInstanceOf DamageWand");
	checkEq(wand->min(0), 2, "min(0)");
	checkEq(wand->min(3), 5, "min(3)");
	checkEq(wand->max(0), 8, "max(0)");
	checkEq(wand->max(3), 23, "max(3)");
	checkStr(wand->upgradeStat2(0), "2", "upgradeStat2(0)");
	checkStr(wand->upgradeStat2(3), "5", "upgradeStat2(3)");

	FrostProbe probe;
	checkNear(probe.chillDuration(false), 2.0f, "dry Chill lasts 2+lvl");
	checkNear(probe.chillDuration(true), 4.0f, "water Chill lasts 4+lvl");
	probe.level(3);
	checkNear(probe.chillDuration(false), 5.0f, "dry Chill at +3");
	checkNear(probe.chillDuration(true), 7.0f, "water Chill at +3");

	checkEq(FrostProbe::chillScaledDamage(100, 0.0f), 100,
	        "no Chill: full damage");
	checkEq(FrostProbe::chillScaledDamage(100, 10.0f), 50,
	        "10 turns of Chill halve the damage");
}

void testFrostZapClearsFire() {
	openLevel();

	// Anchor the Fire TU so its registry entry exists for the lookup below.
	const spd::Ref<actors::blobs::Fire> fireAnchor =
		spd::makeRef<actors::blobs::Fire>();
	(void)fireAnchor;

	const int32_t target = cell(5, 4);
	const spd::Class* const fireClass = spd::findClass(kFire);
	check(fireClass != nullptr, "Fire is registered");
	if (fireClass == nullptr) {
		return;
	}
	const spd::Ref<actors::blobs::Blob> fire =
		actors::blobs::Blob::seed(target, 5, fireClass);
	actors::Actor::add(fire);
	checkEq(fire->volume, 5, "fire is seeded");

	FrostProbe wand;
	const mechanics::Ballistica bolt(cell(3, 4), target,
	                                 mechanics::Ballistica::STOP_TARGET);
	wand.onZap(bolt);

	checkEq(fire->volume, 0, "the frost bolt clears the fire");
}

void testFrostOnHitDelaysFreeze() {
	openLevel();

	FrostProbe wand;
	const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();

	const spd::Ref<TestChill> chill = spd::makeRef<TestChill>();
	chill->attachTo(*defender);
	chill->setCooldown(10.0f);

	// (floor(10)-1)/9 = 1: the proc is certain.
	wand.onHit(attacker.get(), defender.get(), 0);

	const spd::Ref<buffs::Buff> proc = defender->buff(kFrostProc);
	check(proc != nullptr, "a 10-turn Chill always procs");
	check(defender->buff(kFrost) == nullptr, "the freeze is delayed");
	if (proc == nullptr) {
		return;
	}
	check(proc->isInstanceOf(kFrostProc), "the proc is FrostProc");
	checkEq(proc->actPriority(), actors::Actor::VFX_PRIO,
	        "FrostProc runs at VFX priority");

	proc->act();
	check(defender->buff(kFrost) != nullptr,
	      "FrostProc applies Frost on its turn");
}

void testFrostBundle() {
	openLevel();
	const spd::Ref<wands::WandOfFrost> wand = spd::makeRef<wands::WandOfFrost>();
	checkWandBundle(*wand, kFrostWand);
}

void testFrostProcBundle() {
	const spd::Ref<wands::WandOfFrost::FrostProc> proc =
		spd::makeRef<wands::WandOfFrost::FrostProc>();
	proc->powerMulti = 3.0f;

	spd::Bundle saved;
	proc->storeInBundle(saved);
	const std::vector<std::string> wantKeys = {"time", "id"};
	check(saved.getKeys() == wantKeys, "FrostProc saves only Actor's time/id");

	// FrostProc is NOT in the registry, exactly like Java's anonymous inner
	// class, which Bundle cannot restore either. Its identity seam is still
	// exercised directly.
	check(proc->isInstanceOf(kFrostProc), "FrostProc isInstanceOf itself");
	check(proc->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "FlavourBuff"),
	      "FrostProc is a FlavourBuff");
	check(proc->messageClass() != nullptr &&
	          std::strcmp(proc->messageClass()->name, kFrostProc) == 0,
	      "FrostProc messageClass name");
}

// ---------------------------------------------------------------------------
// WandOfPrismaticLight
// ---------------------------------------------------------------------------

void testPrismaticStats() {
	openLevel();

	const spd::Ref<wands::WandOfPrismaticLight> wand =
		spd::makeRef<wands::WandOfPrismaticLight>();
	check(std::strcmp(wand->javaClassName(), kPrismaticWand) == 0,
	      "WandOfPrismaticLight javaClassName");
	check(wand->isInstanceOf(kPrismaticWand), "isInstanceOf itself");
	check(wand->isInstanceOf(kDamageWand), "isInstanceOf DamageWand");

	checkEq(wand->collisionProperties(0), mechanics::Ballistica::MAGIC_BOLT,
	        "collision properties are MAGIC_BOLT");
	checkEq(wand->min(0), 1, "min(0)");
	checkEq(wand->min(3), 4, "min(3)");
	checkEq(wand->max(0), 5, "max(0)");
	checkEq(wand->max(3), 14, "max(3)");

	checkStr(wand->upgradeStat2(0), "40%", "upgradeStat2(0)");
	checkStr(wand->upgradeStat2(2), "57%", "upgradeStat2(2)");
	checkStr(wand->upgradeStat2(5), "70%", "upgradeStat2(5)");

	checkStr(wand->upgradeStat3(0), "10", "no Darkness: 10 turns");
	checkStr(wand->upgradeStat3(3), "25", "no Darkness at +3");

	spdn::Challenges::setChallengesProvider(&challengesProvider);
	g_challenges = spdn::Challenges::DARKNESS;
	checkStr(wand->upgradeStat3(0), "2", "Darkness: 2 turns");
	checkStr(wand->upgradeStat3(3), "5", "Darkness at +3");
	g_challenges = 0;
}

void testPrismaticAffectMap() {
	openLevel();

	const int32_t secret = cell(5, 4);
	g_level->map[static_cast<size_t>(secret)] = levels::Terrain::SECRET_DOOR;
	g_level->buildFlagMaps();
	g_level->discoverable.assign(g_level->length(), 1);

	PrismaticProbe wand;
	// STOP_TARGET keeps the path interior: an unbounded beam reaches the map
	// border, where Java's own NEIGHBOURS9 indexing would go out of bounds.
	const mechanics::Ballistica beam(cell(2, 4), cell(8, 4),
	                                 mechanics::Ballistica::STOP_TARGET);
	wand.affectMap(beam);

	check(g_level->mapped[static_cast<size_t>(secret)] != 0,
	      "cells along the beam become mapped");
	check(g_level->map[static_cast<size_t>(secret)] !=
	          levels::Terrain::SECRET_DOOR,
	      "the secret door is discovered");
}

void testPrismaticAffectTarget() {
	openLevel();

	PrismaticProbe wand;

	const spd::Ref<TestChar> plain = spd::makeRef<TestChar>();
	plain->HT = plain->HP = 1000;
	wand.affectTarget(*plain);
	checkEq(plain->HP, 1000 - 10, "a plain target takes the damage roll");

	const spd::Ref<TestChar> demon = spd::makeRef<TestChar>();
	demon->HT = demon->HP = 1000;
	demon->addProperty(actors::Char::Property::DEMONIC);
	wand.affectTarget(*demon);
	checkEq(demon->HP, 1000 - 13, "a demonic target takes 4/3 damage");

	const spd::Ref<TestChar> undead = spd::makeRef<TestChar>();
	undead->HT = undead->HP = 1000;
	undead->addProperty(actors::Char::Property::UNDEAD);
	wand.affectTarget(*undead);
	checkEq(undead->HP, 1000 - 13, "an undead target takes 4/3 damage");

	// The Blindness chance is 3-in-(5+lvl); enough draws land it.
	const spd::Ref<TestChar> blinded = spd::makeRef<TestChar>();
	blinded->HT = blinded->HP = 100000;
	for (int i = 0; i < 200 && blinded->buff(kBlindness) == nullptr; ++i) {
		wand.affectTarget(*blinded);
	}
	check(blinded->buff(kBlindness) != nullptr, "affectTarget can blind");
}

void testPrismaticZapProlongsLight() {
	openLevel();

	const spd::Ref<actors::hero::Hero> hero = installHero();
	spdn::Dungeon::setObserveHookForTest(&observeHook);
	g_level->viewDistance = 3;

	PrismaticProbe wand;
	PrismaticProbe::setCurUser(hero.get());
	const mechanics::Ballistica beam(cell(2, 4), cell(6, 4),
	                                 mechanics::Ballistica::STOP_TARGET);
	wand.onZap(beam);

	const spd::Ref<buffs::Buff> light = hero->buff(kLight);
	check(light != nullptr, "a short view distance grants Light");
	if (light != nullptr) {
		checkNear(light->cooldown(), 10.0f, "Light lasts 10+5*lvl turns");
	}
	check(g_observeCalls > 0, "Light's attach re-observes the level");

	spdn::Dungeon::setObserveHookForTest(nullptr);
}

void testPrismaticOnHitCripples() {
	openLevel();

	PrismaticProbe wand;
	const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();

	wand.onHit(attacker.get(), defender.get(), 0);

	const spd::Ref<buffs::Buff> cripple = defender->buff(kCripple);
	check(cripple != nullptr, "onHit applies Cripple");
	if (cripple != nullptr) {
		checkNear(cripple->cooldown(), 1.0f,
		          "Cripple lasts round((1+lvl)*multiplier) = 1");
	}
}

void testPrismaticBundle() {
	openLevel();
	const spd::Ref<wands::WandOfPrismaticLight> wand =
		spd::makeRef<wands::WandOfPrismaticLight>();
	checkWandBundle(*wand, kPrismaticWand);
}

}  // namespace

int main() {
	testCorrosionStats();
	testCorrosionZapSeedsGas();
	testCorrosionOnHitAppliesOoze();
	testCorrosionBundle();

	testDisintegrationStats();
	testDisintegrationBeamDestroysTerrain();
	testDisintegrationBundle();

	testFrostStats();
	testFrostZapClearsFire();
	testFrostOnHitDelaysFreeze();
	testFrostBundle();
	testFrostProcBundle();

	testPrismaticStats();
	testPrismaticAffectMap();
	testPrismaticAffectTarget();
	testPrismaticZapProlongsLight();
	testPrismaticOnHitCripples();
	testPrismaticBundle();

	if (g_failures == 0) {
		std::printf("test_wave29_wands_elem: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave29_wands_elem: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
