// Wave 54 lane A tests: pickup / throw / drop execution.
//
// WHAT THIS PINS
//  1. Item::doPickUp(Hero,int) on an equipable weapon: the item is collected
//     into the hero's backpack, a zero-quantity quickslot placeholder of the
//     same class is replaced by the real item, the ITEM sample plays and the
//     hero spends pickupDelay() (EquipableItem's guide-page hint is a no-op
//     with no GameScene).
//  2. Item::doPickUp(Hero): the final one-argument form delegates to the
//     two-argument form with hero.pos.
//  3. A potion throw: a must-throw potion's doThrow goes straight to
//     Item::doThrow, and a potion driven through Item's thrower listener is
//     detached from the backpack and shattered at the selected cell.
//  4. MissileWeapon::doThrow with a stack (quantity > 1): the break-upgraded
//     confirmation is skipped, the stack stays in the inventory and nothing is
//     dropped without a target selection.
//  5. Item::doDrop: the item leaves the backpack and the quickslot, lands in
//     the level heap at the hero's cell and spends TIME_TO_DROP.
//  6. The Item::execute DROP/THROW gates: only an item the hero carries (or
//     has equipped) is acted on; THROW reaches doThrow, which headless has no
//     selector and therefore drops nothing.
//
// SEAMS (not exercised here)
//  * GameScene.pickUp (the toolbar's flying-item animation) is ported and
//    covered by tests/scenes/test_wave55_pickup_anim.cpp; this suite pins only
//    the headless Item::doPickUp path.
//  * The WndOptions confirmation branches (a known beneficial potion, an
//    upgraded missile at low durability) need a live window to accept; the
//    headless core only pins that they are not taken on these inputs.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/Dart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/Random.h"
#include "hal_stub.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace potions = items::potions;
namespace scenes = spdn::scenes;
namespace utils = spd::game::com::watabou::utils;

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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	if ((diff < 0 ? -diff : diff) > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Test doubles.
// ---------------------------------------------------------------------------

// Exposes Item's protected thrower listener and curUser/curItem statics
// (Java's protected statics; the Java-test idiom is a subclass).
class ThrowerProbe : public items::Item {
public:
	static spd::Ref<scenes::CellSelector::Listener> listener() {
		return thrower;
	}
	static void clearCurrent() {
		curUser = nullptr;
		curItem = nullptr;
	}
};

// Records the cell Item::doPickUp(Hero) resolved from hero.pos.
class PosRecordingItem : public items::Item {
public:
	using Item::doPickUp;  // the one-argument overload stays visible

	int32_t lastPos = -1;

	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override {
		lastPos = pos;
		return Item::doPickUp(hero, pos);
	}
};

// A potion with no side effects: anonymous skips onThrow's Catalog/Talent
// tail, and shatter() only records. The real Potion::onThrow (terrain branch,
// pressCell) still runs.
class RecordingPotion : public potions::Potion {
public:
	int32_t shatteredAt = -1;

	RecordingPotion() {
		anonymous = true;
	}

	void shatter(int32_t cell) override {
		shatteredAt = cell;
	}
};

// ---------------------------------------------------------------------------
// World fixtures (same shape as the other item suites).
// ---------------------------------------------------------------------------

class Wave54TestLevel final : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave54TestLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}

	void open(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) {
			tile = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}
};

actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// A blank world around each case: fresh scheduler, level, hero, quickslot and
// the item thrower's statics.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<heroes::Hero> oldHero;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level), oldHero(spdn::Dungeon::hero) {
		actors::Actor::clear();
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::quickslot.reset();
		scenes::GameScene::scene = nullptr;
		ThrowerProbe::clearCurrent();
		utils::Random::resetGenerators();
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::quickslot.reset();
		scenes::GameScene::scene = nullptr;
		ThrowerProbe::clearCurrent();
		utils::Random::resetGenerators();
	}
};

spd::Ref<Wave54TestLevel> installLevel() {
	const spd::Ref<Wave54TestLevel> level = spd::makeRef<Wave54TestLevel>();
	level->open(9, 9);
	spdn::Dungeon::level = level;
	return level;
}

spd::Ref<heroes::Hero> installHero(int32_t cell) {
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->pos = cell;
	hero->HP = hero->HT;
	spdn::Dungeon::hero = hero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	return hero;
}

// ---------------------------------------------------------------------------
// 1-2. Pickup
// ---------------------------------------------------------------------------

void testWeaponPickup() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = installHero(4 + 4 * 9);

	const spd::Ref<items::weapon::melee::Dagger> dagger =
		spd::makeRef<items::weapon::melee::Dagger>();

	// A used-up stack's placeholder sits in quickslot 2: a zero-quantity copy
	// of the same class (QuickSlot::isPlaceholder).
	const spd::Ref<items::weapon::melee::Dagger> placeholder =
		spd::makeRef<items::weapon::melee::Dagger>();
	placeholder->quantity(0);
	spdn::Dungeon::quickslot.setSlot(2, placeholder);
	check(spdn::Dungeon::quickslot.isPlaceholder(2),
	      "the quickslot starts with a placeholder");

	const float cooldownBefore = hero->cooldown();
	const int samplesBefore = hal_stub_sample_count();

	check(dagger->doPickUp(hero.get(), hero->pos),
	      "the weapon is picked up");

	check(hero->belongings.backpack.contains(dagger.get()),
	      "the weapon is collected into the backpack");
	check(spdn::Dungeon::quickslot.getItem(2).get() == dagger.get(),
	      "the quickslot placeholder is replaced by the real weapon");
	check(!spdn::Dungeon::quickslot.isPlaceholder(2),
	      "the quickslot no longer holds a placeholder");
	checkEq(hal_stub_sample_count() - samplesBefore, 1,
	        "pickup plays the ITEM sample");
	checkNear(hero->cooldown(), cooldownBefore + items::Item::TIME_TO_PICK_UP,
	          "pickup spends pickupDelay()");
	check(!hero->ready_, "pickup leaves the hero busy");
}

// The heap side of a pickup: Hero::actPickUp calls doPickUp() and, only on
// success, Heap::pickUp(). The heap is left in place until then.
void testHeapPickupFlow() {
	WorldScope world;
	const spd::Ref<Wave54TestLevel> level = installLevel();
	const spd::Ref<heroes::Hero> hero = installHero(40);

	const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
	level->drop(item, hero->pos);
	const spd::Ref<items::Heap> heap = level->heaps.get(hero->pos);
	check(heap != nullptr && heap->peek().get() == item.get(),
	      "the item waits in the heap at the hero's cell");

	check(item->doPickUp(hero.get()), "the heap item is picked up");
	check(level->heaps.get(hero->pos) != nullptr,
	      "doPickUp alone does not remove the heap");
	heap->pickUp();  // what Hero::actPickUp does after a successful pickup
	check(level->heaps.get(hero->pos) == nullptr,
	      "the emptied heap leaves the level");
	check(hero->belongings.backpack.contains(item.get()),
	      "the picked-up item is in the backpack");
}

void testPickupUsesHeroPos() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = installHero(37);
	const spd::Ref<PosRecordingItem> item =
		spd::makeRef<PosRecordingItem>();

	check(item->doPickUp(hero.get()),
	      "the one-argument pickup succeeds");
	checkEq(item->lastPos, hero->pos,
	        "doPickUp(Hero) delegates with hero.pos");
	check(hero->belongings.backpack.contains(item.get()),
	      "the delegated pickup still collects the item");
}

// ---------------------------------------------------------------------------
// 3. Potion throw
// ---------------------------------------------------------------------------

void testPotionDoThrowMustThrow() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = installHero(40);
	const spd::Ref<potions::PotionOfToxicGas> potion =
		spd::makeRef<potions::PotionOfToxicGas>();
	potion->setKnown();
	check(potion->isKnown(), "the toxic gas potion is known");

	// A must-throw potion skips the confirmation window and reaches
	// Item::doThrow, which installs the thrower on the active selector; with
	// no GameScene there is nothing to install, so it is a documented no-op.
	hero->belongings.backpack.items.add(potion);
	potion->doThrow(hero.get());

	check(scenes::GameScene::cellSelector() == nullptr,
	      "headless doThrow finds no cell selector");
	check(hero->belongings.backpack.items.contains(potion),
	      "doThrow alone never detaches the potion");
	check(spdn::Dungeon::level->heaps.get(hero->pos) == nullptr,
	      "doThrow alone drops nothing");
}

void testPotionThrowShatters() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = installHero(40);
	const spd::Ref<RecordingPotion> potion = spd::makeRef<RecordingPotion>();
	hero->belongings.backpack.items.add(potion);
	potion->setCurrent(hero.get());

	const int32_t target = 41;  // adjacent, so Ballistica lands on it
	const float cooldownBefore = hero->cooldown();
	const int samplesBefore = hal_stub_sample_count();

	ThrowerProbe::listener()->onSelect(target);

	checkEq(potion->shatteredAt, target,
	        "the potion shatters at the selected cell");
	check(!hero->belongings.backpack.items.contains(potion),
	      "the thrown potion leaves the backpack");
	checkNear(hero->cooldown(), cooldownBefore + items::Item::TIME_TO_THROW,
	          "the throw callback spends TIME_TO_THROW");
	checkEq(hal_stub_sample_count() - samplesBefore, 1,
	        "the throw plays the MISS sample");
	check(spdn::Dungeon::level->heaps.get(target) == nullptr,
	      "a shattered potion leaves no heap");
}

// ---------------------------------------------------------------------------
// 4. Missile throw with a stack
// ---------------------------------------------------------------------------

void testMissileThrowWithStack() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = installHero(40);

	const spd::Ref<items::weapon::missiles::darts::Dart> stack =
		spd::makeRef<items::weapon::missiles::darts::Dart>();
	stack->quantity(3);
	hero->belongings.backpack.items.add(stack);
	stack->doThrow(hero.get());

	check(stack->parent == nullptr, "doThrow resets the parent stack");
	checkEq(stack->quantity(), 3, "a stack throw keeps the stack intact");
	check(hero->belongings.backpack.items.contains(stack),
	      "a stack throw waits for a target selection");
	check(spdn::Dungeon::level->heaps.get(hero->pos) == nullptr,
	      "a stack throw drops nothing by itself");

	// A single missile at level 0 with no enchant also fails the
	// break-upgraded condition, so it skips the confirmation too.
	const spd::Ref<items::weapon::missiles::darts::Dart> single =
		spd::makeRef<items::weapon::missiles::darts::Dart>();
	single->quantity(1);
	single->doThrow(hero.get());
	check(single->parent == nullptr, "a single throw resets the parent too");
}

// ---------------------------------------------------------------------------
// 5. Drop back to a heap
// ---------------------------------------------------------------------------

void testDropToHeap() {
	WorldScope world;
	const spd::Ref<Wave54TestLevel> level = installLevel();
	const spd::Ref<heroes::Hero> hero = installHero(40);

	const spd::Ref<items::weapon::melee::Dagger> dagger =
		spd::makeRef<items::weapon::melee::Dagger>();
	hero->belongings.backpack.items.add(dagger);
	spdn::Dungeon::quickslot.setSlot(0, dagger);

	const float cooldownBefore = hero->cooldown();
	dagger->doDrop(hero.get());

	check(!hero->belongings.backpack.contains(dagger.get()),
	      "the dropped item leaves the backpack");
	check(spdn::Dungeon::quickslot.getItem(0) == nullptr,
	      "the dropped item leaves the quickslot");
	const spd::Ref<items::Heap> heap = level->heaps.get(hero->pos);
	check(heap != nullptr, "the dropped item lands in a heap at the hero");
	if (heap != nullptr) {
		check(heap->peek().get() == dagger.get(),
		      "the heap holds the dropped item");
	}
	checkNear(hero->cooldown(), cooldownBefore + items::Item::TIME_TO_DROP,
	          "drop spends TIME_TO_DROP");
}

// ---------------------------------------------------------------------------
// 6. Item::execute's DROP/THROW gates
// ---------------------------------------------------------------------------

void testExecuteGates() {
	WorldScope world;
	const spd::Ref<Wave54TestLevel> level = installLevel();
	const spd::Ref<heroes::Hero> hero = installHero(40);

	// An item the hero neither carries nor has equipped: both actions no-op.
	const spd::Ref<items::Item> loose = spd::makeRef<items::Item>();
	loose->execute(hero.get(), items::Item::AC_DROP);
	check(level->heaps.get(hero->pos) == nullptr,
	      "DROP does nothing for an item the hero does not carry");

	// Carried: DROP runs doDrop and the item becomes a heap.
	const spd::Ref<items::Item> carried = spd::makeRef<items::Item>();
	hero->belongings.backpack.items.add(carried);
	carried->execute(hero.get(), items::Item::AC_DROP);
	check(!hero->belongings.backpack.contains(carried.get()),
	      "DROP detaches the carried item");
	check(level->heaps.get(hero->pos) != nullptr,
	      "DROP leaves the carried item in a heap");

	// THROW reaches doThrow (target selection); headless there is no selector
	// and the item stays in the backpack.
	const spd::Ref<items::Item> thrown = spd::makeRef<items::Item>();
	hero->belongings.backpack.items.add(thrown);
	thrown->execute(hero.get(), items::Item::AC_THROW);
	check(hero->belongings.backpack.contains(thrown.get()),
	      "THROW keeps the item until a cell is selected");
	check(scenes::GameScene::cellSelector() == nullptr,
	      "headless THROW has no selector");
}

}  // namespace

int main() {
	testWeaponPickup();
	testHeapPickupFlow();
	testPickupUsesHeroPos();
	testPotionDoThrowMustThrow();
	testPotionThrowShatters();
	testMissileThrowWithStack();
	testDropToHeap();
	testExecuteGates();

	std::printf("wave54_pickup: %d checks, %d failures\n", g_checks,
	            g_failures);
	return g_failures == 0 ? 0 : 1;
}
