// Headless test for the four core traps:
//   levels/traps/AlarmTrap, GrippingTrap, OozeTrap, TeleportationTrap.
//
// WHAT THIS PINS
//   * each trap's instance-initializer data: color/shape, and GrippingTrap's
//     disarmedByActivation=false / avoidsClosedSpaces=true;
//   * class identity: javaClassName(), isInstanceOf() (own name, Trap, and
//     not a Mob) and the messageClass() chain linked onto Trap's;
//   * the Messages text: name() and desc() resolve for every trap;
//   * registry construction for all four names (each .cpp registers itself,
//     so the generated registry has no stub for them);
//   * AlarmTrap::activate(): every Mob in Dungeon.level.mobs is beckoned to
//     the trap's cell (state -> WANDERING, target = pos);
//   * GrippingTrap::activate(): a non-flying Mob gets Bleeding, Cripple and
//     the Mob-only HazardAssistTracker; a flying char gets none;
//   * OozeTrap::activate(): Ooze + the Mob tracker on a non-solid neighbour,
//     and the solid gate (a char on a solid cell is skipped) plus the flying
//     gate;
//   * TeleportationTrap::activate() on an empty neighbourhood, and with a Heap
//     that is NOT Heap.Type.HEAP (a shop heap is left untouched);
//   * TeleportationTrap::activate() with a HUNTING Mob on a neighbouring
//     cell: the live ScrollOfTeleportation::teleportChar moves it, resets the
//     state to WANDERING and attaches the hazard tracker.
//
// FATAL PATHS (documented here, not run in-process -- they abort through
// spd::throwJavaException and this build is -fno-exceptions):
//   * AlarmTrap::activate() when heroFOV[pos] is set: GLog and
//     CellEmitter/Speck are unported.
//   * TeleportationTrap::activate() when a Heap of type HEAP sits on one of
//     the nine cells: Level::drop is a loud stub, and Sample and
//     CellEmitter/Speck are unported (Honeypot.ShatteredPot is ported).
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/AlarmTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GrippingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/OozeTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/TeleportationTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace traps = levels::traps;
namespace mobs = spdn::actors::mobs;
namespace actors = spdn::actors;

const char* const kTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap";
const char* const kAlarmName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.AlarmTrap";
const char* const kGrippingName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GrippingTrap";
const char* const kOozeName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.OozeTrap";
const char* const kTeleportName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.TeleportationTrap";
const char* const kMobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob";

const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kHazard =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

// A minimal concrete Level: Level itself is abstract (build/createMobs/
// createItems), exactly like Java.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestCoreTrapsLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Saves/restores the Dungeon statics and the Actor scheduler every case
// touches. Actor::clear() also makes findChar() deterministic per case.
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
		spdn::Dungeon::depth = 1;
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::depth = oldDepth;
	}
};

// An all-floor 7x7 level installed as Dungeon.level (w >= 7 keeps every
// position used below interior once the flag maps are built).
spd::Ref<TestLevel> installLevel() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(7, 7);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	spdn::Dungeon::level = level;
	return level;
}

// The identity/messages surface every Trap subclass shares.
template <class T>
void checkTrapIdentity(const char* javaName, const char* displayName) {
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
	          std::strcmp(chain->superclass->name, kTrapName) == 0,
	      "messageClass links onto Trap");

	const spd::String name = trap.name();
	check(name.equals(displayName), "name() resolves through Messages");

	const spd::String desc = trap.desc();
	check(!desc.isEmpty() &&
	          !desc.equals(spdn::messages::Messages::NO_TEXT_FOUND),
	      "desc() resolves through Messages");
}

void checkRegistered(const char* javaName) {
	spd::Class* const cls = spd::findClass(javaName);
	check(cls != nullptr, "the trap class is registered by hand");
	if (cls != nullptr) {
		const std::unique_ptr<spd::Bundlable> obj(cls->factory());
		check(obj != nullptr, "the registered factory constructs");
		check(obj != nullptr &&
		          std::strcmp(obj->javaClassName(), javaName) == 0,
		      "the constructed object keeps its Java name");
	}
}

void testIdentityAndRegistry() {
	checkTrapIdentity<traps::AlarmTrap>(kAlarmName, "alarm trap");
	checkTrapIdentity<traps::GrippingTrap>(kGrippingName, "gripping trap");
	checkTrapIdentity<traps::OozeTrap>(kOozeName, "ooze trap");
	checkTrapIdentity<traps::TeleportationTrap>(kTeleportName,
	                                            "teleportation trap");

	checkRegistered(kAlarmName);
	checkRegistered(kGrippingName);
	checkRegistered(kOozeName);
	checkRegistered(kTeleportName);
}

void testAlarmTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::AlarmTrap> trap = spd::makeRef<traps::AlarmTrap>();
	trap->set(12);

	check(trap->color == traps::Trap::RED, "AlarmTrap color is RED");
	check(trap->shape == traps::Trap::DOTS, "AlarmTrap shape is DOTS");
	check(trap->disarmedByActivation,
	      "AlarmTrap disarms on activation (base default)");
	check(!trap->avoidsClosedSpaces, "AlarmTrap may sit in closed spaces");

	const spd::Ref<mobs::Rat> first = spd::makeRef<mobs::Rat>();
	first->pos = 5;
	level->mobs.add(first);

	const spd::Ref<mobs::Rat> second = spd::makeRef<mobs::Rat>();
	second->pos = 20;
	level->mobs.add(second);

	check(first->state == first->SLEEPING, "the rat starts asleep");

	trap->activate();

	check(first->target == 12, "AlarmTrap beckons the first mob");
	check(second->target == 12, "AlarmTrap beckons the second mob");
	check(first->state == first->WANDERING,
	      "beckon moves a sleeping mob to WANDERING");
}

void testGrippingTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::GrippingTrap> trap =
		spd::makeRef<traps::GrippingTrap>();
	trap->set(12);

	check(trap->color == traps::Trap::GREY, "GrippingTrap color is GREY");
	check(trap->shape == traps::Trap::DOTS, "GrippingTrap shape is DOTS");
	check(!trap->disarmedByActivation,
	      "GrippingTrap stays active after activation");
	check(trap->avoidsClosedSpaces, "GrippingTrap avoids closed spaces");

	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = 12;
	actors::Actor::add(rat);

	trap->activate();

	check(rat->buff(kBleeding) != nullptr, "GrippingTrap applies Bleeding");
	check(rat->buff(kCripple) != nullptr, "GrippingTrap applies Cripple");
	check(rat->buff(kHazard) != nullptr,
	      "GrippingTrap gives a Mob the hazard tracker");

	// A flying char is not gripped (Java's `!c.flying` gate).
	const spd::Ref<mobs::Rat> flyer = spd::makeRef<mobs::Rat>();
	flyer->pos = 13;
	flyer->flying = true;
	actors::Actor::add(flyer);

	trap->set(13);
	trap->activate();

	check(flyer->buff(kBleeding) == nullptr,
	      "a flying char is not gripped");
	check(flyer->buff(kCripple) == nullptr,
	      "a flying char is not crippled");
	check(flyer->buff(kHazard) == nullptr,
	      "a flying char gets no hazard tracker");
}

void testOozeTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::OozeTrap> trap = spd::makeRef<traps::OozeTrap>();
	trap->set(12);

	check(trap->color == traps::Trap::GREEN, "OozeTrap color is GREEN");
	check(trap->shape == traps::Trap::DOTS, "OozeTrap shape is DOTS");

	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = 13;
	actors::Actor::add(rat);

	// A char standing on a SOLID neighbour must be skipped.
	const spd::Ref<mobs::Rat> walled = spd::makeRef<mobs::Rat>();
	walled->pos = 11;
	actors::Actor::add(walled);
	level->solid[11] = 1;

	trap->activate();

	check(rat->buff(kOoze) != nullptr,
	      "OozeTrap oozes a char on a non-solid neighbour");
	check(rat->buff(kHazard) != nullptr,
	      "OozeTrap gives a Mob the hazard tracker");
	check(walled->buff(kOoze) == nullptr,
	      "OozeTrap skips a char on a solid cell");

	// A flying char is not oozed.
	const spd::Ref<mobs::Rat> flyer = spd::makeRef<mobs::Rat>();
	flyer->pos = 18;  // a NEIGHBOURS8 cell of 12 on a 7-wide map
	flyer->flying = true;
	actors::Actor::add(flyer);

	trap->activate();

	check(flyer->buff(kOoze) == nullptr, "OozeTrap skips a flying char");
}

void testTeleportationTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<traps::TeleportationTrap> trap =
		spd::makeRef<traps::TeleportationTrap>();
	trap->set(12);

	check(trap->color == traps::Trap::TEAL,
	      "TeleportationTrap color is TEAL");
	check(trap->shape == traps::Trap::DOTS,
	      "TeleportationTrap shape is DOTS");

	// Empty neighbourhood: the only non-fatal path today.
	trap->activate();

	// A shop heap is not Heap.Type.HEAP, so Java leaves it alone.
	const spd::Ref<spdn::items::Heap> shopHeap =
		spd::makeRef<spdn::items::Heap>();
	shopHeap->pos = 13;
	shopHeap->type = spdn::items::Heap::Type::FOR_SALE;
	level->heaps.put(13, shopHeap);

	trap->activate();

	check(shopHeap->type == spdn::items::Heap::Type::FOR_SALE,
	      "TeleportationTrap leaves a non-HEAP heap alone");
}

// teleportChar is live now: a HUNTING Mob next to the trap is teleported,
// reset to WANDERING and given the hazard tracker.
void testTeleportationTrapChar() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	level->buildFlagMaps();  // passable interior for the teleport search

	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = 25;  // (4,3), interior and adjacent to the trap at 24
	rat->state = rat->HUNTING;
	actors::Actor::add(rat);

	const spd::Ref<traps::TeleportationTrap> trap =
		spd::makeRef<traps::TeleportationTrap>();
	trap->set(24);
	trap->activate();

	check(rat->pos != 25, "the trap teleports the neighbouring char");
	check(rat->state == rat->WANDERING,
	      "a HUNTING Mob is reset to WANDERING");
	check(rat->buff(kHazard) != nullptr,
	      "the teleported Mob gets the hazard tracker");
}

}  // namespace

int main() {
	testIdentityAndRegistry();
	testAlarmTrap();
	testGrippingTrap();
	testOozeTrap();
	testTeleportationTrap();
	testTeleportationTrapChar();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("test_core_traps: all %d checks passed\n", g_checks);
	return 0;
}
