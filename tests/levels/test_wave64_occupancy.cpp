// SPD-MCU -- Wave 64 lane B test for Level::occupyCell's water/talent
// branches, Trap::trigger's Bestiary calls, and HighGrass::trample's
// PetrifiedSeed loot.
//
// WHAT THIS PINS
//   1. Level.occupyCell (Level.java:1184-1192): a Burning char entering water
//      acts once (it takes damage) and is then washed away by the act's water
//      check; an Ooze char on water is likewise damaged once and washed away.
//   2. Level.occupyCell (:1194-1208): a hero standing on grass with the
//      RejuvenatingSteps talent gets the furrow counter (3 - talent points)
//      and the cooldown buff (15 - 5*talent points); the HIGH_GRASS the branch
//      writes is then trampled by the following pressCell.
//   3. Trap.trigger (Trap.java:94-105): a non-delayed pressCell on a trap with
//      a hero present no longer aborts -- the getClass()-equivalent
//      Bestiary.setSeen/countEncounter run for real (Bestiary is ported) and
//      activate() follows. The Bestiary calls also run with no hero (Java does
//      not gate them).
//   4. HighGrass.trample (HighGrass.java:127-158): the PetrifiedSeed loot is
//      ported -- trampling high grass turns it into grass, and seeded RNGs
//      produce both the seed and the dew drops.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "compat/compat.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/HighGrass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/AlarmTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace traps = levels::traps;
namespace features = levels::features;
namespace actors = spdn::actors;
namespace hero = actors::hero;
namespace journal = spdn::journal;
namespace items = spdn::items;
namespace watabou = spd::game::com::watabou::utils;

constexpr const char* kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
constexpr const char* kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
constexpr const char* kCooldown =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"RejuvenatingStepsCooldown";
constexpr const char* kFurrow =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"RejuvenatingStepsFurrow";
constexpr const char* kAlarmTrap =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.AlarmTrap";
constexpr const char* kPlantSeed =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";
constexpr const char* kDewdrop =
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop";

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

// Dungeon.hero as a Char (the provider a live run installs).
spdn::actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// The smallest concrete Level: Level is abstract in Java too.
class OccupancyTestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.levels.Wave64OccupancyLevel";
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

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::depth = 0;
	spdn::Dungeon::challenges = 0;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::setObserveHookForTest(nullptr);
	watabou::Random::resetGenerators();
}

spd::Ref<OccupancyTestLevel> makeOpenLevel(int w, int h) {
	const spd::Ref<OccupancyTestLevel> level =
		spd::makeRef<OccupancyTestLevel>();
	level->open(w, h);
	spdn::Dungeon::level = level;
	return level;
}

int cell(int x, int y) { return x + y * 9; }

// ---------------------------------------------------------------------------
// 1. Burning / Ooze act() on water (Level.java:1184-1192)
// ---------------------------------------------------------------------------

void testBurningOnWater() {
	resetWorld();
	const spd::Ref<OccupancyTestLevel> level = makeOpenLevel(9, 9);
	const int pos = cell(4, 4);
	levels::Level::set(pos, levels::Terrain::WATER, level.get());

	const spd::Ref<actors::mobs::Rat> rat = spd::makeRef<actors::mobs::Rat>();
	rat->pos = pos;
	rat->HT = 100;
	rat->HP = 100;

	const spd::Ref<actors::buffs::Burning> burning =
		actors::buffs::Buff::affect<actors::buffs::Burning>(rat, kBurning);
	check(burning != nullptr, "the rat gets a Burning buff");
	if (burning == nullptr) return;
	burning->reignite(*rat);

	level->occupyCell(*rat);
	const int afterFirst = rat->HP;
	check(afterFirst < 100, "the water act deals Burning damage");
	// Java's occupyCell comment: act() is called "instead of detach in case the
	// debuffs haven't managed to deal dmg once yet" -- the act itself then
	// washes the Burning away at its water check.
	check(rat->buff(kBurning) == nullptr,
	      "the water act washes Burning away after the hit");

	level->occupyCell(*rat);
	checkEq(rat->HP, afterFirst,
	        "a second occupy has no Burning left to deal damage");
}

void testOozeOnWater() {
	resetWorld();
	const spd::Ref<OccupancyTestLevel> level = makeOpenLevel(9, 9);
	const int pos = cell(4, 4);
	levels::Level::set(pos, levels::Terrain::WATER, level.get());

	const spd::Ref<actors::mobs::Rat> rat = spd::makeRef<actors::mobs::Rat>();
	rat->pos = pos;
	rat->HT = 100;
	rat->HP = 100;

	const spd::Ref<actors::buffs::Ooze> ooze =
		actors::buffs::Buff::affect<actors::buffs::Ooze>(rat, kOoze);
	check(ooze != nullptr, "the rat gets an Ooze buff");
	if (ooze == nullptr) return;
	ooze->set(20.0f);

	level->occupyCell(*rat);
	check(rat->HP < 100, "the Ooze act in water deals damage");
	check(rat->buff(kOoze) == nullptr,
	      "Ooze is washed away by its single act in water");
}

// ---------------------------------------------------------------------------
// 2. The hero RejuvenatingSteps branch (Level.java:1194-1208)
// ---------------------------------------------------------------------------

void testHeroRejuvenatingSteps() {
	resetWorld();
	const spd::Ref<OccupancyTestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<hero::Hero> theHero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::hero = theHero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	const int pos = cell(4, 4);
	theHero->pos = pos;
	theHero->HT = 20;
	theHero->HP = 20;
	actors::Actor::add(theHero);

	theHero->talents.add(spd::LinkedHashMap<hero::Talent, int32_t>());
	theHero->talents.get(0).put(hero::Talent::REJUVENATING_STEPS, 2);

	levels::Level::set(pos, levels::Terrain::GRASS, level.get());

	level->occupyCell(*theHero);

	const spd::Ref<actors::buffs::Buff> furrowBuff =
		theHero->buff(kFurrow);
	check(furrowBuff != nullptr,
	      "the talent attaches the RejuvenatingStepsFurrow counter");
	if (furrowBuff != nullptr) {
		const spd::Ref<hero::talent::RejuvenatingStepsFurrow> furrow =
			std::static_pointer_cast<hero::talent::RejuvenatingStepsFurrow>(
				furrowBuff);
		checkEq(static_cast<long long>(furrow->count()), 1,
		        "the furrow counter counts 3 - 2 talent points");
	}

	const spd::Ref<actors::buffs::Buff> cooldownBuff =
		theHero->buff(kCooldown);
	check(cooldownBuff != nullptr,
	      "the talent attaches the RejuvenatingStepsCooldown");
	if (cooldownBuff != nullptr) {
		checkEq(static_cast<long long>(cooldownBuff->cooldown()), 5,
		        "the cooldown is 15 - 5*2 talent points");
	}

	// The branch wrote HIGH_GRASS; the pressCell that follows trampled it.
	checkEq(level->map[static_cast<size_t>(pos)], levels::Terrain::GRASS,
	        "the written HIGH_GRASS is trampled back to GRASS");
}

// ---------------------------------------------------------------------------
// 3. Trap.trigger with a hero present (Trap.java:94-105)
// ---------------------------------------------------------------------------

void testTrapTriggerWithHero() {
	resetWorld();
	const spd::Ref<OccupancyTestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<hero::Hero> theHero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::hero = theHero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	theHero->pos = cell(1, 1);
	actors::Actor::add(theHero);

	const int pos = cell(4, 4);
	levels::Level::set(pos, levels::Terrain::TRAP, level.get());
	const spd::Ref<traps::AlarmTrap> trap = spd::makeRef<traps::AlarmTrap>();
	trap->set(pos);
	level->traps.put(pos, trap);

	const spd::Class* const alarmClass = spd::findClass(kAlarmTrap);
	check(alarmClass != nullptr, "AlarmTrap is registered");
	if (alarmClass == nullptr) return;
	const int countBefore = journal::Bestiary::encounterCount(alarmClass);

	// The reported symptom: a non-delayed trap press with a hero present
	// aborted at Trap::trigger's Bestiary guard.
	level->pressCell(pos);

	check(journal::Bestiary::isSeen(alarmClass), "trigger marks the trap seen");
	checkEq(journal::Bestiary::encounterCount(alarmClass), countBefore + 1,
	        "trigger counts the Bestiary encounter");
	check(!trap->active, "trigger disarmed the trap");
	checkEq(level->map[static_cast<size_t>(pos)],
	        levels::Terrain::INACTIVE_TRAP,
	        "the triggered trap cell is INACTIVE_TRAP (activate was reached)");

	// Java's Bestiary calls are not hero-gated (:101-102): they run with no
	// hero too (the old port skipped them).
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	const int pos2 = cell(5, 5);
	levels::Level::set(pos2, levels::Terrain::TRAP, level.get());
	const spd::Ref<traps::AlarmTrap> trap2 = spd::makeRef<traps::AlarmTrap>();
	trap2->set(pos2);
	level->traps.put(pos2, trap2);

	trap2->trigger();
	checkEq(journal::Bestiary::encounterCount(alarmClass), countBefore + 2,
	        "trigger counts the encounter without a hero as well");
}

// ---------------------------------------------------------------------------
// 4. HighGrass.trample's seed/dew loot (HighGrass.java:127-158)
// ---------------------------------------------------------------------------

void testHighGrassLoot() {
	resetWorld();
	const spd::Ref<OccupancyTestLevel> level = makeOpenLevel(9, 9);
	const int pos = cell(4, 4);

	bool seedDropped = false;
	bool dewDropped = false;
	for (int32_t seed = 1; seed <= 200 && !(seedDropped && dewDropped);
	     ++seed) {
		levels::Level::set(pos, levels::Terrain::HIGH_GRASS, level.get());
		level->heaps.clear();

		watabou::Random::pushGenerator(seed);
		features::HighGrass::trample(*level, pos);
		watabou::Random::popGenerator();

		checkEq(level->map[static_cast<size_t>(pos)], levels::Terrain::GRASS,
		        "trample turns HIGH_GRASS into GRASS");

		const spd::Ref<items::Heap> heap = level->heaps.get(pos);
		if (heap == nullptr) continue;
		for (const spd::Ref<items::Item>& item : heap->items) {
			if (item->isInstanceOf(kPlantSeed)) seedDropped = true;
			if (item->isInstanceOf(kDewdrop)) dewDropped = true;
		}
	}

	check(seedDropped, "the seed roll drops a Plant.Seed");
	check(dewDropped, "the dew roll drops a Dewdrop");
}

}  // namespace

int main() {
	testBurningOnWater();
	testOozeOnWater();
	testHeroRejuvenatingSteps();
	testTrapTriggerWithHero();
	testHighGrassLoot();

	resetWorld();

	if (g_failures == 0) {
		std::printf("test_wave64_occupancy: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave64_occupancy: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
