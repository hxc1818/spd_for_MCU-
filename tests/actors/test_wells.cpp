// Headless test for the wave-24A wells:
//   actors/blobs/WellWater, WaterOfHealth, WaterOfAwareness.
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// port:
//  1. Identity: javaClassName()/isInstanceOf() agree with the registry names,
//     alwaysVisible is Java's instance-initializer value, the landmark strings
//     are the dotted Notes.Landmark constants, and tileDesc() resolves the real
//     message text.
//  2. WellWater: evolve() copies cur into off and re-sums volume WITHOUT the
//     gas decay Blob::evolve applies; affect() clears the cell when the hero or
//     heap effect lands and leaves it alone otherwise.
//  3. WaterOfHealth: a dead hero is refused, a live one is cured (Poison is
//     detached), healed to HT and interrupted; affectItem() fills a Waterskin
//     and uncurses an uncursable item through ScrollOfRemoveCurse.
//  4. WaterOfAwareness: affectHero() discovers SECRET terrain and runs
//     Dungeon.observe() (installed through its test hook); affectItem()
//     identifies an unidentified item and skips an identified one.
//  5. affectCell(): a used well is rewritten to EMPTY_WELL and its water is
//     consumed.
//  6. Bundle round-trips for both concrete waters.
//
// INTERIOR CELLS: kCell is (4,4) of a 9x9 map, far from every border.
//
// FATAL PATHS (re-executed subprocesses, because spd::throwJavaException
// aborts and this build is -fno-exceptions):
//   * use(null) for both waters -- Java's NPE at the emitter call;
//   * WellWater::affect with no hero -- Java's NPE at Dungeon.hero.pos.
// The parent accepts any nonzero code except -1 and the two sentinels:
// Windows aborts can return negative NTSTATUS values such as 0xc0000409, so
// `rc > 0` would be wrong.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.
//
// Awareness.h is NOT included here on purpose: it is delivered at integration
// by the wave-24 buffs worker, so this worktree does not have it. The buff is
// found by its dotted registry name.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/WaterOfAwareness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/WaterOfHealth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/WellWater.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Waterskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace blobs = actors::blobs;
namespace heroes = actors::hero;
namespace items = spdn::items;

const char* const kWellWaterName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WellWater";
const char* const kWaterOfHealthName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfHealth";
const char* const kWaterOfAwarenessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfAwareness";
const char* const kBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob";
const char* const kEquipableItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kTestItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.TestWellsItem";
const char* const kPoisonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kAwarenessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Awareness";

const int32_t kWidth = 9;
// Interior cell (4,4) of a 9x9 map.
const int32_t kCell = 4 + 4 * kWidth;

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
		       "TestWellsLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A plain item whose identity surface is controllable: it can claim to be
// EquipableItem (so ScrollOfRemoveCurse::uncursable sees it) and it tracks
// identification without touching the sprite/quickslot world.
class TestItem : public items::Item {
public:
	explicit TestItem(bool claimsEquipable = false)
		: claimsEquipable_(claimsEquipable) {}

	const char* javaClassName() const override { return kTestItemName; }

	bool isInstanceOf(const char* n) const override {
		return std::strcmp(n, kTestItemName) == 0 ||
		       (claimsEquipable_ &&
		        std::strcmp(n, kEquipableItemName) == 0) ||
		       items::Item::isInstanceOf(n);
	}

	bool isIdentified() override { return identified_; }

	items::Item& identify(bool byHero) override {
		(void)byHero;
		identified_ = true;
		return *this;
	}

	bool identified_ = false;
	bool claimsEquipable_ = false;
};

// Test-only subclass exposing the protected surface.
class ProbeWellWater : public blobs::WellWater {
public:
	using blobs::WellWater::affect;
	using blobs::WellWater::evolve;
	using blobs::Blob::off;

	bool heroResult = false;
	int heroCalls = 0;
	spd::Ref<items::Item> itemResult;
	bool returnNull = false;
	int itemCalls = 0;

protected:
	bool affectHero(const spd::Ref<heroes::Hero>&) override {
		++heroCalls;
		return heroResult;
	}

	spd::Ref<items::Item> affectItem(spd::Ref<items::Item> item,
	                                int32_t) override {
		++itemCalls;
		if (returnNull) {
			return spd::Ref<items::Item>();
		}
		return itemResult ? itemResult : item;
	}
};

class ProbeWaterOfHealth : public blobs::WaterOfHealth {
public:
	using blobs::WaterOfHealth::affectHero;
	using blobs::WaterOfHealth::affectItem;
	using blobs::Blob::off;
};

class ProbeWaterOfAwareness : public blobs::WaterOfAwareness {
public:
	using blobs::WaterOfAwareness::affectHero;
	using blobs::WaterOfAwareness::affectItem;
	using blobs::Blob::off;
};

// Dungeon.hero as a Char: HeroFixture's provider pattern.
heroes::Hero* g_heroTarget = nullptr;

actors::Char* heroProvider() {
	return g_heroTarget;
}

void installHero(const spd::Ref<heroes::Hero>& h) {
	g_heroTarget = h.get();
	spdn::Dungeon::hero = h;
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
}

struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	int32_t oldDepth;

	WorldScope()
		: oldLevel(spdn::Dungeon::level), oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::depth = 0;
		spdn::Dungeon::hero = nullptr;
		g_heroTarget = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::depth = oldDepth;
		spdn::Dungeon::hero = nullptr;
		g_heroTarget = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
	}
};

// Dungeon::observe() is a loud stub in this build; the documented test seam
// installs a counting no-op so the real call site runs.
int g_observeCalls = 0;

void countingObserve() {
	++g_observeCalls;
}

struct ObserveScope {
	ObserveScope() { spdn::Dungeon::setObserveHookForTest(&countingObserve); }
	~ObserveScope() { spdn::Dungeon::setObserveHookForTest(nullptr); }
};

spd::Ref<TestLevel> makeLevel() {
	actors::Actor::clear();
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(kWidth, kWidth);
	spdn::Dungeon::level = level;
	return level;
}

// ---------------------------------------------------------------------------
// Identity and messages
// ---------------------------------------------------------------------------

template <class T>
void checkWaterIdentity(const char* javaName, const char* otherWaterName,
                        const char* landmark) {
	T water;

	check(std::strcmp(water.javaClassName(), javaName) == 0,
	      "javaClassName is the dotted Java name");
	check(water.isInstanceOf(javaName), "isInstanceOf own name");
	check(water.isInstanceOf(kWellWaterName), "isInstanceOf WellWater");
	check(water.isInstanceOf(kBlobName), "isInstanceOf Blob");
	check(!water.isInstanceOf(otherWaterName), "is not the other well water");
	check(water.actPriority() == actors::Actor::BLOB_PRIO,
	      "actPriority is Java's BLOB_PRIO");
	check(water.alwaysVisible, "well water is always visible");
	check(std::strcmp(water.landmark(), landmark) == 0,
	      "landmark is the dotted Notes.Landmark constant");

	const spd::String desc = water.tileDesc();
	check(!desc.isEmpty(), "tileDesc is never Java's null");
	check(!desc.equals(spdn::messages::Messages::NO_TEXT_FOUND),
	      "tileDesc resolves the baked message text");
}

void testIdentity() {
	checkWaterIdentity<blobs::WaterOfHealth>(
		kWaterOfHealthName, kWaterOfAwarenessName,
		"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
		".WELL_OF_HEALTH");
	checkWaterIdentity<blobs::WaterOfAwareness>(
		kWaterOfAwarenessName, kWaterOfHealthName,
		"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
		".WELL_OF_AWARENESS");
}

// ---------------------------------------------------------------------------
// WellWater
// ---------------------------------------------------------------------------

void testWellWaterEvolveKeepsField() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();

	ProbeWellWater probe;
	probe.seed(*level, kCell, 5);

	check(probe.act(), "act() returns true");
	check(probe.cur[static_cast<size_t>(kCell)] == 5,
	      "well water copies cur into off (no decay)");
	check(probe.off[static_cast<size_t>(kCell)] == 5,
	      "off holds the same value");
	check(probe.volume == 5, "volume is re-summed");

	check(probe.act(), "act() returns true again");
	check(probe.cur[static_cast<size_t>(kCell)] == 5,
	      "the field never decays, unlike Blob::evolve");
	check(probe.volume == 5, "volume stays the same");
}

void testWellWaterAffectHero() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();
	const spd::Ref<heroes::Hero> h = spd::makeRef<heroes::Hero>();
	installHero(h);
	h->pos = kCell;

	ProbeWellWater probe;
	probe.seed(*level, kCell, 5);

	probe.heroResult = false;
	check(!probe.affect(kCell), "a hero effect that does not land leaves it");
	check(probe.heroCalls == 1, "affectHero was reached");
	check(probe.cur[static_cast<size_t>(kCell)] == 5,
	      "the cell is not cleared");

	probe.heroResult = true;
	check(probe.affect(kCell), "a landing hero effect consumes the water");
	check(probe.cur[static_cast<size_t>(kCell)] == 0, "the cell is cleared");
	check(probe.volume == 0, "clear() subtracts the cell from volume");
}

void testWellWaterAffectHeap() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();
	const spd::Ref<heroes::Hero> h = spd::makeRef<heroes::Hero>();
	installHero(h);
	h->pos = kCell - 1;

	ProbeWellWater probe;

	// (a) affectItem returns the same item: heap untouched, cell cleared.
	{
		const spd::Ref<TestItem> oldItem = spd::makeRef<TestItem>();
		const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
		heap->pos = kCell;
		heap->drop(oldItem);
		level->heaps.put(kCell, heap);

		probe.seed(*level, kCell, 5);
		probe.itemResult = oldItem;
		check(probe.affect(kCell), "a landing item effect consumes the water");
		check(heap->peek() == oldItem, "the same item stays on the heap");
		check(probe.cur[static_cast<size_t>(kCell)] == 0,
		      "the cell is cleared");
		level->heaps.remove(kCell);
	}

	// (b) a stack of 2 loses one unit and receives the new item.
	{
		const spd::Ref<TestItem> oldItem = spd::makeRef<TestItem>();
		oldItem->quantity(2);
		const spd::Ref<TestItem> newItem = spd::makeRef<TestItem>();
		const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
		heap->pos = kCell;
		heap->drop(oldItem);
		level->heaps.put(kCell, heap);

		probe.seed(*level, kCell, 5);
		probe.itemResult = newItem;
		check(probe.affect(kCell), "the converted stack consumes the water");
		check(oldItem->quantity() == 1, "the old stack lost one unit");
		check(heap->peek() == newItem, "the new item was dropped on top");
		check(heap->size() == 2, "both items are on the heap");
		level->heaps.remove(kCell);
	}

	// (c) the last unit is replaced in place.
	{
		const spd::Ref<TestItem> oldItem = spd::makeRef<TestItem>();
		const spd::Ref<TestItem> newItem = spd::makeRef<TestItem>();
		const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
		heap->pos = kCell;
		heap->drop(oldItem);
		level->heaps.put(kCell, heap);

		probe.seed(*level, kCell, 5);
		probe.itemResult = newItem;
		check(probe.affect(kCell), "the replacement consumes the water");
		check(heap->size() == 1, "one item remains");
		check(heap->peek() == newItem, "the heap holds the new item");
		level->heaps.remove(kCell);
	}

	// (d) no hero and no heap on the cell: nothing happens.
	{
		h->pos = kCell - 1;
		check(!probe.affect(kCell), "an empty cell is not affected");
	}

	// (e) affectItem refuses the item (null): Java moves the heap to a
	// passable neighbour through Level::drop, and the water stays behind.
	{
		// Every neighbour is passable, so the do/while exits immediately.
		for (int32_t dy = -1; dy <= 1; dy++) {
			for (int32_t dx = -1; dx <= 1; dx++) {
				if (dx == 0 && dy == 0) continue;
				level->passable[static_cast<size_t>(kCell + dx +
				                                    dy * kWidth)] = 1;
			}
		}

		const spd::Ref<TestItem> item = spd::makeRef<TestItem>();
		const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
		heap->pos = kCell;
		heap->drop(item);
		level->heaps.put(kCell, heap);

		probe.seed(*level, kCell, 5);
		probe.returnNull = true;
		check(!probe.affect(kCell), "an unconverted item is not consumed");
		check(level->heaps.get(kCell) == nullptr,
		      "the emptied heap is removed from its cell");

		int moved = 0;
		for (int32_t dy = -1; dy <= 1; dy++) {
			for (int32_t dx = -1; dx <= 1; dx++) {
				if (dx == 0 && dy == 0) continue;
				const spd::Ref<items::Heap> neighbour =
					level->heaps.get(kCell + dx + dy * kWidth);
				if (neighbour != nullptr && neighbour->peek() == item) {
					++moved;
				}
			}
		}
		check(moved == 1, "Level::drop put the item on one neighbour");
		check(probe.cur[static_cast<size_t>(kCell)] == 5,
		      "the water is not consumed when the item is not converted");
		probe.returnNull = false;
		level->heaps.remove(kCell);
	}
}

// ---------------------------------------------------------------------------
// WaterOfHealth
// ---------------------------------------------------------------------------

void testWaterOfHealthAffectHero() {
	WorldScope world;
	makeLevel();
	const spd::Ref<heroes::Hero> h = spd::makeRef<heroes::Hero>();
	installHero(h);

	ProbeWaterOfHealth probe;

	h->HP = 0;
	check(!probe.affectHero(h), "a dead hero is not affected");

	h->HP = 5;
	// Poison::attachTo keeps Java's quirk: without a sprite it returns false
	// even though the buff attached (Poison.java:92-100). Use the factory the
	// game code uses, then give the buff a duration.
	buffs::Buff::affect<buffs::Poison>(h, kPoisonName)->set(5.0f);
	check(h->buff(kPoisonName) != nullptr, "Poison is attached by name");

	check(probe.affectHero(h), "a live hero is affected");
	check(h->HP == h->HT, "the hero is healed to full");
	check(h->buff(kPoisonName) == nullptr, "cure() detaches Poison");
}

void testWaterOfHealthAffectItem() {
	WorldScope world;
	makeLevel();
	ProbeWaterOfHealth probe;

	const spd::Ref<items::Waterskin> skin =
		spd::makeRef<items::Waterskin>();
	check(!skin->isFull(), "the waterskin starts empty");
	const spd::Ref<items::Item> filled = probe.affectItem(skin, kCell);
	check(filled == skin, "the filled waterskin is returned");
	check(skin->isFull(), "the waterskin is filled");

	const spd::Ref<TestItem> cursed = spd::makeRef<TestItem>(true);
	cursed->cursed = true;
	cursed->cursedKnown = false;
	const spd::Ref<items::Item> cleansed = probe.affectItem(cursed, kCell);
	check(cleansed == cursed, "the uncursed item is returned");
	check(!cursed->cursed, "the item is uncursed");
	check(cursed->cursedKnown, "the curse is now known");

	const spd::Ref<TestItem> plain = spd::makeRef<TestItem>(false);
	check(probe.affectItem(plain, kCell) == nullptr,
	      "an ordinary item is not affected");
}

// ---------------------------------------------------------------------------
// WaterOfAwareness
// ---------------------------------------------------------------------------

void testWaterOfAwarenessAffectHero() {
	ObserveScope observe;
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();
	const spd::Ref<heroes::Hero> h = spd::makeRef<heroes::Hero>();
	installHero(h);
	h->pos = kCell;

	level->map[static_cast<size_t>(kCell)] = levels::Terrain::SECRET_DOOR;
	level->heroFOV[static_cast<size_t>(kCell)] = 1;

	ProbeWaterOfAwareness probe;
	check(probe.affectHero(h), "the awareness well affects the hero");
	check(level->map[static_cast<size_t>(kCell)] == levels::Terrain::DOOR,
	      "SECRET terrain is discovered");
	check(g_observeCalls == 1, "Dungeon.observe() runs exactly once");
	check(h->buff(kAwarenessName) != nullptr,
	      "Awareness is prolonged onto the hero");
}

void testWaterOfAwarenessAffectItem() {
	WorldScope world;
	makeLevel();
	ProbeWaterOfAwareness probe;

	const spd::Ref<TestItem> unknown = spd::makeRef<TestItem>(false);
	const spd::Ref<items::Item> identified =
		probe.affectItem(unknown, kCell);
	check(identified == unknown, "the identified item is returned");
	check(unknown->identified_, "the item was identified");

	const spd::Ref<TestItem> known = spd::makeRef<TestItem>(false);
	known->identified_ = true;
	check(probe.affectItem(known, kCell) == nullptr,
	      "an already identified item is skipped");
}

// ---------------------------------------------------------------------------
// WellWater::affectCell
// ---------------------------------------------------------------------------

void testAffectCell() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();
	const spd::Ref<heroes::Hero> h = spd::makeRef<heroes::Hero>();
	installHero(h);
	h->pos = kCell;

	const spd::Class* const waterClass = spd::findClass(kWaterOfHealthName);
	check(waterClass != nullptr, "WaterOfHealth is registered");
	if (waterClass == nullptr) {
		return;
	}

	const spd::Ref<blobs::WaterOfHealth> water =
		spd::makeRef<blobs::WaterOfHealth>();
	water->seed(*level, kCell, 5);
	level->blobs.put(waterClass, spd::Ref<blobs::Blob>(water));

	level->map[static_cast<size_t>(kCell)] = levels::Terrain::WELL;
	blobs::WellWater::affectCell(kCell);

	check(level->map[static_cast<size_t>(kCell)] ==
	          levels::Terrain::EMPTY_WELL,
	      "a used well becomes an empty well");
	check(water->cur[static_cast<size_t>(kCell)] == 0,
	      "the water on the cell is consumed");
	check(water->volume == 0, "the whole volume is consumed");
}

// ---------------------------------------------------------------------------
// Bundle round-trips
// ---------------------------------------------------------------------------

template <class T>
void checkBundleRoundTrip(const char* what) {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();

	T blob;
	blob.seed(*level, kCell, 5);

	spd::Bundle bundle;
	blob.storeInBundle(bundle);

	T restored;
	restored.restoreFromBundle(bundle);

	check(restored.volume == 5, what);
	check(restored.cur.size() == static_cast<size_t>(level->length()),
	      "restore rebuilds the level-sized field");
	check(restored.cur[static_cast<size_t>(kCell)] == 5,
	      "restore reads the seeded amount");
	check(restored.off.size() == restored.cur.size(),
	      "restore rebuilds off");
}

void testBundleRoundTrips() {
	checkBundleRoundTrip<ProbeWaterOfHealth>(
		"WaterOfHealth round-trips through the Bundle");
	checkBundleRoundTrip<ProbeWaterOfAwareness>(
		"WaterOfAwareness round-trips through the Bundle");
}

// ---------------------------------------------------------------------------
// Fatal cases: re-exec the binary as a child, only "the child died" passes.
// ---------------------------------------------------------------------------

void fatalWaterOfHealthUseNull() {
	const spd::Ref<blobs::WaterOfHealth> blob =
		spd::makeRef<blobs::WaterOfHealth>();
	blob->use(nullptr);
}

void fatalWaterOfAwarenessUseNull() {
	const spd::Ref<blobs::WaterOfAwareness> blob =
		spd::makeRef<blobs::WaterOfAwareness>();
	blob->use(nullptr);
}

void fatalWellWaterNoHero() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(kWidth, kWidth);
	spdn::Dungeon::level = level;

	ProbeWellWater probe;
	probe.seed(*level, kCell, 5);
	probe.affect(kCell);  // Dungeon.hero is null -> NPE
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kFatalCases[] = {
	{"waterofhealth-use-null", fatalWaterOfHealthUseNull},
	{"waterofawareness-use-null", fatalWaterOfAwarenessUseNull},
	{"wellwater-no-hero", fatalWellWaterNoHero},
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

	testIdentity();
	testWellWaterEvolveKeepsField();
	testWellWaterAffectHero();
	testWellWaterAffectHeap();
	testWaterOfHealthAffectHero();
	testWaterOfHealthAffectItem();
	testWaterOfAwarenessAffectHero();
	testWaterOfAwarenessAffectItem();
	testAffectCell();
	testBundleRoundTrips();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	const int fatalFailures = runParent(exe);

	if (g_failures != 0 || fatalFailures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("test_wells: all %d checks passed\n", g_checks);
	return 0;
}
