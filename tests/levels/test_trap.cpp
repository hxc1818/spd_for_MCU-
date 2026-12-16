// Headless test for the Trap base class (levels/traps/Trap).
//
// WHAT THIS PINS
//   * the colour (RED..BLACK) and shape (DOTS..LARGE_DOT) constants, and
//     HazardAssistTracker::DURATION;
//   * every field default (color/shape/pos, reclaimed, visible, active,
//     disarmedByActivation, canBeHidden, canBeSearched, avoidsClosedSpaces);
//   * set(pos) returns this and updates pos;
//   * reveal()/hide(): the visible flag, the canBeHidden fallback to reveal,
//     and that neither disturbs the Level::traps entry;
//   * trigger() -> activate(), the disarm-before-activate order, the
//     disarmedByActivation=false path, and that an inactive trap is inert;
//   * Level::discover() reveals the trap stored in Level::traps, and
//     Level::setTrap() stores/replaces one at its cell;
//   * disarm(): active=false and the map cell becomes Terrain.INACTIVE_TRAP
//     (Java keeps the SparseArray entry);
//   * Bundle round-trip of exactly pos/visible/active, plus the
//     `active`-key-absent guard;
//   * javaClassName()/isInstanceOf()/messageClass() for Trap and
//     HazardAssistTracker;
//   * registry construction: HazardAssistTracker is registered by Trap.cpp;
//     the concrete TestTrap is registered here under Trap's own binary name
//     because Trap is abstract (Java never restores a bare Trap either).
//
// No gtest: plain checks and a nonzero exit.
//
// NOTE ON trigger(): Level::discover() now reveals a trap in Level::traps, so
// the trigger cases deliberately keep the trap out of that map to reach
// activate() directly.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace traps = levels::traps;

const char* const kTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap";
const char* const kHazardName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";
const char* const kFlavourBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";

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
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestTrapLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// The concrete Trap the test drives. activate() is the only pure virtual.
class TestTrap : public traps::Trap {
public:
	int activations = 0;

	void activate() override { ++activations; }

	// scalingDepth() is protected, like Java.
	int exposeScalingDepth() { return scalingDepth(); }
};

// Saves/restores the Dungeon statics every case touches.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<spdn::actors::hero::Hero> oldHero;
	int32_t oldDepth;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level),
	      oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth) {
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::depth = 1;
	}

	~WorldScope() {
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::depth = oldDepth;
	}
};

spd::Ref<TestLevel> installLevel() {
	spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(5, 5);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	spdn::Dungeon::level = level;
	return level;
}

// Trap is abstract, so the test's concrete subclass stands in for it in the
// registry. It inherits Trap's javaClassName()/messageClass(), so the object's
// identity matches the key exactly as a restored Trap subclass would.
const bool kTestTrapRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap", TestTrap);

void testConstants() {
	check(traps::Trap::RED == 0, "RED");
	check(traps::Trap::ORANGE == 1, "ORANGE");
	check(traps::Trap::YELLOW == 2, "YELLOW");
	check(traps::Trap::GREEN == 3, "GREEN");
	check(traps::Trap::TEAL == 4, "TEAL");
	check(traps::Trap::VIOLET == 5, "VIOLET");
	check(traps::Trap::WHITE == 6, "WHITE");
	check(traps::Trap::GREY == 7, "GREY");
	check(traps::Trap::BLACK == 8, "BLACK");

	check(traps::Trap::DOTS == 0, "DOTS");
	check(traps::Trap::WAVES == 1, "WAVES");
	check(traps::Trap::GRILL == 2, "GRILL");
	check(traps::Trap::STARS == 3, "STARS");
	check(traps::Trap::DIAMOND == 4, "DIAMOND");
	check(traps::Trap::CROSSHAIR == 5, "CROSSHAIR");
	check(traps::Trap::LARGE_DOT == 6, "LARGE_DOT");

	check(traps::Trap::HazardAssistTracker::DURATION == 50.0f,
	      "HazardAssistTracker::DURATION is 50");
}

void testFieldDefaults() {
	TestTrap trap;
	check(trap.color == 0, "color defaults to 0 (RED)");
	check(trap.shape == 0, "shape defaults to 0 (DOTS)");
	check(trap.pos == 0, "pos defaults to 0");
	check(!trap.reclaimed, "reclaimed defaults to false");
	check(!trap.visible, "visible defaults to false");
	check(trap.active, "active defaults to true");
	check(trap.disarmedByActivation,
	      "disarmedByActivation defaults to true");
	check(trap.canBeHidden, "canBeHidden defaults to true");
	check(trap.canBeSearched, "canBeSearched defaults to true");
	check(!trap.avoidsClosedSpaces, "avoidsClosedSpaces defaults to false");
}

void testSet() {
	TestTrap trap;
	traps::Trap& returned = trap.set(17);
	check(&returned == &trap, "set returns this");
	check(trap.pos == 17, "set updates pos");
}

void testRevealHide() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<TestTrap> trap = spd::makeRef<TestTrap>();
	trap->set(6);
	level->traps.put(6, trap);

	check(!trap->visible, "a fresh trap is hidden");

	traps::Trap& revealed = trap->reveal();
	check(&revealed == trap.get(), "reveal returns this");
	check(trap->visible, "reveal sets visible");
	check(level->traps.containsKey(6), "reveal keeps the Level::traps entry");
	check(level->traps.get(6).get() == trap.get(),
	      "reveal keeps the same Level::traps object");

	trap->hide();
	check(!trap->visible, "hide clears visible when canBeHidden");
	check(level->traps.get(6).get() == trap.get(),
	      "hide keeps the Level::traps object");

	trap->canBeHidden = false;
	trap->visible = false;
	traps::Trap& fallback = trap->hide();
	check(&fallback == trap.get(), "hide falls back to reveal");
	check(trap->visible, "hide with canBeHidden=false reveals");
}

void testTrigger() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<TestTrap> trap = spd::makeRef<TestTrap>();
	trap->set(7);
	// Deliberately NOT in level->traps: this case drives trigger() itself,
	// while Level::discover (covered separately) is what reveals a mapped
	// trap.

	trap->trigger();
	check(trap->activations == 1, "trigger calls activate");
	check(!trap->active, "trigger disarms when disarmedByActivation");
	check(level->map[7] == levels::Terrain::INACTIVE_TRAP,
	      "trigger's disarm writes INACTIVE_TRAP");

	trap->trigger();
	check(trap->activations == 1, "an inactive trap does not activate again");

	const spd::Ref<TestTrap> persistent = spd::makeRef<TestTrap>();
	persistent->set(8);
	persistent->disarmedByActivation = false;
	persistent->trigger();
	check(persistent->activations == 1,
	      "trigger activates a non-disarming trap");
	check(persistent->active,
	      "disarmedByActivation=false keeps the trap active");
}

void testDiscoverRevealsTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	level->map[7] = levels::Terrain::SECRET_TRAP;
	const spd::Ref<TestTrap> trap = spd::makeRef<TestTrap>();
	trap->set(7);
	level->traps.put(7, trap);
	check(!trap->visible, "discover: the trap starts hidden");

	level->discover(7);
	check(level->map[7] == levels::Terrain::TRAP,
	      "discover: SECRET_TRAP becomes TRAP");
	check(trap->visible,
	      "discover: the trap in Level::traps is revealed (Trap::reveal)");
}

void testLevelSetTrap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<TestTrap> first = spd::makeRef<TestTrap>();
	const spd::Ref<traps::Trap> returned = level->setTrap(first, 7);
	check(returned == first, "setTrap returns the trap");
	check(level->traps.get(7) == first, "setTrap stores the trap at its cell");
	check(first->pos == 7, "setTrap sets the trap's pos");

	// Java removes any existing trap at the cell before putting the new one.
	const spd::Ref<TestTrap> second = spd::makeRef<TestTrap>();
	level->setTrap(second, 7);
	check(level->traps.get(7) == second,
	      "setTrap replaces the trap already at the cell");
}

void testDisarm() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<TestTrap> trap = spd::makeRef<TestTrap>();
	trap->set(9);
	level->traps.put(9, trap);

	trap->disarm();
	check(!trap->active, "disarm clears active");
	check(level->map[9] == levels::Terrain::INACTIVE_TRAP,
	      "disarm writes INACTIVE_TRAP to the map");
	check(level->traps.containsKey(9),
	      "Java keeps the trap in Level::traps after disarm");
}

void testBundle() {
	TestTrap source;
	source.set(23);
	source.visible = true;
	source.active = false;

	spd::Bundle bundle;
	source.storeInBundle(bundle);

	TestTrap restored;
	restored.restoreFromBundle(bundle);
	check(restored.pos == 23, "bundle restores pos");
	check(restored.visible, "bundle restores visible");
	check(!restored.active, "bundle restores active");

	// Java restores `active` only when the key is present.
	spd::Bundle partial;
	partial.putInt("pos", 5);
	partial.putBool("visible", true);

	TestTrap untouched;
	untouched.active = false;
	untouched.restoreFromBundle(partial);
	check(untouched.pos == 5, "partial bundle restores pos");
	check(untouched.visible, "partial bundle restores visible");
	check(!untouched.active,
	      "a missing active key leaves the field untouched");
}

void testClassIdentity() {
	TestTrap trap;
	check(std::strcmp(trap.javaClassName(), kTrapName) == 0,
	      "Trap::javaClassName");
	check(trap.isInstanceOf(kTrapName), "Trap is an instance of Trap");
	check(!trap.isInstanceOf(kHazardName),
	      "Trap is not a HazardAssistTracker");
	check(!trap.isInstanceOf(kBuffName), "Trap is not a Buff");

	const spdn::messages::MessageClass* const chain = trap.messageClass();
	check(chain != nullptr && std::strcmp(chain->name, kTrapName) == 0,
	      "Trap::messageClass starts at Trap");
	check(chain != nullptr && chain->superclass == nullptr,
	      "Trap's message chain ends at Trap");

	traps::Trap::HazardAssistTracker hazard;
	check(std::strcmp(hazard.javaClassName(), kHazardName) == 0,
	      "HazardAssistTracker::javaClassName");
	check(hazard.isInstanceOf(kHazardName),
	      "HazardAssistTracker is an instance of itself");
	check(hazard.isInstanceOf(kFlavourBuffName),
	      "HazardAssistTracker is a FlavourBuff");
	check(hazard.isInstanceOf(kBuffName),
	      "HazardAssistTracker is a Buff");
}

void testRegistry() {
	spd::Class* const hazardClass = spd::findClass(kHazardName);
	check(hazardClass != nullptr,
	      "Trap.cpp registers Trap$HazardAssistTracker");
	if (hazardClass != nullptr) {
		const std::unique_ptr<spd::Bundlable> obj(hazardClass->factory());
		check(obj != nullptr, "HazardAssistTracker factory constructs");
		check(obj != nullptr &&
		          std::strcmp(obj->javaClassName(), kHazardName) == 0,
		      "constructed HazardAssistTracker keeps its name");
	}

	// Trap is abstract; the test's TestTrap is registered under Trap's name
	// (see the registration above).
	spd::Class* const trapClass = spd::findClass(kTrapName);
	check(trapClass != nullptr, "the concrete TestTrap is registered");
	if (trapClass != nullptr) {
		const std::unique_ptr<spd::Bundlable> obj(trapClass->factory());
		check(obj != nullptr, "TestTrap factory constructs");
		if (obj != nullptr) {
			// The factory is known to produce a Trap (no RTTI needed).
			traps::Trap* const trap = static_cast<traps::Trap*>(obj.get());
			check(trap->isInstanceOf(kTrapName),
			      "registry-constructed object is a Trap");
			check(std::strcmp(trap->javaClassName(), kTrapName) == 0,
			      "registry-constructed object keeps Trap's name");
		}
	}
}

void testDescInactiveNotice() {
	TestTrap trap;
	const spd::String activeDesc = trap.desc();
	trap.active = false;
	const spd::String inactiveDesc = trap.desc();
	check(activeDesc != inactiveDesc,
	      "desc prepends the inactive notice when !active");
}

}  // namespace

int main() {
	testConstants();
	testFieldDefaults();
	testSet();
	testRevealHide();
	testTrigger();
	testDiscoverRevealsTrap();
	testLevelSetTrap();
	testDisarm();
	testBundle();
	testClassIdentity();
	testRegistry();
	testDescInactiveNotice();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("test_trap: all %d checks passed\n", g_checks);
	return 0;
}
