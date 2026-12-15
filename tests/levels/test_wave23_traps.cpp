// Headless test for the wave-23 traps:
//   levels/traps/ShockingTrap, StormTrap, RockfallTrap, GrimTrap, WarpingTrap.
//
// WHAT THIS PINS
//   * each trap's instance-initializer data: color, shape and the
//     canBeHidden/avoidsClosedSpaces flags;
//   * class identity: javaClassName(), isInstanceOf() (own name, the Java
//     superclass chain, Trap, and not a Mob) and the messageClass() chain;
//   * the Messages text: name() and desc() resolve for every trap;
//   * registry construction AND a registry round-trip for all five names
//     (each .cpp registers itself, so the generated registry has no stub for
//     them): factory() -> set(pos) -> storeInBundle -> fresh factory() ->
//     restoreFromBundle -> pos survives;
//   * the base Trap bundle round-trip (pos/visible/active);
//   * ShockingTrap::activate(): Electricity seeded with 10 on all nine
//     non-solid neighbours (volume 90), the Mob hazard tracker, and one
//     evolve applies Paralysis; on an edge-interior cell the five solid
//     neighbours are skipped (volume 40);
//   * StormTrap::activate(): the distance-2 flood seeds Electricity with 20
//     on all 25 reachable cells (volume 500), both a near and a far Mob get
//     the hazard tracker, and one evolve paralyses both;
//   * RockfallTrap::activate()'s 5x5 fallback when the trap is not in the
//     level's trap map: every Mob within distance 2 takes damage and gets
//     Paralysis, a Mob on a solid cell is skipped; and the RegularLevel
//     branch when the trap IS on the ground: only the room's points are hit,
//     not a Mob two cells away that the 5x5 fallback would have hit;
//   * GrimTrap::activate(): the char on the trap cell is damaged by
//     round(HT/2 + HP/2) and gets the hazard tracker; with no char on pos the
//     closest reachable char is picked across the map; with no chars nothing
//     happens; a ProbHero (a Hero whose damage() only records) sees the
//     hero-specific 90%-of-HT cap;
//   * WarpingTrap::activate(): the hero-adjacent branch wipes visited and
//     mapped, the far branch leaves them, and Dungeon::observe() is called
//     (through its test hook) -- the adjacent case also runs
//     TeleportationTrap's live teleportChar on the hero, which observes once
//     more.
//
// Every map is 7x7 and every actor/target sits on an interior cell
// (1 <= x,y <= 5): Level::buildFlagMaps() makes the border solid and
// insideMap() excludes it.
//
// FATAL PATHS (run as re-executed subprocesses, because spd::throwJavaException
// aborts and this build is -fno-exceptions):
//   * each trap's activate() with Dungeon.level == null (Java's NPE);
//   * WarpingTrap::activate() with Dungeon.hero == null (Java's NPE);
//   * GrimTrap::activate() killing the hero while visible (the Badges/
//     Dungeon.fail/GLog tail the port refuses).
//   A child that walks into a "fatal" case and survives returns the sentinel
//   42, so "the fatal call is missing" is distinguishable from "the child
//   crashed as expected". The parent accepts any nonzero code except -1 and
//   the two sentinels: Windows aborts can return negative NTSTATUS values
//   such as 0xc0000409, so `rc > 0` would be wrong.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GrimTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/RockfallTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ShockingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/StormTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WarpingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/PathFinder.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace traps = levels::traps;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace blobs = actors::blobs;
namespace wutils = spd::game::com::watabou::utils;

const char* const kTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap";
const char* const kTeleportationName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.TeleportationTrap";
const char* const kShockingName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ShockingTrap";
const char* const kStormName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.StormTrap";
const char* const kRockfallName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.RockfallTrap";
const char* const kGrimName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GrimTrap";
const char* const kWarpingName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.WarpingTrap";
const char* const kMobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

const char* const kHazard =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Level/world scaffolding
// ---------------------------------------------------------------------------

// A minimal concrete Level: Level itself is abstract (build/createMobs/
// createItems), exactly like Java.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestWave23TrapsLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A minimal RegularLevel: painter() is the only pure virtual it adds.
class TestRegularLevel : public levels::RegularLevel {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestWave23RegularLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	spd::Ref<levels::painters::Painter> painter() override { return nullptr; }

	void addRoom(const RoomRef& room) { rooms_.add(room); }
};

// A minimal Room: paint() is pure and javaClassName() comes from Bundlable.
class TestRoom : public levels::rooms::Room {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.rooms."
		       "TestWave23Room";
	}

	void paint(levels::Level&) override {}
};

// Saves/restores the Dungeon statics every case touches. Actor::clear() also
// makes findChar() deterministic per case.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<spdn::actors::hero::Hero> oldHero;
	int32_t oldDepth;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level),
	      oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::depth = 1;
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::depth = oldDepth;
	}
};

// Dungeon::observe() is a loud stub without a hook; the warping trap calls it.
int g_observeCalls = 0;
void countObserve() { ++g_observeCalls; }

struct ObserveScope {
	ObserveScope() { spdn::Dungeon::setObserveHookForTest(&countObserve); }
	~ObserveScope() { spdn::Dungeon::setObserveHookForTest(nullptr); }
};

// An all-floor level installed as Dungeon.level. buildFlagMaps() gives the
// passable/solid arrays PathFinder and the trap solid gates read (the map
// borders become solid, as in Java). Default 7x7 so every interior cell is
// valid; actors/targets must stay at 1 <= x,y <= w-2.
template <class T>
spd::Ref<T> installLevelType(int w = 7, int h = 7) {
	const spd::Ref<T> level = spd::makeRef<T>();
	level->setSize(w, h);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

spd::Ref<TestLevel> installLevel(int w = 7, int h = 7) {
	return installLevelType<TestLevel>(w, h);
}

spd::Ref<mobs::Rat> addRat(int pos, int hp = 100) {
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = pos;
	rat->HP = hp;
	rat->HT = hp;
	actors::Actor::add(rat);
	return rat;
}

// ---------------------------------------------------------------------------
// Shared identity/save surface
// ---------------------------------------------------------------------------

// The identity/messages surface every Trap subclass shares.
template <class T>
void checkTrapIdentity(const char* javaName, const char* displayName,
                       const char* superName = kTrapName) {
	T trap;

	check(std::strcmp(trap.javaClassName(), javaName) == 0,
	      "javaClassName is the dotted Java name");
	check(trap.isInstanceOf(javaName), "isInstanceOf own name");
	check(trap.isInstanceOf(kTrapName), "isInstanceOf Trap");
	check(!trap.isInstanceOf(kMobName), "a trap is not a Mob");

	const spdn::messages::MessageClass* const chain = trap.messageClass();
	check(chain != nullptr && std::strcmp(chain->name, javaName) == 0,
	      "messageClass starts at the trap's own name");
	check(chain != nullptr && chain->superclass != nullptr &&
	          std::strcmp(chain->superclass->name, superName) == 0,
	      "messageClass links onto the Java superclass");

	const spd::String name = trap.name();
	check(name.equals(displayName), "name() resolves through Messages");

	const spd::String desc = trap.desc();
	check(!desc.isEmpty() &&
	          !desc.equals(spdn::messages::Messages::NO_TEXT_FOUND),
	      "desc() resolves through Messages");
}

// The base Trap save keys (pos/visible/active) survive a bundle round-trip.
template <class T>
void checkBundleRoundTrip() {
	T source;
	source.set(23);
	source.visible = true;
	source.active = false;

	spd::Bundle bundle;
	source.storeInBundle(bundle);

	T restored;
	restored.restoreFromBundle(bundle);
	check(restored.pos == 23, "bundle restores pos");
	check(restored.visible, "bundle restores visible");
	check(!restored.active, "bundle restores active");
}

// Registry round-trip: the name resolves, the factory constructs the right
// class, and state stored through one instance restores through a fresh one.
void checkRegistryRoundTrip(const char* javaName) {
	spd::Class* const cls = spd::findClass(javaName);
	check(cls != nullptr, "the trap class is registered by hand");
	if (cls == nullptr) return;

	const std::unique_ptr<spd::Bundlable> obj(cls->factory());
	check(obj != nullptr, "the registered factory constructs");
	if (!obj) return;
	check(std::strcmp(obj->javaClassName(), javaName) == 0,
	      "the constructed object keeps its Java name");

	traps::Trap* const trap = static_cast<traps::Trap*>(obj.get());
	trap->set(31);

	spd::Bundle saved;
	obj->storeInBundle(saved);

	const std::unique_ptr<spd::Bundlable> restored(cls->factory());
	restored->restoreFromBundle(saved);
	check(std::strcmp(restored->javaClassName(), javaName) == 0,
	      "the restored object keeps its Java name");
	check(static_cast<traps::Trap*>(restored.get())->pos == 31,
	      "the registry round-trip restores pos");
}

void testIdentityAndRegistry() {
	checkTrapIdentity<traps::ShockingTrap>(kShockingName, "shocking trap");
	checkTrapIdentity<traps::StormTrap>(kStormName, "storm trap");
	checkTrapIdentity<traps::RockfallTrap>(kRockfallName, "rockfall trap");
	checkTrapIdentity<traps::GrimTrap>(kGrimName, "grim trap");
	checkTrapIdentity<traps::WarpingTrap>(kWarpingName, "warping trap",
	                                     kTeleportationName);

	checkRegistryRoundTrip(kShockingName);
	checkRegistryRoundTrip(kStormName);
	checkRegistryRoundTrip(kRockfallName);
	checkRegistryRoundTrip(kGrimName);
	checkRegistryRoundTrip(kWarpingName);
}

void testBundleRoundTrips() {
	checkBundleRoundTrip<traps::ShockingTrap>();
	checkBundleRoundTrip<traps::StormTrap>();
	checkBundleRoundTrip<traps::RockfallTrap>();
	checkBundleRoundTrip<traps::GrimTrap>();
	checkBundleRoundTrip<traps::WarpingTrap>();
}

// ---------------------------------------------------------------------------
// ShockingTrap
// ---------------------------------------------------------------------------

void testShockingTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	traps::ShockingTrap fields;
	check(fields.color == traps::Trap::YELLOW, "ShockingTrap color is YELLOW");
	check(fields.shape == traps::Trap::DOTS, "ShockingTrap shape is DOTS");

	const spd::Ref<traps::ShockingTrap> trap =
		spd::makeRef<traps::ShockingTrap>();
	trap->set(24);  // (3,3)

	const spd::Ref<mobs::Rat> rat = addRat(24);

	trap->activate();

	spd::Class* const electricityClass = spd::findClass(kElectricity);
	check(electricityClass != nullptr, "Electricity is registered");
	if (electricityClass == nullptr) return;

	const spd::Ref<blobs::Blob> electricity =
		level->blobs.get(electricityClass);
	check(electricity != nullptr, "ShockingTrap seeds an Electricity blob");
	if (electricity == nullptr) return;

	check(electricity->cur[24] == 10, "the trap cell is seeded with 10");
	check(electricity->cur[16] == 10, "a diagonal neighbour is seeded with 10");
	check(electricity->cur[32] == 10, "another neighbour is seeded with 10");
	check(electricity->volume == 9 * 10, "nine non-solid neighbours at 10");
	check(rat->buff(kHazard) != nullptr,
	      "a Mob on a seeded cell gets the hazard tracker");

	// One evolve of the seeded blob shocks the Mob standing in the field.
	electricity->act();
	check(rat->buff(kParalysis) != nullptr,
	      "evolving Electricity applies Paralysis to the Mob");
}

// A trap on an edge-interior cell still respects the solid border: half of its
// NEIGHBOURS9 are walls, so only the four passable cells are seeded.
void testShockingTrapSolidGate() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::ShockingTrap> trap =
		spd::makeRef<traps::ShockingTrap>();
	trap->set(8);  // (1,1)

	trap->activate();

	spd::Class* const electricityClass = spd::findClass(kElectricity);
	check(electricityClass != nullptr, "Electricity is registered");
	if (electricityClass == nullptr) return;

	const spd::Ref<blobs::Blob> electricity =
		level->blobs.get(electricityClass);
	check(electricity != nullptr, "the edge trap still seeds Electricity");
	if (electricity == nullptr) return;

	check(electricity->cur[0] == 0, "a solid neighbour is not seeded");
	check(electricity->cur[7] == 0, "a solid neighbour is not seeded");
	check(electricity->cur[8] == 10, "the trap cell itself is seeded");
	check(electricity->volume == 4 * 10,
	      "only the four non-solid neighbours are seeded");
}

// ---------------------------------------------------------------------------
// StormTrap
// ---------------------------------------------------------------------------

void testStormTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	traps::StormTrap fields;
	check(fields.color == traps::Trap::YELLOW, "StormTrap color is YELLOW");
	check(fields.shape == traps::Trap::STARS, "StormTrap shape is STARS");

	const spd::Ref<traps::StormTrap> trap = spd::makeRef<traps::StormTrap>();
	trap->set(24);  // (3,3)

	const spd::Ref<mobs::Rat> centerRat = addRat(24);
	const spd::Ref<mobs::Rat> outerRat = addRat(40);  // (5,5), two steps away

	trap->activate();

	// limit 2 keeps exactly the cells at Chebyshev distance <= 2.
	const std::vector<int32_t>& distance = wutils::PathFinder::distance;
	check(distance[24] == 0, "the trap cell is at distance 0");
	check(distance[40] == 2, "a diagonal cell two steps away is at distance 2");
	check(distance[0] == spd::Integer::MAX_VALUE,
	      "the solid border is unreachable");

	spd::Class* const electricityClass = spd::findClass(kElectricity);
	check(electricityClass != nullptr, "Electricity is registered");
	if (electricityClass == nullptr) return;

	const spd::Ref<blobs::Blob> electricity =
		level->blobs.get(electricityClass);
	check(electricity != nullptr, "StormTrap seeds an Electricity blob");
	if (electricity == nullptr) return;

	check(electricity->cur[24] == 20, "the trap cell is seeded with 20");
	check(electricity->cur[40] == 20, "the far cell is seeded with 20");
	check(electricity->volume == 25 * 20,
	      "all 25 cells within distance 2 are seeded with 20");
	check(centerRat->buff(kHazard) != nullptr,
	      "a Mob on a seeded cell gets the hazard tracker");
	check(outerRat->buff(kHazard) != nullptr,
	      "a Mob two cells away also gets the hazard tracker");

	electricity->act();
	check(centerRat->buff(kParalysis) != nullptr,
	      "evolving Electricity paralyses the Mob on the trap cell");
	check(outerRat->buff(kParalysis) != nullptr,
	      "evolving Electricity paralyses the Mob two cells away");
}

// ---------------------------------------------------------------------------
// RockfallTrap
// ---------------------------------------------------------------------------

void testRockfallTrapFallback() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	traps::RockfallTrap fields;
	check(fields.color == traps::Trap::GREY, "RockfallTrap color is GREY");
	check(fields.shape == traps::Trap::DIAMOND,
	      "RockfallTrap shape is DIAMOND");
	check(!fields.canBeHidden, "RockfallTrap cannot be hidden");
	check(fields.avoidsClosedSpaces,
	      "RockfallTrap avoids closed spaces");

	// NOT in level->traps: Java's onGround is false, so the 5x5 fallback runs.
	const spd::Ref<traps::RockfallTrap> trap =
		spd::makeRef<traps::RockfallTrap>();
	trap->set(24);  // (3,3)

	const spd::Ref<mobs::Rat> centerRat = addRat(24);
	const spd::Ref<mobs::Rat> farRat = addRat(40);  // (5,5)

	// A wall at (2,2) keeps that cell out of the distance map.
	level->map[16] = levels::Terrain::WALL;
	level->buildFlagMaps();
	const spd::Ref<mobs::Rat> walledRat = addRat(16);

	spdn::Dungeon::depth = 1;
	trap->activate();

	check(centerRat->HP < 100, "the Mob on the trap cell is damaged");
	check(farRat->HP < 100, "a Mob two cells away is damaged");
	check(walledRat->HP == 100, "a Mob on a solid cell is not damaged");
	check(centerRat->buff(kParalysis) != nullptr,
	      "the damaged Mob is paralysed");
	check(farRat->buff(kParalysis) != nullptr,
	      "the far damaged Mob is paralysed");
	check(walledRat->buff(kParalysis) == nullptr,
	      "the untouched Mob is not paralysed");
	check(centerRat->buff(kHazard) != nullptr,
	      "a damaged Mob gets the hazard tracker");
}

void testRockfallTrapRoom() {
	WorldScope world;
	const spd::Ref<TestRegularLevel> level =
		installLevelType<TestRegularLevel>();

	const spd::Ref<TestRoom> room = spd::makeRef<TestRoom>();
	// Room::inside() is strict, so (1,1) is inside while getPoints() (which
	// is inclusive) covers x,y in [0,2].
	room->set(0, 0, 2, 2);
	level->addRoom(room);

	const spd::Ref<traps::RockfallTrap> trap =
		spd::makeRef<traps::RockfallTrap>();
	trap->set(8);  // (1,1)
	level->traps.put(8, trap);  // onGround == true

	const spd::Ref<mobs::Rat> inRoomRat = addRat(9);   // (2,1)
	const spd::Ref<mobs::Rat> outsideRat = addRat(24);  // (3,3)

	spdn::Dungeon::depth = 1;
	trap->activate();

	check(inRoomRat->HP < 100,
	      "a Mob on one of the room's points is damaged");
	check(outsideRat->HP == 100,
	      "a Mob outside the room is not hit, even though it is within the "
	      "5x5 fallback");
}

// ---------------------------------------------------------------------------
// GrimTrap
// ---------------------------------------------------------------------------

void testGrimTrapDirectTarget() {
	WorldScope world;
	installLevel();

	traps::GrimTrap fields;
	check(fields.color == traps::Trap::GREY, "GrimTrap color is GREY");
	check(fields.shape == traps::Trap::LARGE_DOT,
	      "GrimTrap shape is LARGE_DOT");
	check(!fields.canBeHidden, "GrimTrap cannot be hidden");
	check(fields.avoidsClosedSpaces, "GrimTrap avoids closed spaces");

	const spd::Ref<traps::GrimTrap> trap = spd::makeRef<traps::GrimTrap>();
	trap->set(24);  // (3,3)

	const spd::Ref<mobs::Rat> rat = addRat(24);
	// HT/2 + HP/2 = 50 + 150 = 200, leaving the Mob alive (no death tail).
	rat->HT = 100;
	rat->HP = 300;

	trap->activate();

	check(rat->HP < 300, "the char on the trap cell is damaged");
	check(rat->isAlive(), "the probe Mob survives the blast");
	check(rat->buff(kHazard) != nullptr,
	      "a Mob target gets the hazard tracker");
}

void testGrimTrapRangedTarget() {
	WorldScope world;
	installLevel();

	const spd::Ref<traps::GrimTrap> trap = spd::makeRef<traps::GrimTrap>();
	trap->set(24);  // (3,3)

	// No char on the trap cell: the closest PROJECTILE-reachable char is hit.
	const spd::Ref<mobs::Rat> rat = addRat(40);  // (5,5)
	rat->HT = 100;
	rat->HP = 300;

	trap->activate();

	check(rat->HP < 300,
	      "with no char on the cell, the closest reachable char is hit");
}

void testGrimTrapNoTarget() {
	WorldScope world;
	installLevel();

	const spd::Ref<traps::GrimTrap> trap = spd::makeRef<traps::GrimTrap>();
	trap->set(24);

	// No chars at all: Java only plays VFX/audio, which the port skips.
	trap->activate();
	check(true, "an empty level does not crash");
}

// A Hero whose damage() only records the amount and source: Hero::damage
// itself refuses on its unported flash branch, so the cap is observed here.
// javaClassName() answers with Hero's own name because Char::asHero() is an
// exact-name test (Hero has no subclasses in the Java tree; this probe is a
// test-only subclass, so it declares itself a Hero deliberately).
class ProbeHero : public actors::hero::Hero {
public:
	int32_t lastDamage = -1;
	const char* lastSource = nullptr;
	bool killOnDamage = false;

	const char* javaClassName() const override { return kHeroName; }

	void damage(int32_t dmg, const actors::Char::DamageSource& src) override {
		lastDamage = dmg;
		lastSource = src.className;
		if (killOnDamage) {
			HP = -1;
		}
	}
};

void testGrimTrapHeroCap() {
	WorldScope world;
	installLevel();

	const spd::Ref<traps::GrimTrap> trap = spd::makeRef<traps::GrimTrap>();
	trap->set(24);

	const spd::Ref<ProbeHero> probe = spd::makeRef<ProbeHero>();
	probe->pos = 24;
	probe->HT = 100;
	probe->HP = 100;
	spdn::Dungeon::hero = probe;
	actors::Actor::add(probe);

	trap->activate();

	// round(HT/2 + HP/2) is 100; the hero cap is min(100, 100*0.9) = 90.
	check(probe->lastDamage == 90,
	      "the hero takes at most 90% of HT from a grim trap");
	check(probe->lastSource != nullptr &&
	          std::strcmp(probe->lastSource, kGrimName) == 0,
	      "the damage source is the grim trap");
	check(probe->buff(kHazard) == nullptr,
	      "the hero does not get the Mob hazard tracker");
}

// ---------------------------------------------------------------------------
// WarpingTrap
// ---------------------------------------------------------------------------

void testWarpingTrapAdjacent() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	g_observeCalls = 0;
	{
		ObserveScope observe;

		for (uint8_t& b : level->visited) b = 1;
		for (uint8_t& b : level->mapped) b = 1;

		const spd::Ref<actors::hero::Hero> hero =
			spd::makeRef<actors::hero::Hero>();
		hero->pos = 25;  // (4,3), adjacent to the trap at (3,3)
		spdn::Dungeon::hero = hero;
		// TeleportationTrap's live teleportChar() asks Dungeon.heroChar():
		// with Dungeon.hero set, the provider must be installed.
		spdn::Dungeon::setHeroCharProvider([]() -> actors::Char* {
			return spdn::Dungeon::hero.get();
		});
		actors::Actor::add(hero);

		const spd::Ref<traps::WarpingTrap> trap =
			spd::makeRef<traps::WarpingTrap>();
		check(trap->color == traps::Trap::TEAL,
		      "WarpingTrap color is TEAL");
		check(trap->shape == traps::Trap::STARS,
		      "WarpingTrap shape is STARS (it overwrites Teleportation's DOTS)");
		trap->set(24);
		trap->activate();
	}

	check(level->visited[24] == 0,
	      "visited is wiped when the hero is adjacent");
	check(level->mapped[24] == 0,
	      "mapped is wiped when the hero is adjacent");
	// TeleportationTrap's teleportChar observes once for the teleported hero,
	// then WarpingTrap's own Dungeon.observe() runs.
	check(g_observeCalls == 2, "Dungeon::observe() is called twice");
}

void testWarpingTrapFar() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	g_observeCalls = 0;
	{
		ObserveScope observe;

		for (uint8_t& b : level->visited) b = 1;
		for (uint8_t& b : level->mapped) b = 1;

		const spd::Ref<actors::hero::Hero> hero =
			spd::makeRef<actors::hero::Hero>();
		hero->pos = 40;  // (5,5), distance 2 from the trap
		spdn::Dungeon::hero = hero;
		spdn::Dungeon::setHeroCharProvider([]() -> actors::Char* {
			return spdn::Dungeon::hero.get();
		});
		actors::Actor::add(hero);

		const spd::Ref<traps::WarpingTrap> trap =
			spd::makeRef<traps::WarpingTrap>();
		trap->set(24);
		trap->activate();
	}

	check(level->visited[24] != 0,
	      "visited is kept when the hero is not adjacent");
	check(level->mapped[24] != 0,
	      "mapped is kept when the hero is not adjacent");
	check(g_observeCalls == 1, "Dungeon::observe() is called once");
}

// ---------------------------------------------------------------------------
// Fatal cases: re-exec the binary as a child, only "the child died" passes.
// ---------------------------------------------------------------------------

void fatalShockingNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::ShockingTrap> trap =
		spd::makeRef<traps::ShockingTrap>();
	trap->activate();
}

void fatalStormNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::StormTrap> trap = spd::makeRef<traps::StormTrap>();
	trap->activate();
}

void fatalRockfallNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::RockfallTrap> trap =
		spd::makeRef<traps::RockfallTrap>();
	trap->activate();
}

void fatalGrimNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::GrimTrap> trap = spd::makeRef<traps::GrimTrap>();
	trap->activate();
}

void fatalWarpingNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::WarpingTrap> trap =
		spd::makeRef<traps::WarpingTrap>();
	trap->activate();
}

void fatalWarpingNullHero() {
	WorldScope world;
	installLevel();
	const spd::Ref<traps::WarpingTrap> trap =
		spd::makeRef<traps::WarpingTrap>();
	trap->set(24);
	trap->activate();  // Dungeon.hero is null at Dungeon.hero.pos
}

void fatalGrimHeroDeath() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::GrimTrap> trap = spd::makeRef<traps::GrimTrap>();
	trap->set(24);
	level->heroFOV[24] = 1;  // the visible branch owns the hero-death tail

	const spd::Ref<ProbeHero> probe = spd::makeRef<ProbeHero>();
	probe->pos = 24;
	probe->HT = 100;
	probe->HP = 100;
	probe->killOnDamage = true;
	spdn::Dungeon::hero = probe;
	actors::Actor::add(probe);

	trap->activate();  // damages the hero dead, then refuses the Badges tail
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kFatalCases[] = {
	{"shocking-null-level", fatalShockingNullLevel},
	{"storm-null-level", fatalStormNullLevel},
	{"rockfall-null-level", fatalRockfallNullLevel},
	{"grim-null-level", fatalGrimNullLevel},
	{"warping-null-level", fatalWarpingNullLevel},
	{"warping-null-hero", fatalWarpingNullHero},
	{"grim-hero-death", fatalGrimHeroDeath},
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
			// Reaching this means the "fatal" call was not fatal.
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
		// Quote the exe path: the build dir may contain spaces.
		const std::string cmd = "\"" + exe + "\" " + c.name;
		const int rc = std::system(cmd.c_str());
		// Never `rc > 0`: a Windows abort can hand back a negative
		// NTSTATUS (0xc0000409). -1 is system()'s own "could not run".
		const bool died =
			rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-28s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testIdentityAndRegistry();
	testBundleRoundTrips();
	testShockingTrap();
	testShockingTrapSolidGate();
	testStormTrap();
	testRockfallTrapFallback();
	testRockfallTrapRoom();
	testGrimTrapDirectTarget();
	testGrimTrapRangedTarget();
	testGrimTrapNoTarget();
	testGrimTrapHeroCap();
	testWarpingTrapAdjacent();
	testWarpingTrapFar();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	const int fatalFailures = runParent(exe);

	if (g_failures != 0 || fatalFailures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("test_wave23_traps: all %d checks passed\n", g_checks);
	return 0;
}
