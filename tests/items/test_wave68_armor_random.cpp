// Wave 68 lane C: Armor's random family and the armor cursing trap.
//
// WHAT THIS PINS
//   * Armor::Glyph::random() with a fixed seed: the 50/40/10 type roll then a
//     uniform element of the matching table (Armor.java:862-872) -- seed 12
//     rolls Thorns (rare), and the same seed rolls the same class again.
//   * Armor::Glyph::randomCurse() with a fixed seed: seed 11 picks
//     AntiEntropy, and every curse answers curse() == true
//     (Armor.java:907-916).
//   * The ignore list (Armor.java:874-916): ignoring every curse but Stench
//     returns Stench.
//   * Armor::inscribe() (Armor.java:742-748): the no-arg form rolls
//     Glyph::random() -- seed 12 writes Thorns into armor.glyph.
//   * Armor::random() (Armor.java:653-684): the +0/+1/+2 level roll and the
//     separate pushed generator for the 30% curse / 15% inscribe roll. Seed 10
//     is cursed with Overgrowth at +0; seed 13 is inscribed with Swiftness at
//     +1. The exact values come from the same draw order the test re-runs.
//   * CursingTrap::curse(Armor) (CursingTrap.java:116-132): a glyph-less
//     armor in the trap's heap gets a curse glyph, and cursed/cursedKnown are
//     set. Hero armor goes through curse(Hero) (:71-114) with a fixed seed:
//     the armor is cursed with AntiEntropy, equipCursed and GLog run.
//
// The seeded values are exact for the ported Random (java.util.Random
// semantics) and the fixed table order in Armor.cpp; every glyph
// constructor is a no-arg default, so nothing else draws.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/CursingTrap.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace armor_ns = game::items::armor;
namespace curses = armor_ns::curses;
namespace glyphs = armor_ns::glyphs;
namespace hero_ns = actors::hero;
namespace items = game::items;
namespace levels = game::levels;
namespace traps = levels::traps;
namespace watabou = spd::game::com::watabou::utils;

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

// The glyph content tables, in Armor.cpp's declaration order, as the
// class-identity strings Glyph::random*() returns.
const char* const kCommon[] = {
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Obfuscation",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Swiftness",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Potential",
};
const char* const kUncommon[] = {
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Brimstone",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Stone",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Entanglement",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Repulsion",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Camouflage",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Flow",
};
const char* const kRare[] = {
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Affection",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.AntiMagic",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Thorns",
};
const char* const kCurses[] = {
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.AntiEntropy",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Corrosion",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Displacement",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Metabolism",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Multiplicity",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Stench",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Overgrowth",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Bulk",
};

template <size_t N>
bool containsName(const char* const (&names)[N], const char* name) {
	for (const char* const candidate : names) {
		if (std::strcmp(candidate, name) == 0) return true;
	}
	return false;
}

bool isAnyGlyph(const char* name) {
	return containsName(kCommon, name) || containsName(kUncommon, name) ||
	       containsName(kRare, name);
}

bool isAnyCurse(const char* name) {
	return containsName(kCurses, name);
}

// ---------------------------------------------------------------------------
// Headless level/hero scaffolding (the test_wave24_traps pattern)
// ---------------------------------------------------------------------------

class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestWave68ArmorRandomLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<hero_ns::Hero> oldHero;

	WorldScope()
	    : oldLevel(game::Dungeon::level), oldHero(game::Dungeon::hero) {
		actors::Actor::clear();
		game::Dungeon::level = nullptr;
		game::Dungeon::hero = nullptr;
		game::Dungeon::setHeroCharProvider(nullptr);
	}

	~WorldScope() {
		actors::Actor::clear();
		game::Dungeon::level = oldLevel;
		game::Dungeon::hero = oldHero;
		game::Dungeon::setHeroCharProvider(nullptr);
	}
};

// An all-floor 7x7 level installed as Dungeon.level (border becomes solid).
spd::Ref<TestLevel> installLevel() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(7, 7);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	game::Dungeon::level = level;
	return level;
}

spd::Ref<hero_ns::Hero> installHero(int pos) {
	const spd::Ref<hero_ns::Hero> hero = spd::makeRef<hero_ns::Hero>();
	hero->pos = pos;
	game::Dungeon::hero = hero;
	game::Dungeon::setHeroCharProvider([]() -> actors::Char* {
		return game::Dungeon::hero.get();
	});
	actors::Actor::add(hero);
	return hero;
}

spd::Ref<items::Heap> addHeap(levels::Level& level, int pos) {
	const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
	heap->pos = pos;
	heap->type = items::Heap::Type::HEAP;
	level.heaps.put(pos, heap);
	return heap;
}

// ---------------------------------------------------------------------------
// Glyph::random*()
// ---------------------------------------------------------------------------

void testSeededGlyphRoll() {
	watabou::Random::pushGenerator(12);
	const spd::Ref<armor_ns::Armor::Glyph> glyph =
		armor_ns::Armor::Glyph::random();
	watabou::Random::popGenerator();

	check(glyph != nullptr, "random() returns a glyph");
	if (glyph == nullptr) return;
	check(std::strcmp(glyph->javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.items.armor."
	                  "glyphs.Thorns") == 0,
	      "seed 12 rolls the rare glyph Thorns");
	check(isAnyGlyph(glyph->javaClassName()),
	      "random() stays in the common/uncommon/rare tables");
	check(!glyph->curse(), "a normal glyph is not a curse");

	// Same seed, same draw order, same class.
	watabou::Random::pushGenerator(12);
	const spd::Ref<armor_ns::Armor::Glyph> again =
		armor_ns::Armor::Glyph::random();
	watabou::Random::popGenerator();
	check(again != nullptr &&
	          std::strcmp(again->javaClassName(), glyph->javaClassName()) == 0,
	      "the same seed rolls the same glyph");
}

void testSeededCurseRoll() {
	watabou::Random::pushGenerator(11);
	const spd::Ref<armor_ns::Armor::Glyph> glyph =
		armor_ns::Armor::Glyph::randomCurse();
	watabou::Random::popGenerator();

	check(glyph != nullptr, "randomCurse() returns a glyph");
	if (glyph == nullptr) return;
	check(std::strcmp(glyph->javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.items.armor."
	                  "curses.AntiEntropy") == 0,
	      "seed 11 rolls the curse AntiEntropy");
	check(isAnyCurse(glyph->javaClassName()),
	      "randomCurse() stays in the curses table");
	check(glyph->curse(), "an armor curse answers curse() == true");
}

void testIgnoreList() {
	// Ignore every curse but Stench: the table keeps exactly one element.
	std::vector<const char*> toIgnore;
	for (const char* const name : kCurses) {
		if (std::strcmp(name,
		                "com.shatteredpixel.shatteredpixeldungeon.items.armor."
		                "curses.Stench") != 0) {
			toIgnore.push_back(name);
		}
	}
	watabou::Random::pushGenerator(1);
	const spd::Ref<armor_ns::Armor::Glyph> glyph =
		armor_ns::Armor::Glyph::randomCurse(toIgnore);
	watabou::Random::popGenerator();

	check(glyph != nullptr, "randomCurse(ignore) returns a glyph");
	check(glyph != nullptr &&
	          std::strcmp(glyph->javaClassName(),
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "armor.curses.Stench") == 0,
	      "the ignore list removes every other curse");
}

// ---------------------------------------------------------------------------
// Armor::inscribe() / Armor::random()
// ---------------------------------------------------------------------------

void testArmorInscribe() {
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();

	watabou::Random::pushGenerator(12);
	armor->inscribe();
	watabou::Random::popGenerator();

	check(armor->glyph != nullptr, "inscribe() writes a glyph");
	check(armor->glyph != nullptr &&
	          std::strcmp(armor->glyph->javaClassName(),
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "armor.glyphs.Thorns") == 0,
	      "seed 12 inscribes Thorns");
	check(armor->glyph != nullptr && !armor->glyph->curse(),
	      "inscribe() picks a non-curse by default");

	// upgrade(true) on a glyph-less armor rolls Glyph::random() first.
	const spd::Ref<armor_ns::ClothArmor> upgraded =
		spd::makeRef<armor_ns::ClothArmor>();
	watabou::Random::pushGenerator(12);
	upgraded->upgrade(true);
	watabou::Random::popGenerator();
	check(upgraded->glyph != nullptr && !upgraded->glyph->curse(),
	      "upgrade(true) inscribes a glyph");
	checkEq(upgraded->level(), 1, "upgrade(true) also upgrades the level");

	// upgrade()'s glyph-maintenance branch: at +8 the loss chance is
	// Random.Float(10) < 2^(8-4) = 16, which is always true.
	const spd::Ref<armor_ns::ClothArmor> hardened =
		spd::makeRef<armor_ns::ClothArmor>();
	hardened->glyph = spd::makeRef<armor_ns::glyphs::Thorns>();
	hardened->level(8);
	hardened->upgrade();
	check(hardened->glyph == nullptr,
	      "upgrading a +8 glyph armor always loses the glyph");
}

void testArmorRandom() {
	{
		// Seed 10: +0, the 30% curse roll hits -> Overgrowth, cursed.
		const spd::Ref<armor_ns::ClothArmor> armor =
			spd::makeRef<armor_ns::ClothArmor>();
		watabou::Random::pushGenerator(10);
		armor->random();
		watabou::Random::popGenerator();

		checkEq(armor->level(), 0, "seed 10 leaves the armor at +0");
		check(armor->cursed, "seed 10 rolls the curse branch");
		check(armor->glyph != nullptr, "the cursed armor carries a glyph");
		check(armor->glyph != nullptr && armor->glyph->curse(),
		      "the cursed armor's glyph is a curse");
		check(armor->glyph != nullptr &&
		          std::strcmp(armor->glyph->javaClassName(),
		                      "com.shatteredpixel.shatteredpixeldungeon.items."
		                      "armor.curses.Overgrowth") == 0,
		      "seed 10 rolls the curse Overgrowth");
	}
	{
		// Seed 13: +1, the 15% inscribe roll hits -> Swiftness, not cursed.
		const spd::Ref<armor_ns::ClothArmor> armor =
			spd::makeRef<armor_ns::ClothArmor>();
		watabou::Random::pushGenerator(13);
		armor->random();
		watabou::Random::popGenerator();

		checkEq(armor->level(), 1, "seed 13 upgrades the armor to +1");
		check(!armor->cursed, "seed 13 does not curse the armor");
		check(armor->glyph != nullptr, "the inscribed armor carries a glyph");
		check(armor->glyph != nullptr && !armor->glyph->curse(),
		      "the inscribed armor's glyph is not a curse");
		check(armor->glyph != nullptr &&
		          std::strcmp(armor->glyph->javaClassName(),
		                      "com.shatteredpixel.shatteredpixeldungeon.items."
		                      "armor.glyphs.Swiftness") == 0,
		      "seed 13 inscribes Swiftness");
	}
}

// ---------------------------------------------------------------------------
// CursingTrap
// ---------------------------------------------------------------------------

// The heap branch: curse(Item) sees an Armor with no glyph and inscribes
// Glyph.randomCurse() -- the branch this wave closed.
void testCursingTrapHeapArmor() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	installHero(25);  // not on the trap

	const spd::Ref<items::Heap> heap = addHeap(*level, 24);
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	heap->items.add(armor);

	watabou::Random::pushGenerator(11);
	const spd::Ref<traps::CursingTrap> trap =
		spd::makeRef<traps::CursingTrap>();
	trap->set(24);
	trap->activate();
	watabou::Random::popGenerator();

	check(armor->cursed, "the heap armor is cursed");
	check(armor->cursedKnown, "the heap armor's curse is known");
	check(armor->glyph != nullptr, "the heap armor gains a glyph");
	check(armor->glyph != nullptr && armor->glyph->curse(),
	      "the heap armor's glyph is a curse");
	check(armor->glyph != nullptr &&
	          std::strcmp(armor->glyph->javaClassName(),
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "armor.curses.AntiEntropy") == 0,
	      "seed 11 gives the heap armor AntiEntropy");
}

// The hero branch: curse(Hero) prefers a glyph-less armor, curses it,
// then equips the curse and logs (EquipableItem::equipCursed / GLog).
void testCursingTrapHeroArmor() {
	WorldScope world;
	installLevel();
	const spd::Ref<hero_ns::Hero> hero = installHero(24);  // on the trap
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	hero->belongings.armor_ = armor;

	watabou::Random::pushGenerator(11);
	const spd::Ref<traps::CursingTrap> trap =
		spd::makeRef<traps::CursingTrap>();
	trap->set(24);
	trap->activate();
	watabou::Random::popGenerator();

	check(hero->belongings.armor_ == armor,
	      "the hero keeps wearing the armor");
	check(armor->cursed, "the hero's armor is cursed");
	check(armor->cursedKnown, "the hero's armor curse is known");
	check(armor->glyph != nullptr && armor->glyph->curse(),
	      "the hero's armor glyph is a curse");
	check(armor->glyph != nullptr &&
	          std::strcmp(armor->glyph->javaClassName(),
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "armor.curses.AntiEntropy") == 0,
	      "seed 11 gives the hero's armor AntiEntropy");
}

}  // namespace

int main() {
	// Pulls the generated registry (and so every hand-registered glyph TU)
	// into the link: the seeded rolls instantiate through spd::newInstance.
	check(spd::registeredClassCount() > 0,
	      "the Bundlable class registry is linked");
	// Keep every armor glyph/curse registration TU in the link: volatile
	// reads of the family anchor entries.
	for (std::size_t i = 0;
	     i < sizeof(kArmorGlyphAnchors) / sizeof(kArmorGlyphAnchors[0]); ++i) {
		(void)kArmorGlyphAnchors[i];
	}

	testSeededGlyphRoll();
	testSeededCurseRoll();
	testIgnoreList();
	testArmorInscribe();
	testArmorRandom();
	testCursingTrapHeapArmor();
	testCursingTrapHeroArmor();

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
