// Wave 53 lane C: the gameplay soak.
//
// WHAT THIS DOES
//   One deterministic run (fixed seed, headless HAL) is played for hundreds of
//   real actor turns through the real Dungeon/Actor/Level/Hero code, and the
//   world invariants are asserted along the way. Every operation prints a
//   "[soak]" marker first (with the running act count), so a CI abort names
//   the exact step that died.
//
// THE SCRIPT
//   boot    Dungeon::newGame(WARRIOR), Hero::live (Hunger + Regeneration),
//           Actor::init and Dungeon::observe.
//   walk    ~80 adjacent safe steps: the CellSelector input step
//           (Hero::handle + Hero::next) -> HeroAction.Move ->
//           Hero::getCloser -> Char::move -> Level::occupyCell ->
//           Hero::search(false) -> spend.
//   search  intentional Hero::search(true) turns (hunger, time spend).
//   rest    Hero::rest(true) turns with the Regeneration buff.
//   fight   arena-carved rat exchanges: HeroAction.Attack, Char::attack both
//           ways, damage, defense procs and the mob AI.
//   items   belongings iteration, identify, quickslot, Level::drop/Heap.
//   descend InterlevelScene DESCEND into a saved depth-2 copy of the floor.
//   reload  Dungeon::saveAll -> Dungeon::resetRun -> InterlevelScene CONTINUE.
//   end     a scripted death through Hero::die/reallyDie, then a fresh-run
//           Dungeon::win record.
//
// DOCUMENTED SEAMS (why each is skipped instead of soaked)
//   * Item::doPickUp and Item::execute are real since Wave 54, but the leg
//     does not pick up: GameScene::pickUp (the toolbar animation) is still
//     unported (items/Item.cpp) and Potion::drink is still a loud stub
//     (items/potions/Potion.cpp). It exercises the inventory, identify, the
//     quickslot and the real Level::drop/Heap path instead.
//   * Mob::destroy() is real since Wave 54, but the fight keeps the rat alive
//     on purpose: it is a path soak, not a kill test, so the rat's HP is
//     raised out of reach and the survivor retires as an ALLY at the end (the
//     ALLY path skips the enemy-kill bookkeeping by alignment).
//   * Level::spawnMob() is real since Wave 54; the run still sets itself up
//     without the MobSpawner respawner (Dungeon::switchLevel adds one).
//   * The descend is driven from the scene side (InterlevelScene mode +
//     curTransition), the state Level::activateTransition sets before the
//     scene switch; walking onto the exit itself would path through doors.
//
// Deterministic: no real time, a fixed seed, and the script's own xorshift
// RNG for its decisions (the game's Random stream is never drawn by the
// script itself).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <algorithm>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndResurrect.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/FileUtils.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace scenes = game::scenes;
namespace levels = game::levels;
namespace actors = game::actors;
namespace hero_ns = actors::hero;
namespace mobs_ns = actors::mobs;
namespace buffs_ns = actors::buffs;
namespace items_ns = game::items;
namespace features = levels::features;
namespace windows = game::windows;
namespace watabou = spd::game::com::watabou;
namespace utils = watabou::utils;
namespace noosa = watabou::noosa;

using actors::Actor;
using game::Dungeon;
using game::GamesInProgress;
using game::Rankings;
using game::Statistics;
using hero_ns::Hero;
using levels::Level;
using levels::Terrain;

namespace {

// ---------------------------------------------------------------------------
// Harness
// ---------------------------------------------------------------------------

int g_failures = 0;
int g_checks = 0;
int g_acts = 0;   // every act() the scheduler ran (hero, mobs and buffs)
int g_step = 0;   // [soak] marker sequence
bool g_headless = true;  // no GameScene expected while true

// Keep SewerLevel's TU (and its SPD_REGISTER_CLASS initializer) linked:
// Dungeon::loadLevel() names the class only by string through the save
// registry, and a static archive would otherwise drop the TU. Never called
// (the kLink pattern of Dungeon.cpp and tests/levels/test_wave40_level_save).
spd::Ref<levels::SewerLevel> (*volatile const kLinkSewerLevel)() = []() {
	return spd::makeRef<levels::SewerLevel>();
};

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

// The CI-facing marker: an abort in a headless test carries no stack trace,
// so every scripted operation announces itself first.
void stepf(const char* fmt, ...) {
	++g_step;
	std::fprintf(stderr, "[soak] %03d acts=%d ", g_step, g_acts);
	va_list args;
	va_start(args, fmt);
	std::vfprintf(stderr, fmt, args);
	va_end(args);
	std::fprintf(stderr, "\n");
	std::fflush(stderr);
}

// The script's own deterministic RNG (xorshift32): the game's Random stream
// must only be drawn by the game code, so script decisions never touch it.
uint32_t g_rng = 0x53C0A5EDu;
uint32_t rnd() {
	g_rng ^= g_rng << 13;
	g_rng ^= g_rng >> 17;
	g_rng ^= g_rng << 5;
	return g_rng;
}
int rndInt(int n) {
	return n > 0 ? static_cast<int>(rnd() % static_cast<uint32_t>(n)) : 0;
}

// Java: Dungeon.hero != null && Dungeon.hero.isAlive() -- the Actor keep-going
// condition GameScene installs; the headless driver needs it too, or
// processOne() stops after every single act.
bool heroAliveCheck() {
	return Dungeon::hero != nullptr && Dungeon::hero->isAlive();
}

// ---------------------------------------------------------------------------
// Invariants
// ---------------------------------------------------------------------------

void invariants() {
	if (Dungeon::hero == nullptr) return;

	check(Dungeon::level != nullptr, "invariant: a hero implies a level");
	if (Dungeon::level == nullptr) return;

	const int len = Dungeon::level->length();
	check(Dungeon::hero->pos >= 0 && Dungeon::hero->pos < len,
	      "invariant: the hero stands inside the level");
	check(Dungeon::hero->HT > 0, "invariant: the hero has positive max HP");
	check(Dungeon::hero->HP >= 0, "invariant: HP is never negative here");
	// Berserk can keep a 0-HP hero alive in Java; this run never has it.
	check(Dungeon::hero->isAlive() == (Dungeon::hero->HP > 0),
	      "invariant: the hero is alive exactly when HP > 0");
	check(Actor::now() >= 0.0f, "invariant: the scheduler clock is sane");
	check(Dungeon::depth >= 1 && Dungeon::depth <= 26,
	      "invariant: the run is on a real dungeon floor");

	if (g_headless) {
		check(scenes::GameScene::scene == nullptr,
		      "invariant: no GameScene leaks into the headless legs");
	}
}

// One act at a time until the hero parks (ready with no queued action), dies
// or the budget runs out. Between acts the scheduler may run mobs and buffs;
// the Java thread would park on an act returning false and be woken by the
// next input, which here is the next loop iteration (the GameScene frame
// boundary).
int pump(const char* where, int maxActs) {
	(void)where;
	int acts = 0;
	while (acts < maxActs) {
		if (Dungeon::hero == nullptr) break;
		if (!Dungeon::hero->isAlive()) break;
		// A queued action runs even while ready_ is still true: Hero::act()
		// flips it false when it starts executing. Only a ready hero with
		// nothing queued is parked.
		if (Dungeon::hero->ready_ && Dungeon::hero->curAction == nullptr) {
			break;
		}

		const bool more = Actor::processOne();
		++acts;
		++g_acts;
		if ((acts % 10) == 0) invariants();

		if (!more) {
			if (Dungeon::hero->ready_ &&
			    Dungeon::hero->curAction == nullptr) {
				break;
			}
			// Nothing else can ever act: the scheduler is empty.
			if (Actor::all().isEmpty()) break;
		}
	}
	return acts;
}

// Exactly CellSelector's input step (CellSelector.cpp:476-484): queue the
// action, then unpark the scheduler with Hero::next() -- it clears the parked
// `current` that would otherwise keep Actor::processing() true forever.
void queueHeroAction(Hero& hero, int cell) {
	if (hero.handle(cell)) {
		hero.next();
	}
}

// Keeps the hero in the state a player would keep it in between scripted
// legs: fed (Hunger really acts every turn) and off the death path (the
// scripted ends are the only deaths this soak is allowed to reach).
void feedHero() {
	if (Dungeon::hero == nullptr) return;

	const spd::Ref<buffs_ns::Buff> h = Dungeon::hero->buff(
	    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger");
	if (h != nullptr) {
		auto* const hunger = static_cast<buffs_ns::Hunger*>(h.get());
		if (hunger->hunger() >
		    static_cast<int>(buffs_ns::Hunger::HUNGRY / 2.0f)) {
			hunger->satisfy(buffs_ns::Hunger::HUNGRY);
		}
	}

	if (Dungeon::hero->HP < Dungeon::hero->HT / 2) {
		Dungeon::hero->HP = Dungeon::hero->HT;
	}
}

// ---------------------------------------------------------------------------
// Terrain safety
// ---------------------------------------------------------------------------

// A cell the hero can step onto without entering a loud-refusal branch of
// Level::occupyCell/pressCell (traps, plants, tall grass, wells, blobs, locked
// doors, transitions, heaps) or a HeroAction other than Move (mobs, heaps,
// alchemy, transitions).
bool cellIsSafe(Level& level, int cell) {
	if (cell < 0 || cell >= level.length()) return false;
	const size_t at = static_cast<size_t>(cell);

	if (!level.passable[at]) return false;
	if (level.pit[at]) return false;
	if (level.traps.get(cell) != nullptr) return false;
	if (level.plants.get(cell) != nullptr) return false;
	if (level.heaps.get(cell) != nullptr) return false;
	if (level.getTransition(cell) != nullptr) return false;
	if (Actor::findChar(cell) != nullptr) return false;

	for (const auto& entry : level.blobs) {
		if (entry.value != nullptr && entry.value->volume > 0 &&
		    actors::blobs::Blob::volumeAt(cell, entry.key) > 0) {
			return false;
		}
	}

	// Door cells are excluded on purpose: entering one leaves the hero on an
	// OPEN_DOOR tile, and Char::move() refuses the next step from there
	// (Door::leave is unported).
	switch (level.map[at]) {
	case Terrain::EMPTY:
	case Terrain::EMPTY_DECO:
	case Terrain::ENTRANCE:
	case Terrain::EXIT:
	case Terrain::WATER:
		return true;
	default:
		return false;
	}
}

int pickSafeNeighbour(Level& level, int from, int avoid) {
	std::vector<int> safe;
	for (const int32_t ofs : utils::PathFinder::NEIGHBOURS8) {
		const int cell = from + ofs;
		if (cellIsSafe(level, cell)) safe.push_back(cell);
	}
	if (safe.empty()) return -1;
	if (avoid >= 0 && safe.size() > 1) {
		safe.erase(std::remove(safe.begin(), safe.end(), avoid), safe.end());
	}
	return safe[static_cast<size_t>(rndInt(static_cast<int>(safe.size())))];
}

// ---------------------------------------------------------------------------
// Save-file helpers (the same FNV-1a map identity other save tests use)
// ---------------------------------------------------------------------------

uint32_t hashMap(const Level& level) {
	uint32_t h = 2166136261u;
	for (const int32_t v : level.map) {
		h ^= static_cast<uint32_t>(v);
		h *= 16777619u;
	}
	h ^= static_cast<uint32_t>(level.width());
	h *= 16777619u;
	h ^= static_cast<uint32_t>(level.height());
	return h;
}

// Renders until the given scene predicate holds (the InterlevelScene fades
// take up to SLOW_FADE = 1s; 0.2s frames + margin).
template <class Done>
void renderUntil(noosa::Game& game, Done done, int maxFrames = 60) {
	for (int i = 0; i < maxFrames && !done(); ++i) {
		game.render();
	}
}

// ---------------------------------------------------------------------------
// Leg 0: Dungeon::init, the fresh-run entry InterlevelScene uses
// ---------------------------------------------------------------------------

void initLeg() {
	stepf("leg 0: Dungeon::init (the fresh-run entry)");
	Dungeon::resetRun();
	GamesInProgress::selectedClass = hero_ns::HeroClass::WARRIOR;
	Dungeon::seed = 0x45C0DE;
	Dungeon::challenges = 0;
	game::SPDSettings::challenges(0);

	Dungeon::init();

	check(Dungeon::hero != nullptr, "Dungeon::init creates the hero");
	check(Dungeon::hero != nullptr &&
	          Dungeon::hero->heroClass == hero_ns::HeroClass::WARRIOR,
	      "Dungeon::init initialises the selected class");
	check(Dungeon::heroChar() == Dungeon::hero.get(),
	      "Dungeon::init installs the hero-as-Char provider");
	check(Dungeon::hero != nullptr &&
	          Dungeon::hero->buff("com.shatteredpixel.shatteredpixeldungeon."
	                              "actors.buffs.Regeneration") != nullptr,
	      "Dungeon::init's Hero::live attached Regeneration");
	checkEq(Dungeon::depth, 1, "Dungeon::init starts at depth 1");

	Dungeon::resetRun();
	GamesInProgress::selectedClass.reset();
}

// ---------------------------------------------------------------------------
// Leg 1: walk
// ---------------------------------------------------------------------------

void walkLeg(int steps) {
	stepf("leg 1: walk %d safe steps", steps);
	if (Dungeon::hero == nullptr || Dungeon::level == nullptr) {
		check(false, "the walk leg has a run");
		return;
	}
	const spd::Ref<Hero> hero = Dungeon::hero;
	Level& level = *Dungeon::level;

	int moved = 0;
	int avoid = -1;
	for (int i = 1; i <= steps; ++i) {
		if (!hero->isAlive()) break;
		const int target = pickSafeNeighbour(level, hero->pos, avoid);
		if (target < 0) {
			stepf("walk %d/%d: no safe neighbour from %d", i, steps,
			      hero->pos);
			break;
		}
		stepf("walk %d/%d: %d -> %d (hp %d)", i, steps, hero->pos, target,
		      hero->HP);
		queueHeroAction(*hero, target);
		const int before = hero->pos;
		const int acts = pump("walk", 400);
		if (hero->pos == target) {
			++moved;
			avoid = -1;
		} else {
			// The step did not move the hero (e.g. a search interrupted the
			// action): do not immediately retry the same cell.
			avoid = target;
		}
		invariants();
		feedHero();
		(void)before;
		(void)acts;
	}

	stepf("walk done: %d of %d steps moved the hero", moved, steps);
	check(moved >= steps / 2, "the walk leg moved the hero on most steps");
	check(hero->isAlive(), "the hero survived the walk");
}

// ---------------------------------------------------------------------------
// Leg 2: search
// ---------------------------------------------------------------------------

void searchLeg(int times) {
	stepf("leg 2: %d intentional searches", times);
	if (Dungeon::hero == nullptr) {
		check(false, "the search leg has a hero");
		return;
	}
	const spd::Ref<Hero> hero = Dungeon::hero;
	for (int i = 1; i <= times && hero->isAlive(); ++i) {
		stepf("search %d/%d at %d", i, times, hero->pos);
		const bool found = hero->search(true);
		(void)found;
		pump("search", 300);
		invariants();
		feedHero();
	}
	check(hero->isAlive(), "the hero survived the searches");
}

// ---------------------------------------------------------------------------
// Leg 3: rest
// ---------------------------------------------------------------------------

void restLeg(int acts) {
	stepf("leg 3: rest for %d scheduled acts", acts);
	if (Dungeon::hero == nullptr) {
		check(false, "the rest leg has a hero");
		return;
	}
	const spd::Ref<Hero> hero = Dungeon::hero;
	// Half HP so Regeneration has something to heal.
	hero->HP = hero->HT / 2;
	const int hpBefore = hero->HP;

	hero->rest(true);
	check(hero->resting, "rest(true) puts the hero in resting mode");
	for (int i = 0; i < acts && hero->isAlive(); ++i) {
		Actor::processOne();
		++g_acts;
		if ((i % 5) == 4) invariants();
	}
	// The player stopping the rest: interrupt() clears the resting flag.
	hero->interrupt();
	pump("rest-stop", 300);

	check(!hero->resting, "interrupt() ends the rest");
	check(hero->ready_, "the hero parks after the rest");
	check(hero->HP >= hpBefore, "resting never lost the hero HP");
	feedHero();
}

// ---------------------------------------------------------------------------
// Leg 4: fight
// ---------------------------------------------------------------------------

// The arena: a carved 9x9 walled room around the hero's position with a 7x7
// open interior. The original map is restored afterwards, so the run
// continues on the real floor. Returns false when the map is too small.
bool carveArena(Level& level, int center, int& ax, int& ay) {
	const int w = level.width();
	const int h = level.height();
	if (w < 11 || h < 11) return false;

	const int cx = center % w;
	const int cy = center / w;
	ax = std::max(1, std::min(cx - 3, w - 8));
	ay = std::max(1, std::min(cy - 3, h - 8));

	for (int y = ay - 1; y <= ay + 7; ++y) {
		for (int x = ax - 1; x <= ax + 7; ++x) {
			if (x < 0 || y < 0 || x >= w || y >= h) continue;
			const bool interior =
			    x >= ax && x <= ax + 6 && y >= ay && y <= ay + 6;
			level.map[static_cast<size_t>(y * w + x)] =
			    interior ? Terrain::EMPTY : Terrain::WALL;
		}
	}
	level.buildFlagMaps();
	return true;
}

void fightLeg(int rounds) {
	stepf("leg 4: fight %d rounds", rounds);
	if (Dungeon::hero == nullptr || Dungeon::level == nullptr) {
		check(false, "the fight leg has a run");
		return;
	}
	const spd::Ref<Hero> hero = Dungeon::hero;
	Level& level = *Dungeon::level;

	// The starter floor is trap/plant/heap free; the arena relies on that.
	checkEq(static_cast<long long>(level.traps.size), 0,
	        "the fight floor has no traps");
	checkEq(static_cast<long long>(level.plants.size), 0,
	        "the fight floor has no plants");

	// Hero::defenseProc runs the equipped armor's proc (ported in Wave 54).
	// The armor is stashed for the fight so the exchange stays on the base
	// Char/Hero path, then restored.
	const spd::Ref<items_ns::armor::Armor> stashedArmor =
	    hero->belongings.armor_;
	hero->belongings.armor_ = nullptr;

	// A cushion so the exchange soaks paths instead of ending the run: the
	// rat is a real enemy and its hits are real damage. Both are restored.
	const int savedHT = hero->HT;
	const int savedHP = hero->HP;
	hero->HT = 200;
	hero->HP = 200;

	const std::vector<int32_t> savedMap = level.map;
	int ax = 0;
	int ay = 0;
	if (!carveArena(level, hero->pos, ax, ay)) {
		check(false, "the fight level is large enough to carve an arena");
		hero->belongings.armor_ = stashedArmor;
		hero->HT = savedHT;
		hero->HP = savedHP;
		return;
	}
	// Recast the sight on the carved arena so the rat is visible to handle().
	Dungeon::observe();

	// One rat inside the arena, a couple of cells away from the hero.
	spd::Ref<mobs_ns::Rat> rat;
	for (int tries = 0; tries < 50 && rat == nullptr; ++tries) {
		const int cell =
		    ax + rndInt(7) + (ay + rndInt(7)) * level.width();
		if (cell == hero->pos) continue;
		if (!level.passable[static_cast<size_t>(cell)]) continue;
		if (Actor::findChar(cell) != nullptr) continue;
		if (level.distance(cell, hero->pos) < 2) continue;

		rat = spd::makeRef<mobs_ns::Rat>();
		rat->pos = cell;
		// Enough HP that the hero cannot land the killing blow inside the
		// leg: this is a path soak, and a kill would end the exchange early.
		rat->HP = rat->HT = 500;
		level.mobs.add(rat);
		Actor::add(rat);
	}
	check(rat != nullptr, "a rat spawned in the arena");
	if (rat == nullptr) {
		level.map = savedMap;
		level.buildFlagMaps();
		hero->belongings.armor_ = stashedArmor;
		hero->HT = savedHT;
		hero->HP = savedHP;
		return;
	}

	int attacks = 0;
	for (int round = 1; round <= rounds; ++round) {
		if (!hero->isAlive() || !rat->isAlive()) break;
		hero->HP = hero->HT;  // this is a path soak, not a death test
		feedHero();
		stepf("fight %d/%d: hero %d (hp %d) vs rat %d (hp %d)", round,
		      rounds, hero->pos, hero->HP, rat->pos, rat->HP);
		queueHeroAction(*hero, rat->pos);
		if (hero->curAction != nullptr &&
		    hero->curAction->type() == hero_ns::HeroAction::Type::ATTACK) {
			++attacks;
		}
		pump("fight", 400);
		invariants();
	}

	check(attacks > 0, "the fight leg queued real attack actions");
	check(hero->isAlive(), "the hero survived the fight");
	check(rat->isAlive(), "the rat survived (no ENEMY death beside a live hero)");

	// Retire the survivor through the real death path, as an ALLY: Mob::destroy
	// keys its enemy-kill tail on alignment, so an ALLY death skips it cleanly
	// (the ENEMY tail is covered by test_wave54_mob_lifecycle). The death
	// also reads Mob::die()'s GLog gate (an out-of-FOV death refuses), so the
	// survivor is first recast into view next to the hero.
	stepf("fight: retiring the rat as an ally");
	Dungeon::observe();
	for (const int32_t ofs : utils::PathFinder::NEIGHBOURS8) {
		const int cell = hero->pos + ofs;
		if (cell < 0 || cell >= level.length()) continue;
		if (level.passable[static_cast<size_t>(cell)] &&
		    Actor::findChar(cell) == nullptr) {
			rat->pos = cell;
			break;
		}
	}
	rat->alignment = actors::Char::Alignment::ALLY;
	rat->HP = 1;
	rat->die();
	check(!level.mobs.contains(rat), "the retired rat left the level");
	rat = nullptr;

	level.map = savedMap;
	level.buildFlagMaps();
	check(level.map.size() == savedMap.size(), "the arena map is restored");
	hero->belongings.armor_ = stashedArmor;
	check(hero->belongings.armor_ == stashedArmor, "the armor is back");
	hero->HT = savedHT;
	hero->HP = savedHP;
	checkEq(hero->HT, savedHT, "the fight cushion is restored");
}

// ---------------------------------------------------------------------------
// Leg 5: items
// ---------------------------------------------------------------------------

void itemsLeg() {
	stepf("leg 5: inventory / identify / quickslot / heap");
	if (Dungeon::hero == nullptr || Dungeon::level == nullptr) {
		check(false, "the items leg has a run");
		return;
	}
	const spd::Ref<Hero> hero = Dungeon::hero;
	Level& level = *Dungeon::level;

	// 5a: the real inventory iterator visits every carried item; identify is
	// the real (per-item virtual) path.
	int carried = 0;
	for (hero_ns::Belongings::ItemIterator it = hero->belongings.iterator();
	     it.hasNext();) {
		const spd::Ref<items_ns::Item> item = it.next();
		check(item != nullptr, "the inventory iterator never yields null");
		if (item == nullptr) continue;
		++carried;
		item->identify(false);
	}
	check(carried > 0, "the starting hero carries items");

	// 5b: the quickslot was seeded by HeroClass::initHero.
	int slotted = 0;
	for (int slot = 0; slot < game::QuickSlot::SIZE; ++slot) {
		if (Dungeon::quickslot.getItem(slot) != nullptr) ++slotted;
	}
	check(slotted > 0, "the quickslot was seeded");

	// 5c: the real drop path -- an item becomes a Heap on the floor, then the
	// heap is taken out again so the walk predicate stays clear of it.
	int dropCell = -1;
	for (const int32_t ofs : utils::PathFinder::NEIGHBOURS8) {
		const int cell = hero->pos + ofs;
		if (cellIsSafe(level, cell)) {
			dropCell = cell;
			break;
		}
	}
	check(dropCell >= 0, "a safe drop cell exists");
	if (dropCell >= 0) {
		const spd::Ref<items_ns::Item> sword =
		    spd::makeRef<items_ns::weapon::melee::WornShortsword>();
		const spd::Ref<items_ns::Heap> heap = level.drop(sword, dropCell);
		check(heap != nullptr, "Level::drop returns a heap");
		check(heap != nullptr && heap->size() == 1,
		      "the heap holds the dropped item");
		check(heap != nullptr && heap->peek() == sword,
		      "the heap keeps the item identity");
		level.heaps.remove(dropCell);
		check(level.heaps.get(dropCell) == nullptr,
		      "the heap is removed again");
	}
}

// ---------------------------------------------------------------------------
// Legs 6-7: descend through InterlevelScene, then save/reload
// ---------------------------------------------------------------------------

void descendAndReloadLeg(noosa::Game& game, int slot) {
	stepf("leg 6: descend through InterlevelScene");
	if (Dungeon::hero == nullptr || Dungeon::level == nullptr) {
		check(false, "the descend leg has a run");
		return;
	}

	GamesInProgress::curSlot = slot;
	GamesInProgress::slotStates.clear();

	// Save the current floor under depth 2: DESCEND then loads a real saved
	// floor through the same file path Java uses (no level generation here,
	// which is pinned elsewhere).
	const spd::Ref<Level> depth1 = Dungeon::level;
	const uint32_t depth2Hash = hashMap(*depth1);
	Dungeon::depth = 2;
	Dungeon::saveLevel(slot);
	check(Dungeon::saveLoadError.empty(), "the depth-2 floor saved");
	Dungeon::depth = 1;
	if (!Dungeon::saveLoadError.empty()) return;
	Dungeon::generatedLevels.add(2);  // levelId(2, 0)

	const spd::Ref<features::LevelTransition> exit =
	    depth1->getTransition(features::LevelTransition::Type::REGULAR_EXIT);
	check(exit != nullptr, "the depth-1 floor has a regular exit");
	if (exit == nullptr) return;
	checkEq(exit->destDepth, 2, "the regular exit leads to depth 2");

	scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::DESCEND;
	scenes::InterlevelScene::curTransition = exit;
	noosa::Game::switchScene(&scenes::InterlevelScene::createScene);
	game.render();  // create(): the synchronous loading runs descend()

	checkEq(Dungeon::depth, 2, "descend moved the run to depth 2");
	check(scenes::InterlevelScene::curTransition == nullptr,
	      "descend consumed the transition");
	check(Dungeon::hero != nullptr, "descend kept the hero");
	check(Dungeon::level != nullptr && hashMap(*Dungeon::level) == depth2Hash,
	      "descend loaded the saved depth-2 map");
	if (Dungeon::hero == nullptr || Dungeon::level == nullptr) return;

	renderUntil(game, []() { return scenes::GameScene::scene != nullptr; });
	check(scenes::GameScene::scene != nullptr,
	      "the fade-out lands on the depth-2 GameScene");
	g_headless = false;

	// ---------------------------------------------------------- save/reload
	stepf("leg 7: save and CONTINUE");
	check(Dungeon::hero != nullptr && Dungeon::hero->isAlive(),
	      "the hero is alive for the quicksave");
	Dungeon::saveAll();
	check(Dungeon::saveLoadError.empty(), "the depth-2 quicksave succeeded");

	GamesInProgress::slotStates.clear();
	{
		const spd::Ref<GamesInProgress::Info> info =
		    GamesInProgress::check(slot);
		check(info != nullptr, "the slot metadata reads back");
		if (info != nullptr) {
			checkEq(info->depth, 2, "the saved run is at depth 2");
			check(info->heroClass.has_value() &&
			          *info->heroClass ==
			              hero_ns::HeroClass::WARRIOR,
			      "the saved run is the warrior");
		}
	}

	const int savedHp = Dungeon::hero->HP;
	const int savedLvl = Dungeon::hero->lvl;
	const int savedPos = Dungeon::hero->pos;
	const uint32_t savedMap = hashMap(*Dungeon::level);

	Dungeon::resetRun();
	check(Dungeon::hero == nullptr, "resetRun drops the run");
	GamesInProgress::slotStates.clear();

	scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::CONTINUE;
	GamesInProgress::curSlot = slot;
	noosa::Game::switchScene(&scenes::InterlevelScene::createScene);
	game.render();  // create(): the synchronous loading runs restore()

	check(Dungeon::hero != nullptr, "CONTINUE restores the hero");
	checkEq(Dungeon::depth, 2, "CONTINUE restores the depth");
	check(Dungeon::hero != nullptr &&
	          Dungeon::hero->heroClass == hero_ns::HeroClass::WARRIOR,
	      "CONTINUE restores the hero class");
	checkEq(Dungeon::hero != nullptr ? Dungeon::hero->HP : -1, savedHp,
	        "CONTINUE restores the hero HP");
	checkEq(Dungeon::hero != nullptr ? Dungeon::hero->lvl : -1, savedLvl,
	        "CONTINUE restores the hero level");
	checkEq(Dungeon::hero != nullptr ? Dungeon::hero->pos : -1, savedPos,
	        "CONTINUE restores the hero position");
	check(Dungeon::level != nullptr && hashMap(*Dungeon::level) == savedMap,
	      "CONTINUE restores the same floor map");
	invariants();

	renderUntil(game, []() { return scenes::GameScene::scene != nullptr; });
	check(scenes::GameScene::scene != nullptr, "CONTINUE lands on GameScene");
}

// ---------------------------------------------------------------------------
// Leg 8: the scripted death
// ---------------------------------------------------------------------------

void deathLeg() {
	stepf("leg 8: scripted death through Hero::die/reallyDie");
	if (Dungeon::hero == nullptr || Dungeon::level == nullptr) {
		check(false, "the death leg has a hero and a level");
		return;
	}
	const spd::Ref<Hero> hero = Dungeon::hero;

	// An ankh would divert die() into the WndResurrect window instead of
	// reallyDie; the death probe wants the real end. The warrior's starting
	// kit has none, so this loop is only a guard.
	for (hero_ns::Belongings::ItemIterator it = hero->belongings.iterator();
	     it.hasNext();) {
		const spd::Ref<items_ns::Item> item = it.next();
		if (item != nullptr &&
		    item->isInstanceOf(
		        "com.shatteredpixel.shatteredpixeldungeon.items.Ankh")) {
			it.remove();
		}
	}
	windows::WndResurrect::instance = nullptr;

	const int recordsBefore = game::Rankings::INSTANCE.records.size();

	stepf("death: the killing blow (hp %d -> 0)", hero->HP);
	hero->HP = 1;
	hero->damage(1000,
	             actors::Char::DamageSource(
	                 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat"));

	check(Dungeon::hero != nullptr && !Dungeon::hero->isAlive(),
	      "the scripted hit killed the hero");
	checkEq(Dungeon::hero != nullptr ? Dungeon::hero->HP : -1, 0,
	        "the dead hero has 0 HP");
	check(windows::WndResurrect::instance == nullptr,
	      "the death reached reallyDie (no resurrect window)");
	check(scenes::GameScene::scene == nullptr ||
	          scenes::GameScene::scene->gameOverShown(),
	      "the live GameScene shows the game-over overlay");
	check(!game::GamesInProgress::gameExists(game::GamesInProgress::curSlot),
	      "reallyDie deleted the run's save");
	checkEq(game::Rankings::INSTANCE.records.size(), recordsBefore,
	        "a plain death submits no ranking record itself");
}

// ---------------------------------------------------------------------------
// Leg 9: the win record on a fresh run
// ---------------------------------------------------------------------------

void winLeg(int slot) {
	stepf("leg 9: fresh-run win record");
	Dungeon::resetRun();
	game::GamesInProgress::slotStates.clear();
	game::GamesInProgress::curSlot = slot;
	Dungeon::seed = 0x45C0DE;
	Dungeon::challenges = 0;
	game::SPDSettings::challenges(0);
	Dungeon::newGame(hero_ns::HeroClass::WARRIOR);
	check(Dungeon::hero != nullptr, "the win run has a hero");
	if (Dungeon::hero == nullptr) return;

	game::Rankings::INSTANCE.unload();
	const spd::Class* const cause = spd::findClass(
	    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero");
	check(cause != nullptr, "the win cause class is registered");
	game::Statistics::gameWon = false;

	Dungeon::win(cause);

	check(game::Statistics::gameWon, "Dungeon::win marks the run won");
	checkEq(game::Rankings::INSTANCE.records.size(), 1,
	        "the win submits one ranking record");
	if (game::Rankings::INSTANCE.records.size() == 1) {
		const spd::Ref<game::Rankings::Record> rec =
		    game::Rankings::INSTANCE.records.get(0);
		check(rec->win, "the record is a win");
		check(rec->cause == cause, "the record keeps the cause");
		check(rec->score > 0, "the winning record has a score");
	}
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	const int savedInterfaceSize = game::SPDSettings::interfaceSize();

	// Every save/rankings/settings file lives under a scratch directory, so
	// the repository stays clean.
	const std::filesystem::path saveDir =
	    std::filesystem::temp_directory_path() / "spd_wave53_soak";
	std::filesystem::remove_all(saveDir);
	hal_stub_files_reset(saveDir.string().c_str());
	utils::FileUtils::setDefaultFileProperties(
	    utils::FileUtils::FileType::Local, spd::String(""));

	Dungeon::resetRun();
	game::GamesInProgress::slotStates.clear();
	game::GamesInProgress::selectedClass.reset();
	game::Rankings::INSTANCE.unload();
	game::Statistics::reset();
	Dungeon::seed = 0x45C0DE;
	Dungeon::challenges = 0;
	Dungeon::daily = Dungeon::dailyReplay = false;
	Dungeon::customSeedText = spd::String("");
	game::SPDSettings::customSeed("");
	game::SPDSettings::challenges(0);
	game::SPDSettings::intro(false);
	noosa::Game::realTime = 1700000000000LL;

	// The scene host is created before the run, like the real boot order; the
	// headless legs never render it.
	noosa::Game game(&scenes::TitleScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(0.2f);

	// ------------------------------------------------------------------
	// Boot
	// ------------------------------------------------------------------
	(void)kLinkSewerLevel;
	initLeg();
	stepf("boot: Dungeon::newGame(WARRIOR)");
	const spd::Ref<levels::RegularLevel> starter =
	    Dungeon::newGame(hero_ns::HeroClass::WARRIOR);
	check(starter != nullptr, "newGame returns the starter floor");
	check(Dungeon::hero != nullptr, "newGame installs the hero");
	check(Dungeon::level != nullptr, "newGame installs the floor");
	checkEq(Dungeon::depth, 1, "the run starts at depth 1");
	check(Dungeon::hero != nullptr &&
	          Dungeon::hero->heroClass == hero_ns::HeroClass::WARRIOR,
	      "the run's hero is the warrior");
	check(Dungeon::heroChar() == Dungeon::hero.get(),
	      "newGame installs the hero-as-Char provider");

	if (Dungeon::hero != nullptr) {
		stepf("boot: Hero::live (Hunger + Regeneration)");
		Dungeon::hero->live();
		check(Dungeon::hero->buff("com.shatteredpixel.shatteredpixeldungeon."
		                          "actors.buffs.Regeneration") != nullptr,
		      "the hero carries Regeneration");
		check(Dungeon::hero->buff("com.shatteredpixel.shatteredpixeldungeon."
		                          "actors.buffs.Hunger") != nullptr,
		      "the hero carries Hunger");
	}

	stepf("boot: Actor::init + Dungeon::observe");
	Actor::init();
	Actor::setHeroAliveCheck(&heroAliveCheck);
	Dungeon::observe();
	checkEq(static_cast<long long>(Dungeon::hero->fieldOfView.size()),
	        static_cast<long long>(Dungeon::level->length()),
	        "observe aliases the hero's field of view");
	invariants();

	// ------------------------------------------------------------------
	// The playable legs on the starter floor
	// ------------------------------------------------------------------
	walkLeg(80);
	searchLeg(12);
	restLeg(25);
	fightLeg(10);
	itemsLeg();
	check(Dungeon::hero == nullptr || Dungeon::hero->ready_ ||
	          !Dungeon::hero->isAlive(),
	      "the playable legs leave the hero ready");

	// ------------------------------------------------------------------
	// Descend, save/reload, end
	// ------------------------------------------------------------------
	descendAndReloadLeg(game, 1);
	deathLeg();
	// The GameScene teardown happens while the run it drew is still installed;
	// the win leg below then starts a fresh run with no scene.
	game.destroy();
	check(scenes::GameScene::scene == nullptr, "destroy clears the GameScene");
	winLeg(2);

	// ------------------------------------------------------------------
	// Teardown
	// ------------------------------------------------------------------
	Actor::setHeroAliveCheck(nullptr);
	Dungeon::resetRun();
	game::GamesInProgress::selectedClass.reset();
	game::Rankings::INSTANCE.unload();
	game::SPDSettings::interfaceSize(savedInterfaceSize);
	std::filesystem::remove_all(saveDir);

	std::printf("wave53_soak: %d checks, %d failures, %d actor turns\n",
	            g_checks, g_failures, g_acts);
	return g_failures == 0 ? 0 : 1;
}
