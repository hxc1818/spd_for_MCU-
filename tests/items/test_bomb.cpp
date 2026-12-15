// Headless test for items/bombs/Bomb and its Fuse actor.
//
// WHAT THIS PINS
//   * identity: javaClassName()/isInstanceOf()/messageClass() for Bomb,
//     ConjuredBomb and DoubleBomb, and the Messages text (name/desc);
//   * the instance-initializer fields: stackable, usesTargeting, the
//     LIGHTTHROW default action, the three actions, value() and the
//     non-upgradable/always-identified overrides;
//   * the Fuse countdown: a lit fuse is scheduled two turns out, then its
//     act() finds the bomb in a heap, removes and explodes it, destroys the
//     now-empty heap and snuffs itself;
//   * explode(): a Mob within range is damaged, a flamable cell is destroyed
//     (EMBERS) with Dungeon::observe() through its test hook, and a heap item
//     caught in the blast is discarded with its heap;
//   * the "fuse" bundle member: an unlit bomb writes no key, a lit one writes
//     Bomb$Fuse and restores it through the registry (Bomb's own Item fields
//     round-trip in both cases).
//
// Every map is 7x7 and every actor/target sits on an interior cell
// (1 <= x,y <= 5): Level::buildFlagMaps() makes the border solid.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace bombs = spdn::items::bombs;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;

const char* const kBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb";
const char* const kFuseName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb$Fuse";
const char* const kConjuredName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb$ConjuredBomb";
const char* const kDoubleName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb$DoubleBomb";
const char* const kItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";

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

void checkStr(const std::string& got, const char* want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

// Exposes the protected surface the Java tests would reach with reflection.
class BombProbe : public bombs::Bomb {
public:
	using bombs::Bomb::createFuse;
	using bombs::Bomb::explosionRange;
	using bombs::Bomb::onThrow;
};

// ---------------------------------------------------------------------------
// Level/world scaffolding (same shape as test_wave24_traps_b.cpp)
// ---------------------------------------------------------------------------

class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestWave25ABombLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Saves/restores the Dungeon statics every case touches. Actor::clear() also
// makes findChar()/the scheduler deterministic per case.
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

// Dungeon::observe() is a loud stub without a hook; the explosion calls it
// after terrain damage.
int g_observeCalls = 0;
void countObserve() { ++g_observeCalls; }

struct ObserveScope {
	ObserveScope() { spdn::Dungeon::setObserveHookForTest(&countObserve); }
	~ObserveScope() { spdn::Dungeon::setObserveHookForTest(nullptr); }
};

spd::Ref<TestLevel> installLevel(int w = 7, int h = 7) {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(w, h);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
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
// Identity and the item surface
// ---------------------------------------------------------------------------

void testIdentityAndMessages() {
	const spd::Ref<bombs::Bomb> bomb = spd::makeRef<bombs::Bomb>();

	checkStr(bomb->javaClassName(), kBombName, "Bomb javaClassName");
	check(bomb->isInstanceOf(kBombName), "Bomb isInstanceOf itself");
	check(bomb->isInstanceOf(kItemName), "Bomb isInstanceOf Item");
	check(!bomb->isInstanceOf(kFuseName), "Bomb is not a Fuse");

	const spdn::messages::MessageClass* const chain = bomb->messageClass();
	check(chain != nullptr && std::strcmp(chain->name, kBombName) == 0,
	      "Bomb messageClass starts at Bomb");
	check(chain != nullptr && chain->superclass != nullptr &&
	          std::strcmp(chain->superclass->name, kItemName) == 0,
	      "Bomb messageClass links onto Item");

	checkStr(bomb->name().str(), "bomb", "Bomb name resolves");
	const std::string desc = bomb->desc().str();
	check(desc.find(spdn::messages::Messages::NO_TEXT_FOUND) ==
	          std::string::npos,
	      "Bomb desc resolves");
	check(desc.find("fuse") != std::string::npos,
	      "an unlit Bomb desc mentions the fuse");

	const spd::Ref<bombs::Bomb::DoubleBomb> dbl =
		spd::makeRef<bombs::Bomb::DoubleBomb>();
	checkStr(dbl->javaClassName(), kDoubleName, "DoubleBomb javaClassName");
	check(dbl->isInstanceOf(kDoubleName), "DoubleBomb isInstanceOf itself");
	check(dbl->isInstanceOf(kBombName), "DoubleBomb isInstanceOf Bomb");
	check(dbl->messageClass() != nullptr &&
	          std::strcmp(dbl->messageClass()->name, kDoubleName) == 0,
	      "DoubleBomb has its own message chain");
	checkStr(dbl->name().str(), "two bombs", "DoubleBomb name resolves");

	const spd::Ref<bombs::Bomb::ConjuredBomb> conj =
		spd::makeRef<bombs::Bomb::ConjuredBomb>();
	checkStr(conj->javaClassName(), kConjuredName,
	         "ConjuredBomb javaClassName");
	check(conj->isInstanceOf(kConjuredName), "ConjuredBomb isInstanceOf itself");
	check(conj->isInstanceOf(kBombName), "ConjuredBomb isInstanceOf Bomb");
}

void testFieldsAndActions() {
	BombProbe bomb;
	check(bomb.stackable, "Bomb is stackable");
	check(bomb.usesTargeting, "Bomb uses targeting");
	checkStr(bomb.defaultAction().str(), "LIGHTTHROW",
	         "Bomb default action is LIGHTTHROW");
	checkEq(bomb.explosionRange(), 1, "Bomb explosion range is 1");
	check(bomb.explodesDestructively(), "Bomb explodes destructively");

	const spd::ArrayList<spd::String> actions = bomb.actions(nullptr);
	checkEq(actions.size(), 3, "Bomb actions: DROP, THROW, LIGHTTHROW");
	checkStr(actions.get(0).str(), "DROP", "first action is DROP");
	checkStr(actions.get(1).str(), "THROW", "second action is THROW");
	checkStr(actions.get(2).str(), "LIGHTTHROW",
	         "third action is LIGHTTHROW");

	check(!bomb.isUpgradable(), "Bomb is not upgradable");
	check(bomb.isIdentified(), "Bomb is always identified");

	BombProbe stack;
	stack.quantity(4);
	checkEq(stack.value(), 60, "Bomb value is 15 per quantity");

	checkStr(stack.actionName(spd::String("LIGHTTHROW"), nullptr).str(),
	         "LIGHT & THROW", "the LIGHTTHROW action name resolves");

	// isSimilar compares the fuse identity, so a lit bomb differs from an
	// unlit one even though both are the same class.
	BombProbe lit;
	BombProbe unlit;
	check(lit.isSimilar(unlit), "two fuse-less bombs are similar");
	lit.fuse = lit.createFuse();
	lit.fuse->ignite(lit);
	check(!lit.isSimilar(unlit), "a lit bomb is not similar to an unlit one");
}

// ---------------------------------------------------------------------------
// Fuse
// ---------------------------------------------------------------------------

void testFuseCountdown() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<BombProbe> bomb = spd::makeRef<BombProbe>();
	const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
	heap->pos = 24;
	level->heaps.put(24, heap);
	heap->drop(bomb);

	const spd::Ref<bombs::Bomb::Fuse> fuse = bomb->createFuse();
	bomb->fuse = fuse;
	fuse->ignite(*bomb);
	actors::Actor::addDelayed(fuse, 2);
	checkEq(static_cast<long long>(fuse->cooldown()), 2,
	        "a lit fuse is scheduled two turns out");

	// One scheduler step: the fuse finds the bomb, removes and explodes it,
	// destroys the empty heap and snuffs itself.
	actors::Actor::processOne();

	check(bomb->fuse == nullptr, "the fuse clears itself after the blast");
	check(!level->heaps.containsKey(24),
	      "the bomb's now-empty heap is destroyed");
	check(heap->isEmpty(), "the bomb heap is empty");
}

// ---------------------------------------------------------------------------
// Explosion
// ---------------------------------------------------------------------------

void testExplodeDamageAndTerrain() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	spdn::Dungeon::depth = 1;

	const spd::Ref<mobs::Rat> rat = addRat(25, 1000);

	// A flamable cell next to the blast; buildFlagMaps() derives the
	// flamable array from the terrain flags.
	level->map[17] = levels::Terrain::GRASS;
	level->buildFlagMaps();

	g_observeCalls = 0;
	{
		ObserveScope observe;
		const spd::Ref<bombs::Bomb> bomb = spd::makeRef<bombs::Bomb>();
		bomb->explode(24);
	}

	check(rat->HP < 1000, "the blast damages a Mob within range");
	check(level->map[17] == levels::Terrain::EMBERS,
	      "flamable terrain caught in the blast is destroyed");
	checkEq(g_observeCalls, 1,
	        "Dungeon::observe() runs once after terrain damage");
}

void testHeapItemDestruction() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
	heap->pos = 25;
	level->heaps.put(25, heap);
	// A seed is not equipment and not upgradable: Heap::explode discards it
	// (the same item test_heap.cpp uses for its explode case).
	const spd::Ref<spdn::plants::Sungrass::Seed> seed =
		spd::makeRef<spdn::plants::Sungrass::Seed>();
	heap->drop(seed);
	checkEq(heap->size(), 1, "the heap starts with one item");

	const spd::Ref<bombs::Bomb> bomb = spd::makeRef<bombs::Bomb>();
	bomb->explode(24);

	check(!level->heaps.containsKey(25),
	      "the heap caught in the blast is destroyed");
	check(heap->isEmpty(), "its non-equipment item is discarded");
}

// ---------------------------------------------------------------------------
// Bundle
// ---------------------------------------------------------------------------

void testBundleRoundTrip() {
	{
		WorldScope world;
		const spd::Ref<bombs::Bomb> bomb = spd::makeRef<bombs::Bomb>();
		bomb->quantity(3);

		spd::Bundle saved;
		bomb->storeInBundle(saved);
		check(!saved.contains("fuse"), "an unlit bomb writes no fuse key");

		const spd::Ref<bombs::Bomb> restored = spd::makeRef<bombs::Bomb>();
		restored->restoreFromBundle(saved);
		checkEq(restored->quantity(), 3, "the Item fields round-trip");
		check(restored->fuse == nullptr, "no fuse is restored");
	}
	{
		WorldScope world;
		const spd::Ref<BombProbe> bomb = spd::makeRef<BombProbe>();
		bomb->quantity(2);
		bomb->fuse = bomb->createFuse();
		bomb->fuse->ignite(*bomb);

		spd::Bundle saved;
		bomb->storeInBundle(saved);
		check(saved.contains("fuse"), "a lit bomb writes the fuse member");
		checkStr(saved.getBundle("fuse").getString("__className"), kFuseName,
		         "the saved fuse is Bomb$Fuse");

		const spd::Ref<bombs::Bomb> restored = spd::makeRef<bombs::Bomb>();
		restored->restoreFromBundle(saved);
		checkEq(restored->quantity(), 2, "the lit bomb keeps its quantity");
		check(restored->fuse != nullptr,
		      "the fuse is restored and rescheduled through the registry");
		checkEq(static_cast<long long>(restored->fuse->cooldown()), 0,
		        "the restored fuse is scheduled at the current time");
	}
}

}  // namespace

int main() {
	testIdentityAndMessages();
	testFieldsAndActions();
	testFuseCountdown();
	testExplodeDamageAndTerrain();
	testHeapItemDestruction();
	testBundleRoundTrip();

	if (g_failures == 0) {
		std::printf("test_bomb: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_bomb: %d of %d checks FAILED\n", g_failures,
	             g_checks);
	return 1;
}
