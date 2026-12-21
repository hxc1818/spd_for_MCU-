// Wave 67 refusal-sweep tests (items/levels/actors).
//
// WHAT THIS PINS
//   CLOSED -- each call below used to be a loud unportedMethod() refusal; it
//   now runs, and the checked state is Java's:
//   1. Level::reset() (Level.java:356-364): every mob is asked reset(); a
//      false answer removes it from level.mobs, a true answer keeps it, and
//      createMobs() runs afterwards.
//   2. Level::seal()/unseal() (Level.java:651-665): the locked flag toggles
//      and the hero gains/loses the LockedFloor buff; both are idempotent.
//   3. Mob::yell() (Mob.java:1205-1208): GLog.newLine() dispatches "\n", then
//      GLog.n() dispatches "-- " + titleCase(name()) + ": \"str\" ".
//   4. Armor::Glyph::randomCurse() (Armor.java:907-916): the glyph content
//      family is registered, so the roll returns a real Armor.Glyph that
//      answers curse() == true -- the last blocker of CursingTrap's armor
//      branch (CursingTrap.cpp).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/AntiEntropy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Bulk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Corrosion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Displacement.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Metabolism.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Multiplicity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Overgrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Stench.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Affection.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/AntiMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Brimstone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Camouflage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Entanglement.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Flow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Obfuscation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Potential.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Repulsion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Stone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Swiftness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Thorns.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Viscosity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Signal.h"

namespace {

namespace game =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace levels = game::levels;
namespace mobs = actors::mobs;
namespace items = game::items;
namespace watabou = spd::game::com::watabou::utils;
namespace armor_ns = items::armor;
namespace glyphs = armor_ns::glyphs;
namespace curses = armor_ns::curses;

// ---------------------------------------------------------------------------
// Family registry anchors
// ---------------------------------------------------------------------------
// Armor::Glyph::random*() instantiates a glyph or curse BY NAME through the
// registry, so the defining TUs are only reachable through spd::newInstance.
// The ClassAnchor<K>::value mechanism in Bundle.h does not survive clang: the
// generated kAnchor_* variables have internal linkage and clang discards them
// as unused, so nothing in that TU references the registration TUs. Each class
// below therefore gets one strong, never-invoked factory here (the
// test_wave58_equip.cpp / test_wave56_level_tails.cpp pattern), and main()
// reads the volatile array.
using RegistryAnchorFactory = void* (*)();

RegistryAnchorFactory volatile const kArmorGlyphAnchors[] = {
	// Glyphs: common (4), uncommon (6), rare (3).
	[]() -> void* { return new glyphs::Obfuscation(); },
	[]() -> void* { return new glyphs::Swiftness(); },
	[]() -> void* { return new glyphs::Viscosity(); },
	[]() -> void* { return new glyphs::Potential(); },
	[]() -> void* { return new glyphs::Brimstone(); },
	[]() -> void* { return new glyphs::Stone(); },
	[]() -> void* { return new glyphs::Entanglement(); },
	[]() -> void* { return new glyphs::Repulsion(); },
	[]() -> void* { return new glyphs::Camouflage(); },
	[]() -> void* { return new glyphs::Flow(); },
	[]() -> void* { return new glyphs::Affection(); },
	[]() -> void* { return new glyphs::AntiMagic(); },
	[]() -> void* { return new glyphs::Thorns(); },
	// Armor curses (8).
	[]() -> void* { return new curses::AntiEntropy(); },
	[]() -> void* { return new curses::Corrosion(); },
	[]() -> void* { return new curses::Displacement(); },
	[]() -> void* { return new curses::Metabolism(); },
	[]() -> void* { return new curses::Multiplicity(); },
	[]() -> void* { return new curses::Stench(); },
	[]() -> void* { return new curses::Overgrowth(); },
	[]() -> void* { return new curses::Bulk(); },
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

// The smallest concrete Level, with observable createMobs().
class Wave67Level : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testwave67.Wave67Level";
	}

	int mobsCreated = 0;

protected:
	bool build() override { return true; }
	void createMobs() override { ++mobsCreated; }
	void createItems() override {}
};

// A mob whose reset() answer is the test's.
class Wave67Mob : public mobs::Mob {
public:
	explicit Wave67Mob(bool resetResult) : resetResult(resetResult) {}

	bool resetResult;

	const char* javaClassName() const override {
		return "com.testwave67.Wave67Mob";
	}

	bool reset() override { return resetResult; }
};

// Collects everything GLog dispatches on its update signal.
class LogCapture : public watabou::Signal<spd::String>::Listener {
public:
	std::vector<spd::String> lines;

	bool onSignal(const spd::String& line) override {
		lines.push_back(line);
		return false;
	}
};

const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";

// 1. Level::reset() -- the mob.reset() loop and createMobs().
void testLevelReset() {
	const spd::Ref<Wave67Level> level = spd::makeRef<Wave67Level>();
	const spd::Ref<Wave67Mob> stays = spd::makeRef<Wave67Mob>(true);
	const spd::Ref<Wave67Mob> leaves = spd::makeRef<Wave67Mob>(false);
	level->mobs.add(stays);
	level->mobs.add(leaves);

	checkEq(level->mobs.size(), 2, "two mobs before reset()");
	level->reset();

	checkEq(level->mobs.size(), 1, "a mob whose reset() is false is removed");
	check(level->mobs.contains(stays), "a mob whose reset() is true stays");
	checkEq(level->mobsCreated, 1, "createMobs() runs after the loop");
}

// 2. Level::seal()/unseal() -- the LockedFloor buff and the locked flag.
void testSealUnseal() {
	const spd::Ref<hero::Hero> theHero = spd::makeRef<hero::Hero>();
	game::Dungeon::hero = theHero;
	const spd::Ref<Wave67Level> level = spd::makeRef<Wave67Level>();

	check(!level->locked, "a fresh level is unlocked");
	level->seal();
	check(level->locked, "seal() locks the level");
	const spd::Ref<buffs::Buff> attached = theHero->buff(kLockedFloor);
	check(attached != nullptr, "seal() attaches LockedFloor");

	level->seal();
	check(theHero->buff(kLockedFloor) == attached,
	      "a second seal() reuses the same buff");

	level->unseal();
	check(!level->locked, "unseal() unlocks the level");
	check(theHero->buff(kLockedFloor) == nullptr,
	      "unseal() detaches LockedFloor");

	level->unseal();
	check(!level->locked, "a second unseal() is a no-op");

	game::Dungeon::hero = nullptr;
}

// 3. Mob::yell() -- GLog.newLine() then GLog.n() with titleCase(name()).
void testMobYell() {
	const spd::Ref<Wave67Mob> mob = spd::makeRef<Wave67Mob>(true);
	const spd::Ref<LogCapture> capture = spd::makeRef<LogCapture>();

	game::utils::GLog::update.add(capture);
	mob->yell("hello");
	game::utils::GLog::update.remove(capture);

	checkEq(static_cast<long long>(capture->lines.size()), 2,
	        "yell() dispatches a newline and a message");
	if (capture->lines.size() == 2) {
		check(capture->lines[0] == "\n",
		      "the first dispatch is GLog.newLine()");
		const spd::String expected =
			spd::String("-- ") +
			game::messages::Messages::titleCase(mob->name()) +
			": \"hello\" ";
		check(capture->lines[1] == expected,
		      "the second dispatch is Java's \"%s: \\\"%s\\\" \" format");
	}
}

// 4. Armor::Glyph::randomCurse() -- a real glyph from the registered curse
// family.
void testArmorGlyphRandomCurse() {
	const spd::Ref<items::armor::Armor::Glyph> glyph =
		items::armor::Armor::Glyph::randomCurse();
	check(glyph != nullptr, "randomCurse() returns a glyph");
	if (glyph == nullptr) return;

	check(glyph->curse(), "an armor curse answers curse() == true");

	bool known = false;
	for (const char* const name :
	     items::armor::Armor::Glyph::curses()) {
		if (std::strcmp(name, glyph->javaClassName()) == 0) {
			known = true;
			break;
		}
	}
	check(known, "randomCurse() returns a class from the curses table");
}

}  // namespace

int main() {
	// Keep every armor glyph/curse registration TU in the link: volatile
	// reads of the family anchor entries.
	for (std::size_t i = 0;
	     i < sizeof(kArmorGlyphAnchors) / sizeof(kArmorGlyphAnchors[0]); ++i) {
		(void)kArmorGlyphAnchors[i];
	}

	testLevelReset();
	testSealUnseal();
	testMobYell();
	testArmorGlyphRandomCurse();

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
