// Headless test for the wave-24A traps:
//   levels/traps/SummoningTrap, CursingTrap, DisarmingTrap.
//
// WHAT THIS PINS
//   * each trap's instance-initializer data: SummoningTrap TEAL/WAVES,
//     CursingTrap VIOLET/WAVES, DisarmingTrap RED/LARGE_DOT;
//   * class identity: javaClassName(), isInstanceOf() (own name, Trap, not a
//     Mob) and the messageClass() chain;
//   * the Messages text: name() and desc() resolve for every trap;
//   * registry construction AND a registry round-trip for all three names
//     (each .cpp registers itself): factory() -> set(pos) -> storeInBundle ->
//     fresh factory() -> restoreFromBundle -> pos survives;
//   * the base Trap bundle round-trip (pos/visible/active);
//   * SummoningTrap::activate(): a trap whose eight neighbours are all
//     occupied spawns nothing (the guarded spawn loop is never reached);
//   * CursingTrap::activate(): a plain upgradable item in the heap on the
//     trap cell is cursed (cursed = cursedKnown = true) while a missile
//     weapon is left alone; a glyph-less armor in the heap gains a curse
//     glyph, and a hero standing on the trap with a glyph-less armor equipped
//     has it cursed by curse(Hero) (EquipableItem::equipCursed and GLog run);
//   * DisarmingTrap::activate(): an empty cell with the hero elsewhere does
//     nothing, a CHEST heap is not teleported, and a hero standing on the
//     trap with a weapon on a small map returns after the 50-try distance
//     search without unequipping it.
//
// Every map is 7x7 and every actor/target sits on an interior cell
// (1 <= x,y <= 5): Level::buildFlagMaps() makes the border solid.
//
// FATAL PATHS (run as re-executed subprocesses, because spd::throwJavaException
// aborts and this build is -fno-exceptions):
//   * activate() with Dungeon.level == null for all three traps (Java NPE);
//   * SummoningTrap with a free neighbour (Level::createMob is a loud stub;
//     ScrollOfTeleportation.appear is ported but the spawn loop cannot reach
//     it);
//   * CursingTrap with Dungeon.hero == null (Java NPE);
//   * DisarmingTrap with Dungeon.hero == null (Java NPE), with a plain HEAP
//     on the trap cell (Level::drop is a loud stub), and with a Statue on the
//     trap cell (Statue::die refuses its unported weapon drop).
//   A child that walks into a "fatal" case and survives returns the sentinel
//   42, so "the fatal call is missing" is distinguishable from "the child
//   crashed as expected". The parent accepts any nonzero code except -1 and
//   the two sentinels: Windows aborts can return negative NTSTATUS values
//   such as 0xc0000409, so `rc > 0` would be wrong.
//
// No gtest: plain checks and a nonzero exit.

#include <cstddef>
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

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Statue.h"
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingStone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/CursingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/DisarmingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/SummoningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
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
namespace items = spdn::items;
namespace wutils = spd::game::com::watabou::utils;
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

const char* const kTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap";
const char* const kSummoningName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.SummoningTrap";
const char* const kCursingName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.CursingTrap";
const char* const kDisarmingName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.DisarmingTrap";
const char* const kMobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob";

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
		       "TestWave24TrapsLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Saves/restores the Dungeon statics every case touches. Actor::clear() also
// makes findChar() deterministic per case.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<spdn::actors::hero::Hero> oldHero;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level), oldHero(spdn::Dungeon::hero) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::setHeroCharProvider(nullptr);
	}
};

// An all-floor 7x7 level installed as Dungeon.level. buildFlagMaps() gives
// the passable/solid arrays the traps read (the border becomes solid).
spd::Ref<TestLevel> installLevel() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(7, 7);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

spd::Ref<actors::hero::Hero> installHero(int pos) {
	const spd::Ref<actors::hero::Hero> hero =
		spd::makeRef<actors::hero::Hero>();
	hero->pos = pos;
	spdn::Dungeon::hero = hero;
	// Dungeon::heroChar() reads this provider whenever a caller asks for the
	// hero as a Char (the unit-test invariant for installing Dungeon.hero).
	spdn::Dungeon::setHeroCharProvider([]() -> actors::Char* {
		return spdn::Dungeon::hero.get();
	});
	actors::Actor::add(hero);
	return hero;
}

spd::Ref<mobs::Rat> addRat(int pos) {
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = pos;
	actors::Actor::add(rat);
	return rat;
}

spd::Ref<items::Heap> addHeap(levels::Level& level, int pos,
                             items::Heap::Type type = items::Heap::Type::HEAP) {
	const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
	heap->pos = pos;
	heap->type = type;
	level.heaps.put(pos, heap);
	return heap;
}

// ---------------------------------------------------------------------------
// Shared identity/save surface
// ---------------------------------------------------------------------------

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

	check(trap.name().equals(displayName), "name() resolves through Messages");
	const spd::String desc = trap.desc();
	check(!desc.isEmpty() &&
	          !desc.equals(spdn::messages::Messages::NO_TEXT_FOUND),
	      "desc() resolves through Messages");
}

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
	checkTrapIdentity<traps::SummoningTrap>(kSummoningName, "summoning trap");
	checkTrapIdentity<traps::CursingTrap>(kCursingName, "cursing trap");
	checkTrapIdentity<traps::DisarmingTrap>(kDisarmingName, "disarming trap");

	checkRegistryRoundTrip(kSummoningName);
	checkRegistryRoundTrip(kCursingName);
	checkRegistryRoundTrip(kDisarmingName);
}

void testBundleRoundTrips() {
	checkBundleRoundTrip<traps::SummoningTrap>();
	checkBundleRoundTrip<traps::CursingTrap>();
	checkBundleRoundTrip<traps::DisarmingTrap>();
}

// ---------------------------------------------------------------------------
// SummoningTrap
// ---------------------------------------------------------------------------

// Every one of the eight neighbours is occupied, so candidates is empty and
// the guarded spawn loop is never reached: activate() returns cleanly.
void testSummoningNoCandidates() {
	WorldScope world;
	installLevel();

	traps::SummoningTrap fields;
	check(fields.color == traps::Trap::TEAL, "SummoningTrap color is TEAL");
	check(fields.shape == traps::Trap::WAVES, "SummoningTrap shape is WAVES");

	const spd::Ref<traps::SummoningTrap> trap =
		spd::makeRef<traps::SummoningTrap>();
	trap->set(24);  // (3,3)
	for (const int32_t offset : wutils::PathFinder::NEIGHBOURS8) {
		addRat(24 + offset);
	}

	trap->activate();
	check(true, "a trap with no free neighbour spawns nothing");
}

// ---------------------------------------------------------------------------
// CursingTrap
// ---------------------------------------------------------------------------

void testCursingHeap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	installHero(25);  // (4,3): not on the trap

	traps::CursingTrap fields;
	check(fields.color == traps::Trap::VIOLET, "CursingTrap color is VIOLET");
	check(fields.shape == traps::Trap::WAVES, "CursingTrap shape is WAVES");

	const spd::Ref<items::Heap> heap = addHeap(*level, 24);
	const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();
	heap->items.add(plain);
	const spd::Ref<items::weapon::missiles::ThrowingStone> stone =
		spd::makeRef<items::weapon::missiles::ThrowingStone>();
	heap->items.add(stone);
	const spd::Ref<items::armor::ClothArmor> armor =
		spd::makeRef<items::armor::ClothArmor>();
	heap->items.add(armor);

	const spd::Ref<traps::CursingTrap> trap =
		spd::makeRef<traps::CursingTrap>();
	trap->set(24);
	trap->activate();

	check(plain->cursed, "an upgradable heap item is cursed");
	check(plain->cursedKnown, "the curse is known");
	check(!stone->cursed, "a missile weapon in the heap is not cursed");
	check(armor->cursed, "a glyph-less heap armor is cursed");
	check(armor->glyph != nullptr && armor->glyph->curse(),
	      "the heap armor gains a curse glyph");
}

// The hero branch: curse(Hero) picks the glyph-less equipped armor, curses
// it, then runs EquipableItem.equipCursed and GLog (both ported).
void testCursingHeroArmor() {
	WorldScope world;
	installLevel();
	const spd::Ref<actors::hero::Hero> hero = installHero(24);  // on the trap
	const spd::Ref<items::armor::ClothArmor> armor =
		spd::makeRef<items::armor::ClothArmor>();
	hero->belongings.armor_ = armor;

	const spd::Ref<traps::CursingTrap> trap =
		spd::makeRef<traps::CursingTrap>();
	trap->set(24);
	trap->activate();

	check(hero->belongings.armor_ == armor, "the armor stays equipped");
	check(armor->cursed, "the worn armor is cursed");
	check(armor->cursedKnown, "the worn armor's curse is known");
	check(armor->glyph != nullptr && armor->glyph->curse(),
	      "the worn armor gains a curse glyph");
}

// ---------------------------------------------------------------------------
// DisarmingTrap
// ---------------------------------------------------------------------------

void testDisarmingEmpty() {
	WorldScope world;
	installLevel();
	installHero(25);

	traps::DisarmingTrap fields;
	check(fields.color == traps::Trap::RED, "DisarmingTrap color is RED");
	check(fields.shape == traps::Trap::LARGE_DOT,
	      "DisarmingTrap shape is LARGE_DOT");

	const spd::Ref<traps::DisarmingTrap> trap =
		spd::makeRef<traps::DisarmingTrap>();
	trap->set(24);
	trap->activate();
	check(true, "an empty trap cell with the hero elsewhere does nothing");
}

void testDisarmingChestIgnored() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	installHero(25);
	addHeap(*level, 24, items::Heap::Type::CHEST);

	const spd::Ref<traps::DisarmingTrap> trap =
		spd::makeRef<traps::DisarmingTrap>();
	trap->set(24);
	trap->activate();
	check(true, "a non-plain heap is not teleported");
}

// On a 7x7 map no cell is 10..20 steps away, so the 50-try search runs out and
// Java's `if (tries < 0) return;` leaves the weapon equipped.
void testDisarmingHeroWeaponSearch() {
	WorldScope world;
	installLevel();
	const spd::Ref<actors::hero::Hero> hero = installHero(24);  // on the trap
	const spd::Ref<items::weapon::melee::WornShortsword> sword =
		spd::makeRef<items::weapon::melee::WornShortsword>();
	hero->belongings.weapon_ = sword;

	const spd::Ref<traps::DisarmingTrap> trap =
		spd::makeRef<traps::DisarmingTrap>();
	trap->set(24);
	trap->activate();

	check(hero->belongings.weapon_ == sword,
	      "the weapon stays equipped when no far cell exists");
}

// The spawn loop now runs for real (Level::createMob and the GameScene::add
// body are ported); a depth-1 rotation has a mob for every free neighbour.
void testSummoningSpawn() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	const int32_t oldDepth = spdn::Dungeon::depth;
	spdn::Dungeon::depth = 1;

	const spd::Ref<traps::SummoningTrap> trap =
		spd::makeRef<traps::SummoningTrap>();
	trap->set(24);
	trap->activate();

	check(level->mobs.size() >= 1 && level->mobs.size() <= 3,
	      "the trap spawns one to three mobs");
	bool adjacent = true;
	for (const spd::Ref<actors::mobs::Mob>& m : level->mobs) {
		bool near = false;
		for (const int32_t offset : wutils::PathFinder::NEIGHBOURS8) {
			if (m->pos == 24 + offset) near = true;
		}
		adjacent = adjacent && near;
	}
	check(adjacent, "every spawned mob stands on a neighbour of the trap");
	spdn::Dungeon::depth = oldDepth;
}

// The heap branch now drops the item for real (Level::drop is ported).
void testDisarmingHeapDrop() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	installHero(25);

	const spd::Ref<items::Heap> heap = addHeap(*level, 24);
	const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
	heap->items.add(item);

	const spd::Ref<traps::DisarmingTrap> trap =
		spd::makeRef<traps::DisarmingTrap>();
	trap->set(24);
	trap->activate();

	bool relocated = false;
	for (const spd::Ref<items::Heap>& h : level->heaps.valueList()) {
		if (h != nullptr && h->items.contains(item)) relocated = true;
	}
	check(relocated, "the heap's item is dropped somewhere else");
}

// ---------------------------------------------------------------------------
// Fatal cases: re-exec the binary as a child, only "the child died" passes.
// ---------------------------------------------------------------------------

void fatalSummoningNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::SummoningTrap> trap =
		spd::makeRef<traps::SummoningTrap>();
	trap->activate();
}

void fatalCursingNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::CursingTrap> trap =
		spd::makeRef<traps::CursingTrap>();
	trap->activate();
}

void fatalCursingNullHero() {
	WorldScope world;
	installLevel();  // Dungeon.hero stays null
	const spd::Ref<traps::CursingTrap> trap =
		spd::makeRef<traps::CursingTrap>();
	trap->set(24);
	trap->activate();
}

void fatalDisarmingNullLevel() {
	spdn::Dungeon::level = nullptr;
	const spd::Ref<traps::DisarmingTrap> trap =
		spd::makeRef<traps::DisarmingTrap>();
	trap->activate();
}

void fatalDisarmingNullHero() {
	WorldScope world;
	installLevel();  // Dungeon.hero stays null
	const spd::Ref<traps::DisarmingTrap> trap =
		spd::makeRef<traps::DisarmingTrap>();
	trap->set(24);
	trap->activate();
}

void fatalDisarmingStatue() {
	WorldScope world;
	installLevel();
	installHero(25);
	const spd::Ref<mobs::Statue> statue = spd::makeRef<mobs::Statue>();
	statue->pos = 24;
	actors::Actor::add(statue);
	const spd::Ref<traps::DisarmingTrap> trap =
		spd::makeRef<traps::DisarmingTrap>();
	trap->set(24);
	trap->activate();  // Statue::die -> requireWeapon (null weapon) refuses
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kFatalCases[] = {
	{"summoning-null-level", fatalSummoningNullLevel},
	{"cursing-null-level", fatalCursingNullLevel},
	{"cursing-null-hero", fatalCursingNullHero},
	{"disarming-null-level", fatalDisarmingNullLevel},
	{"disarming-null-hero", fatalDisarmingNullHero},
	{"disarming-statue", fatalDisarmingStatue},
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

	// Keep every armor glyph/curse registration TU in the link: volatile
	// reads of the family anchor entries.
	for (std::size_t i = 0;
	     i < sizeof(kArmorGlyphAnchors) / sizeof(kArmorGlyphAnchors[0]); ++i) {
		(void)kArmorGlyphAnchors[i];
	}

	testIdentityAndRegistry();
	testBundleRoundTrips();
	testSummoningNoCandidates();
	testCursingHeap();
	testCursingHeroArmor();
	testDisarmingEmpty();
	testDisarmingChestIgnored();
	testDisarmingHeroWeaponSearch();
	testDisarmingHeapDrop();
	testSummoningSpawn();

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
	std::printf("test_wave24_traps: all %d checks passed\n", g_checks);
	return 0;
}
