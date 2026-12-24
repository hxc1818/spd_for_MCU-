// Unit tests for the hand-ported WandOfRegrowth
// (src/game/.../items/wands/WandOfRegrowth.{h,cpp}).
//
// WHAT THIS PINS
//   1. construction: the Wand defaults plus collisionProperties = WONT_STOP;
//   2. charge tiers: chargesPerCast() = clamp(ceil(30% of curCharges), 1, 3),
//      forced to 1 while cursed or while the charger's target carries the
//      WildMagic tracker (a test double named like the unported buff);
//   3. chargeLimit(): Java's exact formula, including the integer division
//      wndLvl/(50-5*wndLvl) and the level-10 infinity;
//   4. onZap(): grass growth (HIGH_GRASS) with no furrows, furrowed growth once
//      the limit is used up (furrowedChance >= 1 is deterministic), the
//      per-cell filter, the Lotus placement at 3 charges, and the charge
//      bookkeeping;
//   5. Roots: applyRoots() prolongs Roots for 4*chrgUsed turns and roots the
//      char (the exact call onZap makes after its wandProc stub);
//   6. Dewcatcher/Seedpod nested plants and seeds, their identity and the
//      registered plant a seed couches;
//   7. Lotus: HP/HT from setLevel(), inRange(), seedPreservation(), the
//      immunity to Doom, the unbuffable/undamageable surface, description()
//      with and without the actor in the scheduler, one act() tick, destroy()
//      (with the observe test hook) and the wand_lvl save key;
//   8. bundle round-trips for the wand and the Lotus.
//
// onZap() is only driven on cells with no char and no pre-existing plant: the
// per-char wandProc() is a loud stub in Wand.cpp, which this wand does not own.
//
// All maps are 9x9 open floors and every actor stands on an interior cell.
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfRegrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/generated_plants.generated.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace wands = spdn::items::wands;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace levels = spdn::levels;
namespace mechanics = spdn::mechanics;
namespace plants = spdn::plants;
namespace items = spdn::items;
namespace watabou = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth";
const char* const kDewcatcher =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Dewcatcher";
const char* const kDewcatcherSeed =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Dewcatcher$Seed";
const char* const kSeedpod =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Seedpod";
const char* const kSeedpodSeed =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Seedpod$Seed";
const char* const kLotus =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Lotus";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kPlant =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant";
const char* const kPlantSeed =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";
const char* const kRoots =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
const char* const kWildMagicTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WildMagic$WildMagicTracker";
const char* const kSungrassHealth =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Health";

// Linkage anchor: Generator's SEED table instantiates plant seeds by dotted
// name, so the generated plants' SPD_REGISTER_CLASS initializers must survive
// static linking. Naming one constructor keeps that archive member (the
// WandOfRegrowth kLinkRoots convention); one TU holds every generated plant.
spd::Ref<plants::Blindweed> (*volatile const kLinkGeneratedPlants)() = []() {
	return spd::makeRef<plants::Blindweed>();
};
// Linker anchor for Sungrass::Health (named only through the registry in
// WandOfRegrowth::onHit's Buff::affect).
spd::Ref<plants::Sungrass> (*volatile const kLinkSungrass)() = []() {
	return spd::makeRef<plants::Sungrass>();
};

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

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: a w x h open floor. Duplicated from the other
// suites because check_includes forbids `../` includes.
class RegrowthTestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.RegrowthTestLevel";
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

// A plain Ref-owned Char so Actor.findChar()/Buff::prolong have a target.
class TestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.RegrowthTestChar";
	}
	bool act() override { return false; }
};

// A buff named like the unported WildMagic tracker, to exercise the guard in
// chargesPerCast() without the real class.
class TrackerDouble : public buffs::Buff {
public:
	const char* javaClassName() const override {
		return kWildMagicTracker;
	}
};

int g_observeCalls = 0;
void observeHook() { ++g_observeCalls; }

struct ObserveScope {
	ObserveScope() { spdn::Dungeon::setObserveHookForTest(&observeHook); }
	~ObserveScope() { spdn::Dungeon::setObserveHookForTest(nullptr); }
	ObserveScope(const ObserveScope&) = delete;
	ObserveScope& operator=(const ObserveScope&) = delete;
};

actors::Char* g_heroChar = nullptr;
actors::Char* heroCharProvider() { return g_heroChar; }

spd::Ref<RegrowthTestLevel> g_level;

void resetWorld() {
	(void)kLinkGeneratedPlants;
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::setObserveHookForTest(nullptr);
	spdn::Statistics::qualifiedForBossChallengeBadge = true;
	g_heroChar = nullptr;
	g_observeCalls = 0;
	g_level = nullptr;
	watabou::Random::resetGenerators();
	items::Generator::fullReset();
}

spd::Ref<RegrowthTestLevel> makeOpenLevel(int w, int h) {
	const spd::Ref<RegrowthTestLevel> level =
		spd::makeRef<RegrowthTestLevel>();
	level->open(w, h);
	spdn::Dungeon::level = level;
	return level;
}

int cell(int x, int y) { return x + y * 9; }

// Installs Dungeon.hero (and the matching Char provider) so chargeLimit()'s
// Dungeon.hero.lvl read is representable.
spd::Ref<actors::hero::Hero> installHero(int32_t lvl) {
	const spd::Ref<actors::hero::Hero> hero =
		spd::makeRef<actors::hero::Hero>();
	hero->lvl = lvl;
	spdn::Dungeon::hero = hero;
	g_heroChar = hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroCharProvider);
	return hero;
}

// Exposes the protected port surface the way a Java test subclass would.
class RegrowthProbe : public wands::WandOfRegrowth {
public:
	using wands::WandOfRegrowth::applyRoots;
	using wands::WandOfRegrowth::chargeLimit;
	using wands::WandOfRegrowth::plantSeed;

	// onZap() needs Dungeon.hero for chargeLimit(), but Item::buffedLvl()
	// refuses loudly once a hero exists (it needs Hero, Belongings and the
	// unported Degrade buff, Item.cpp). With no charger attached, level() is
	// exactly Item::buffedLvl()'s no-hero branch, so the probe supplies it --
	// the WandOfTransfusion test's damageRoll() convention for a base stub.
	int buffedLvl() override { return level(); }
};

// ---------------------------------------------------------------------------
// Construction and charge tiers
// ---------------------------------------------------------------------------

void testConstruction() {
	wands::WandOfRegrowth w;
	checkEq(w.maxCharges, 2, "Wand's base maxCharges (no override)");
	checkEq(w.curCharges, 2, "curCharges = maxCharges");
	checkEq(w.initialCharges(), 2, "initialCharges() inherited 2");
	checkEq(w.chargesPerCast(), 1, "2 charges -> 1");
	checkEq(w.collisionProperties(0), mechanics::Ballistica::WONT_STOP,
	        "collisionProperties = WONT_STOP");
	checkEq(w.image_, spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::WAND_REGROWTH, "image is WAND_REGROWTH");
	check(w.defaultAction().equals(wands::Wand::AC_ZAP),
	      "default action is ZAP");
	check(w.usesTargeting, "uses targeting");
	check(w.bones, "bones");
}

void testChargeTiers() {
	wands::WandOfRegrowth w;
	const int want[] = {1, 1, 1, 2, 2, 2, 3, 3, 3, 3};
	for (int charges = 1; charges <= 10; ++charges) {
		w.curCharges = charges;
		checkEq(w.chargesPerCast(), want[charges - 1],
		        "30% of curCharges, rounded up, clamped to 1..3");
	}
	w.curCharges = 10;
	w.cursed = true;
	checkEq(w.chargesPerCast(), 1, "cursed always costs 1");
	w.cursed = false;

	// The WildMagic tracker guard: a buff with that dotted name on the
	// charger's target forces 1 charge.
	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	const spd::Ref<TrackerDouble> tracker = spd::makeRef<TrackerDouble>();
	check(tracker->attachTo(*ch), "the tracker double attaches");
	w.charger = spd::makeRef<wands::Wand::Charger>(w);
	check(w.charger->attachTo(*ch), "the charger attaches to the char");
	checkEq(w.chargesPerCast(), 1, "WildMagic tracker forces 1 charge");
	w.charger->detach();
	w.charger = nullptr;
}

void testChargeLimit() {
	RegrowthProbe p;
	// 20 + heroLvl * (2+lvl) * (1 + lvl/(50-5*lvl)), integer division.
	checkEq(p.chargeLimit(1, 0), 22, "chargeLimit(1, 0)");
	checkEq(p.chargeLimit(1, 1), 23, "chargeLimit(1, 1)");
	checkEq(p.chargeLimit(1, 2), 24, "chargeLimit(1, 2)");
	checkEq(p.chargeLimit(1, 9), 42, "chargeLimit(1, 9)");
	checkEq(p.chargeLimit(10, 5), 90, "chargeLimit(10, 5)");
	checkEq(p.chargeLimit(10, 9), 240, "chargeLimit(10, 9)");
	checkEq(p.chargeLimit(1, 10), INT32_MAX, "level 10 is unlimited");

	// chargeLimit(heroLvl) reads level().
	p.level(2);
	checkEq(p.chargeLimit(3), p.chargeLimit(3, 2),
	        "chargeLimit(heroLvl) uses the wand's level");
}

// ---------------------------------------------------------------------------
// onZap(): grass growth, furrows, Lotus, charge bookkeeping
// ---------------------------------------------------------------------------

// The 3-charge cone at +0: maxDist 8, degrees 50. The bolt is a straight ray
// upward from (4,6) to (4,2).
void buildProbe(RegrowthProbe& p, mechanics::Ballistica& bolt) {
	const int from = cell(4, 6);
	const int to = cell(4, 2);
	const mechanics::Ballistica core(from, to,
	                                mechanics::Ballistica::STOP_TARGET |
	                                    mechanics::Ballistica::STOP_SOLID);
	bolt = core;
	p.buildCone(core);
	p.target = to;
}

void testGrassGrowth() {
	resetWorld();
	const spd::Ref<RegrowthTestLevel> level = makeOpenLevel(9, 9);
	installHero(1);

	RegrowthProbe p;
	p.totChrgUsed = 0;
	p.chargesOverLimit = 0;
	mechanics::Ballistica bolt(0, 0, 0);
	buildProbe(p, bolt);

	watabou::Random::pushGenerator(0x5eed0001);
	p.onZap(bolt);
	watabou::Random::popGenerator();

	// The target is on the bolt path and in the cone, so it is tall grass.
	checkEq(level->map[static_cast<size_t>(cell(4, 2))],
	        levels::Terrain::HIGH_GRASS, "path cell grew high grass");
	// The far corner was never in the cone.
	checkEq(level->map[static_cast<size_t>(cell(8, 8))],
	        levels::Terrain::EMPTY, "cell outside the cone untouched");
	// at most one plant per branch, and both branches may fire
	check(level->plants.size <= 2, "at most two plants placed");
	checkEq(p.totChrgUsed, 1, "one charge recorded");
	checkEq(p.chargesOverLimit, 0, "no overflow yet");
}

void testFurrowedGrass() {
	resetWorld();
	const spd::Ref<RegrowthTestLevel> level = makeOpenLevel(9, 9);
	installHero(1);

	RegrowthProbe p;
	// At the limit with 9 overflowing charges furrowedChance = (9+1)/5 = 2,
	// so every Random.Float() > furrowedChance is false.
	p.totChrgUsed = p.chargeLimit(1);
	p.chargesOverLimit = 9;
	p.curCharges = 2;
	mechanics::Ballistica bolt(0, 0, 0);
	buildProbe(p, bolt);

	p.onZap(bolt);

	checkEq(level->map[static_cast<size_t>(cell(4, 2))],
	        levels::Terrain::FURROWED_GRASS,
	        "path cell grew furrowed grass");
	bool anyHigh = false;
	for (int i = 0; i < level->length(); ++i) {
		anyHigh = anyHigh || level->map[static_cast<size_t>(i)] ==
		                          levels::Terrain::HIGH_GRASS;
	}
	check(!anyHigh, "a furrowed cast grows no high grass");
	checkEq(level->plants.size, 0, "a furrowed cast pops no seeds");
	checkEq(p.chargesOverLimit, 10, "overflow charges accumulate");
	checkEq(p.totChrgUsed, p.chargeLimit(1), "total stays at the limit");
}

void testLotusPlacement() {
	resetWorld();
	const spd::Ref<RegrowthTestLevel> level = makeOpenLevel(9, 9);
	installHero(1);

	RegrowthProbe p;
	p.totChrgUsed = 0;
	p.chargesOverLimit = 0;
	p.curCharges = 7;  // ceil(7*0.3) = 3 charges
	checkEq(p.chargesPerCast(), 3, "7 charges -> 3");
	mechanics::Ballistica bolt(0, 0, 0);
	buildProbe(p, bolt);

	watabou::Random::pushGenerator(0x5eed0002);
	p.onZap(bolt);
	watabou::Random::popGenerator();

	bool foundLotus = false;
	for (const spd::Ref<actors::mobs::Mob>& mob : level->mobs) {
		foundLotus = foundLotus ||
		             std::strcmp(mob->javaClassName(), kLotus) == 0;
	}
	check(foundLotus, "3 charges place a Lotus in the level");
	checkEq(p.totChrgUsed, 3, "three charges recorded");
}

// ---------------------------------------------------------------------------
// Roots
// ---------------------------------------------------------------------------

void testRoots() {
	resetWorld();
	makeOpenLevel(9, 9);
	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	ch->pos = cell(4, 4);
	actors::Actor::add(ch);

	RegrowthProbe p;
	check(!ch->rooted, "not rooted before");
	p.applyRoots(*ch, 2);
	check(ch->rooted, "Roots sets Char.rooted");
	const spd::Ref<buffs::Buff> roots = ch->buff(kRoots);
	check(roots != nullptr, "Roots is attached");
	if (roots != nullptr) {
		check(roots->isInstanceOf(kRoots), "the attached buff is Roots");
		checkNear(roots->cooldown(), 8.0f, "duration is 4 * chrgUsed turns");
		roots->detach();
	}
	check(!ch->rooted, "detaching Roots clears rooted");

	// A flying char cannot be rooted (Roots.java:37-44).
	const spd::Ref<TestChar> flyer = spd::makeRef<TestChar>();
	flyer->flying = true;
	const spd::Ref<buffs::Roots> r = spd::makeRef<buffs::Roots>();
	check(!r->attachTo(*flyer), "a flying char refuses Roots");
	check(!flyer->rooted, "a flying char stays unrooted");
}

// ---------------------------------------------------------------------------
// Nested plants and seeds
// ---------------------------------------------------------------------------

void testNestedPlants() {
	resetWorld();
	const spd::Ref<RegrowthTestLevel> level = makeOpenLevel(9, 9);

	const spd::Ref<wands::WandOfRegrowth::Dewcatcher> dew =
		spd::makeRef<wands::WandOfRegrowth::Dewcatcher>();
	checkEq(dew->image, 13, "Dewcatcher image 13");
	check(std::strcmp(dew->javaClassName(), kDewcatcher) == 0,
	      "Dewcatcher javaClassName");
	check(dew->isInstanceOf(kDewcatcher), "Dewcatcher is itself");
	check(dew->isInstanceOf(kPlant), "Dewcatcher is a Plant");
	check(dew->messageClass() != nullptr &&
	          std::strcmp(dew->messageClass()->name, kDewcatcher) == 0,
	      "Dewcatcher messageClass");

	const spd::Ref<wands::WandOfRegrowth::Seedpod> pod =
		spd::makeRef<wands::WandOfRegrowth::Seedpod>();
	checkEq(pod->image, 14, "Seedpod image 14");
	check(std::strcmp(pod->javaClassName(), kSeedpod) == 0,
	      "Seedpod javaClassName");
	check(pod->isInstanceOf(kSeedpod), "Seedpod is itself");
	check(pod->isInstanceOf(kPlant), "Seedpod is a Plant");

	const spd::Ref<wands::WandOfRegrowth::Dewcatcher::Seed> dewSeed =
		spd::makeRef<wands::WandOfRegrowth::Dewcatcher::Seed>();
	check(dewSeed->isInstanceOf(kDewcatcherSeed),
	      "Dewcatcher.Seed is itself");
	check(dewSeed->isInstanceOf(kPlantSeed), "Dewcatcher.Seed is a Plant.Seed");
	check(dewSeed->isInstanceOf(kItem), "Dewcatcher.Seed is an Item");

	const spd::Ref<wands::WandOfRegrowth::Seedpod::Seed> podSeed =
		spd::makeRef<wands::WandOfRegrowth::Seedpod::Seed>();
	check(podSeed->isInstanceOf(kSeedpodSeed), "Seedpod.Seed is itself");
	check(podSeed->isInstanceOf(kPlantSeed), "Seedpod.Seed is a Plant.Seed");

	// couch() goes through the registry: each seed grows its own plant.
	const spd::Ref<plants::Plant> grownDew =
		dewSeed->couch(cell(3, 3), level.get());
	check(grownDew != nullptr, "Dewcatcher.Seed couches a plant");
	if (grownDew != nullptr) {
		check(std::strcmp(grownDew->javaClassName(), kDewcatcher) == 0,
		      "Dewcatcher.Seed grows a Dewcatcher");
	}
	const spd::Ref<plants::Plant> grownPod =
		podSeed->couch(cell(5, 5), level.get());
	check(grownPod != nullptr, "Seedpod.Seed couches a plant");
	if (grownPod != nullptr) {
		check(std::strcmp(grownPod->javaClassName(), kSeedpod) == 0,
		      "Seedpod.Seed grows a Seedpod");
	}

	// plantSeed() (Level.plant's reproduced body) stores the plant.
	const spd::Ref<wands::WandOfRegrowth::Dewcatcher::Seed> direct =
		spd::makeRef<wands::WandOfRegrowth::Dewcatcher::Seed>();
	RegrowthProbe p;
	p.plantSeed(cell(6, 6), *direct);
	const spd::Ref<plants::Plant> stored = level->plants.get(cell(6, 6));
	check(stored != nullptr, "plantSeed stores the plant on the level");
	if (stored != nullptr) {
		check(std::strcmp(stored->javaClassName(), kDewcatcher) == 0,
		      "the stored plant is the seed's plant");
	}

	// The nested seed's own Bundle round-trip (Plant.Seed adds no keys).
	spd::Bundle saved;
	dewSeed->storeInBundle(saved);
	saved.putString("__className", kDewcatcherSeed);
	spd::Bundle parent;
	parent.putBundle("it", saved);
	spd::Bundlable* const raw = parent.get("it");
	check(raw != nullptr, "Dewcatcher.Seed restores through the registry");
	if (raw != nullptr) {
		check(std::strcmp(raw->javaClassName(), kDewcatcherSeed) == 0,
		      "restored Dewcatcher.Seed identity");
	}

	// The plant itself is Bundlable too (Plant saves only "pos").
	dew->pos = cell(2, 2);
	spd::Bundle plantSaved;
	dew->storeInBundle(plantSaved);
	const spd::Ref<wands::WandOfRegrowth::Dewcatcher> dewRestored =
		spd::makeRef<wands::WandOfRegrowth::Dewcatcher>();
	dewRestored->restoreFromBundle(plantSaved);
	checkEq(dewRestored->pos, cell(2, 2), "Dewcatcher pos round-trips");
}

// ---------------------------------------------------------------------------
// Lotus
// ---------------------------------------------------------------------------

void testLotus() {
	resetWorld();
	makeOpenLevel(9, 9);
	const spd::Ref<wands::WandOfRegrowth::Lotus> lotus =
		spd::makeRef<wands::WandOfRegrowth::Lotus>();
	lotus->pos = cell(4, 4);

	check(lotus->alignment == actors::Char::Alignment::NEUTRAL,
	      "Lotus is NEUTRAL");
	checkEq(lotus->viewDistance, 1, "Lotus viewDistance 1");
	check(lotus->spriteClass != nullptr &&
	          std::strcmp(lotus->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "LotusSprite") == 0,
	      "spriteClass names LotusSprite");
	check(lotus->properties().contains(
	          actors::Char::Property::IMMOVABLE),
	      "Lotus is IMMOVABLE");
	check(lotus->properties().contains(actors::Char::Property::STATIC),
	      "Lotus is STATIC");

	lotus->setLevel(3);
	checkEq(lotus->HP, 34, "HP = 25 + 3*3");
	checkEq(lotus->HT, 34, "HT = 25 + 3*3");
	check(lotus->inRange(cell(5, 5)), "trueDistance ~1.41 <= 3");
	check(!lotus->inRange(cell(8, 4)), "trueDistance 4 > 3");
	checkNear(lotus->seedPreservation(), 0.52f, "0.40 + 0.04*3");
	lotus->setLevel(20);
	checkNear(lotus->seedPreservation(), 1.0f, "preservation caps at 1");
	lotus->setLevel(3);

	check(!lotus->canInteract(nullptr), "Lotus cannot be interacted with");
	check(lotus->isInvulnerable("com.spdtest.Anything"),
	      "Lotus is invulnerable");

	// Doom is in its immunity list (:483-485).
	const spd::Ref<buffs::Doom> doom = spd::makeRef<buffs::Doom>();
	check(lotus->isImmune(*doom), "Lotus is immune to Doom");

	// damage() is the empty body; add() refuses every buff.
	const int32_t hpBefore = lotus->HP;
	lotus->damage(999, actors::Char::DamageSource(kLotus));
	checkEq(lotus->HP, hpBefore, "damage() does nothing");
	const spd::Ref<buffs::Roots> roots = spd::makeRef<buffs::Roots>();
	check(!lotus->add(roots), "add() refuses the buff");
	check(lotus->buffs().isEmpty(), "no buff attached");

	// description(): the base text, then the wand info once the actor is in
	// the scheduler.
	const spd::String base = lotus->description();
	check(!base.equals(spdn::messages::Messages::NO_TEXT_FOUND),
	      "Lotus desc has baked text");
	check(!base.contains("This lotus was produced"),
	      "no wand info while not in Actor.chars()");
	actors::Actor::add(lotus);
	const spd::String withInfo = lotus->description();
	check(withInfo.contains("52%"),
	      "wand_info shows the seed preservation once scheduled");
	actors::Actor::remove(lotus);
}

void testLotusActAndDestroy() {
	resetWorld();
	const spd::Ref<RegrowthTestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<wands::WandOfRegrowth::Lotus> lotus =
		spd::makeRef<wands::WandOfRegrowth::Lotus>();
	lotus->pos = cell(4, 4);
	lotus->setLevel(0);  // HP = 25

	level->mobs.add(lotus);
	actors::Actor::add(lotus);

	check(lotus->act(), "Lotus::act returns true");
	checkEq(lotus->HP, 24, "act() costs one HP");

	{
		ObserveScope scope;
		lotus->destroy();
		checkEq(g_observeCalls, 1, "destroy() calls Dungeon.observe()");
	}
	check(!level->mobs.contains(lotus), "destroy() removes it from the level");
	check(!actors::Actor::all().contains(
	          spd::Ref<actors::Actor>(lotus)),
	      "destroy() removes it from the scheduler");
}

void testLotusBundle() {
	const spd::Ref<wands::WandOfRegrowth::Lotus> lotus =
		spd::makeRef<wands::WandOfRegrowth::Lotus>();
	lotus->setLevel(3);

	spd::Bundle saved;
	lotus->storeInBundle(saved);
	check(saved.contains("wand_lvl"), "Lotus saves wand_lvl");

	const spd::Ref<wands::WandOfRegrowth::Lotus> restored =
		spd::makeRef<wands::WandOfRegrowth::Lotus>();
	restored->restoreFromBundle(saved);
	checkEq(restored->HP, 34, "restored HP");
	checkNear(restored->seedPreservation(), 0.52f, "restored wand level");
}

// ---------------------------------------------------------------------------
// Wand bundle round-trip
// ---------------------------------------------------------------------------

void testBundle() {
	wands::WandOfRegrowth w;
	w.level(2);
	w.levelKnown = true;
	w.cursedKnown = true;
	w.curChargeKnown = true;
	w.curCharges = 5;
	w.partialCharge = 0.5f;
	w.totChrgUsed = 17;
	w.chargesOverLimit = 3;

	spd::Bundle saved;
	w.storeInBundle(saved);
	check(saved.contains("totChrgUsed"), "saves totChrgUsed");
	check(saved.contains("chargesOverLimit"), "saves chargesOverLimit");

	saved.putString("__className", kName);
	spd::Bundle parent;
	parent.putBundle("it", saved);
	spd::Bundlable* const raw = parent.get("it");
	check(raw != nullptr, "Bundle.get restores through the registry");
	if (raw != nullptr) {
		const spd::Ref<wands::WandOfRegrowth> restored(
			static_cast<wands::WandOfRegrowth*>(raw));
		checkEq(restored->level(), 2, "restored level");
		checkEq(restored->curCharges, 5, "restored curCharges");
		checkNear(restored->partialCharge, 0.5f, "restored partialCharge");
		checkEq(restored->totChrgUsed, 17, "restored totChrgUsed");
		checkEq(restored->chargesOverLimit, 3,
		        "restored chargesOverLimit");
	}
}

// ---------------------------------------------------------------------------
// Identity, stats text
// ---------------------------------------------------------------------------

void testIdentity() {
	wands::WandOfRegrowth w;
	check(std::strcmp(w.javaClassName(), kName) == 0, "javaClassName");
	check(w.isInstanceOf(kName), "isInstanceOf(WandOfRegrowth)");
	check(w.isInstanceOf(kWand), "isInstanceOf(Wand)");
	check(w.isInstanceOf(kItem), "isInstanceOf(Item)");
	check(w.messageClass() != nullptr &&
	          std::strcmp(w.messageClass()->name, kName) == 0,
	      "messageClass name");

	for (const char* const name :
	     {kName, kDewcatcher, kDewcatcherSeed, kSeedpod, kSeedpodSeed,
	      kLotus}) {
		check(spd::findClass(name) != nullptr,
		      "the registry knows the class");
		spd::Bundlable* const raw = spd::newInstance(name);
		check(raw != nullptr, "newInstance constructs the class");
		if (raw != nullptr) {
			check(std::strcmp(raw->javaClassName(), name) == 0,
			      "registry-built identity");
		}
	}
}

void testStatsText() {
	resetWorld();
	installHero(1);

	RegrowthProbe p;
	p.curCharges = 2;
	p.levelKnown = true;
	p.cursedKnown = true;
	p.curChargeKnown = true;

	check(spd::String("3.67").equals(p.upgradeStat1(0)),
	      "upgradeStat1(0) = 3.67");
	check(spd::String("5").equals(p.upgradeStat1(4)),
	      "upgradeStat1(4) = 5");
	check(spd::String("22").equals(p.upgradeStat2(0)),
	      "upgradeStat2(0) = chargeLimit(1, 0)");
	check(spd::String("\xE2\x88\x9E").equals(p.upgradeStat2(10)),
	      "upgradeStat2(10) is the infinity sign");

	// At wand level 10 the limit is effectively infinite: no degradation.
	p.level(10);
	const spd::String atTen = p.statsDesc();
	check(atTen.equals(spdn::messages::Messages::get(
	          p.messageClass(), "stats_desc", p.chargesPerCast())),
	      "level 10 statsDesc has no degradation suffix");

	// At level 0 the limit is 22 and the suffix appears.
	p.level(0);
	p.totChrgUsed = 0;
	const spd::String atZero = p.statsDesc();
	check(atZero.contains("22"),
	      "level 0 statsDesc shows the 22-charge limit");
	p.totChrgUsed = 10;
	check(p.statsDesc().contains("12"),
	      "the suffix counts down with totChrgUsed");
}

void testTryToZap() {
	resetWorld();
	installHero(1);
	wands::WandOfRegrowth w;
	w.curCharges = 2;
	check(w.tryToZap(spdn::Dungeon::hero.get(), cell(3, 3)),
	      "tryToZap succeeds with enough charges");
	checkEq(w.target, cell(3, 3), "tryToZap records the target");
}

void testOnHitOutsideGrass() {
	resetWorld();
	makeOpenLevel(9, 9);
	const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();
	attacker->pos = cell(2, 2);
	defender->pos = cell(3, 3);

	wands::WandOfRegrowth w;
	w.onHit(attacker.get(), defender.get(), 5);
	check(attacker->buffs().isEmpty(),
	      "no herbal healing outside grass (and none is ported)");
}

void testOnHitInGrass() {
	resetWorld();
	const spd::Ref<RegrowthTestLevel> level = makeOpenLevel(9, 9);
	level->map[static_cast<size_t>(cell(2, 2))] = levels::Terrain::GRASS;

	// Linker anchor: Sungrass::Health is named only through the registry in
	// onHit's Buff::affect, so keep its TU in the link.
	(void)kLinkSungrass;

	const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();
	attacker->pos = cell(2, 2);
	defender->pos = cell(3, 3);

	RegrowthProbe w;
	w.onHit(attacker.get(), defender.get(), 8);
	check(attacker->buff(kSungrassHealth) != nullptr,
	      "a grass hit boosts the attacker's Sungrass.Health");
}

}  // namespace

int main() {
	testConstruction();
	testChargeTiers();
	testChargeLimit();
	testGrassGrowth();
	testFurrowedGrass();
	testLotusPlacement();
	testRoots();
	testNestedPlants();
	testLotus();
	testLotusActAndDestroy();
	testLotusBundle();
	testBundle();
	testIdentity();
	testStatsText();
	testTryToZap();
	testOnHitOutsideGrass();
	testOnHitInGrass();

	resetWorld();

	if (g_failures == 0) {
		std::printf("test_wand_regrowth: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wand_regrowth: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
