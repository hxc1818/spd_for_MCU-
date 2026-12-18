// Wave 53 lane A tests: the throw path.
//
// WHAT THIS PINS
//  1. The thrower CellSelector.Listener's prompt (Item.java:723-725 ->
//     Messages.get(Item.class, "prompt")).
//  2. The listener's target rejection (Item.java:717-721): onSelect(null)
//     does nothing -- Java's `if (target != null)` runs before
//     curItem.cast(curUser, target), so it is safe even with no current item.
//  3. A thrown item: onSelect(cell) runs Item::cast -- the item is detached
//     from the hero's backpack, onThrow() drops it on the target heap, and the
//     flight callback spends the hero's turn (Item.java:641-698).
//  4. MissileSprite's flight (MissileSprite.java:78-186): reset() arms the
//     sprite, the PosTweener's start/end are the centre-adjusted source and
//     destination, its interval is distance / SPEED, and completing it kills
//     the sprite and fires the callback.
//
// SEAMS (not exercised here)
//  * Item::doThrow installs the listener on the live GameScene selector.
//    Creating a GameScene needs the whole Game/UI shell, so the headless case
//    is pinned (no scene -> GameScene::selectCell is a documented no-op) and
//    the listener itself is driven directly through a test subclass, the
//    Java-test idiom for Item's protected statics.
//  * With no hero sprite Item::cast runs the flight callback inline (the
//    CursedWand::FX convention), which is exactly the game state pinned in
//    test 3; test 4 drives the real MissileSprite flight separately.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit on failure.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Crossbow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/Dart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MissileSprite.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/tweeners/PosTweener.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"
#include "hal_stub.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace noosa = spd::game::com::watabou::noosa;
namespace scenes = spdn::scenes;
namespace sprites = actors::sprites;
namespace tweeners = noosa::tweeners;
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

void checkStr(const std::string& got, const char* want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Test doubles.
// ---------------------------------------------------------------------------

// Exposes Item's protected thrower listener (Java's `protected static
// CellSelector.Listener thrower`) and the curUser/curItem statics.
class ThrowProbeItem : public items::Item {
public:
	static spd::Ref<scenes::CellSelector::Listener> throwerListener() {
		return thrower;
	}
	static void clearCurrent() {
		curUser = nullptr;
		curItem = nullptr;
	}
};

// Records the cell onThrow() resolved so the flight callback is observable,
// then runs the real drop.
class RecordingThrowItem : public items::Item {
public:
	int32_t thrownAt = -1;

	void onThrow(int32_t cell) override {
		thrownAt = cell;
		Item::onThrow(cell);
	}
};

class CountingCallback : public utils::Callback {
public:
	int calls = 0;

	void call() override { ++calls; }
};

// ---------------------------------------------------------------------------
// World fixtures (same shape as test_wave52_cast_proc.cpp).
// ---------------------------------------------------------------------------

class Wave53TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave53.TestLevel";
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

// Dungeon::heroChar() needs an explicit provider once a Hero object exists.
actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// A blank world around each case: fresh scheduler, level, hero and quickslot.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<heroes::Hero> oldHero;
	int32_t oldDepth;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level),
	      oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::depth = 1;
		spdn::Dungeon::quickslot.reset();
		scenes::GameScene::scene = nullptr;
		ThrowProbeItem::clearCurrent();
		utils::Random::resetGenerators();
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::depth = oldDepth;
		spdn::Dungeon::quickslot.reset();
		scenes::GameScene::scene = nullptr;
		ThrowProbeItem::clearCurrent();
		utils::Random::resetGenerators();
	}
};

spd::Ref<Wave53TestLevel> installLevel() {
	const spd::Ref<Wave53TestLevel> level = spd::makeRef<Wave53TestLevel>();
	level->open(8, 8);
	spdn::Dungeon::level = level;
	return level;
}

spd::Ref<heroes::Hero> makeHero() {
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->pos = 27;
	hero->HP = 40;
	hero->HT = 40;
	spdn::Dungeon::hero = hero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	return hero;
}

// ---------------------------------------------------------------------------
// 1. The thrower listener's prompt.
// ---------------------------------------------------------------------------
void testThrowerPrompt() {
	checkStr(ThrowProbeItem::throwerListener()->prompt(),
	         "Choose direction of throw",
	         "the thrower prompts with Messages.get(Item.class, \"prompt\")");
}

// ---------------------------------------------------------------------------
// 2. Target rejection: onSelect(null) never casts.
// ---------------------------------------------------------------------------
void testTargetRejection() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = makeHero();
	const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
	hero->belongings.backpack.items.add(item);

	const spd::Ref<scenes::CellSelector::Listener> thrower =
	    ThrowProbeItem::throwerListener();

	// No current item: Java's `if (target != null)` rejects null before the
	// curItem dereference, so this must not touch the null statics.
	ThrowProbeItem::clearCurrent();
	thrower->onSelect(std::nullopt);

	// With a current item, a null target still leaves it untouched.
	item->setCurrent(hero.get());
	const float cooldownBefore = hero->cooldown();
	thrower->onSelect(std::nullopt);

	check(hero->belongings.backpack.items.contains(item),
	      "a null target leaves the item in the backpack");
	check(spdn::Dungeon::level->heaps.get(28) == nullptr,
	      "a null target drops nothing");
	checkNear(hero->cooldown(), cooldownBefore,
	          "a null target spends no time");
}

// ---------------------------------------------------------------------------
// 3. A selected target: cast -> detach, onThrow at the cell, turn spent.
// ---------------------------------------------------------------------------
void testThrowerCasts() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = makeHero();
	const spd::Ref<RecordingThrowItem> item =
	    spd::makeRef<RecordingThrowItem>();
	hero->belongings.backpack.items.add(item);
	item->setCurrent(hero.get());

	const float cooldownBefore = hero->cooldown();
	const int samplesBefore = hal_stub_sample_count();

	ThrowProbeItem::throwerListener()->onSelect(28);

	check(!hero->belongings.backpack.items.contains(item),
	      "the throw callback detaches the item from the backpack");
	const spd::Ref<items::Heap> heap = spdn::Dungeon::level->heaps.get(28);
	check(heap != nullptr, "the thrown item lands on the target cell");
	if (heap != nullptr) {
		checkEq(heap->items.size(), 1, "the target heap holds one item");
		check(heap->peek() == item, "the target heap holds the thrown item");
	}
	checkEq(item->thrownAt, 28, "onThrow runs at the collision cell");
	checkNear(hero->cooldown(), cooldownBefore + 1.0f,
	          "the callback spends one throw of time");
	check(!hero->ready_, "the callback leaves the hero not ready");
	checkEq(hal_stub_sample_count() - samplesBefore, 1,
	        "the throw plays the MISS sample");
}

// ---------------------------------------------------------------------------
// 4. MissileSprite's flight: destination, arc length and callback.
// ---------------------------------------------------------------------------
void testMissileFlight() {
	noosa::Group group;
	sprites::MissileSprite missile;
	missile.parent = &group;

	const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
	const spd::Ref<CountingCallback> callback =
	    spd::makeRef<CountingCallback>();
	const utils::PointF from(10.0f, 20.0f);
	const utils::PointF to(110.0f, 20.0f);

	missile.reset(from, to, item.get(), callback);

	checkEq(group.length, 1, "reset adds one PosTweener to the parent");
	const spd::Ref<noosa::Gizmo> member = group.get(0);
	auto* const tweener = static_cast<tweeners::PosTweener*>(member.get());
	check(tweener->listener ==
	          static_cast<tweeners::Tweener::Listener*>(&missile),
	      "the tweener reports completion to the missile");

	// setup() re-centres both points on the missile's centre.
	const float halfW = missile.widthScaled() / 2.0f;
	const float halfH = missile.heightScaled() / 2.0f;
	checkNear(tweener->start.x, from.x - halfW, "the source is centre-adjusted");
	checkNear(tweener->start.y, from.y - halfH, "the source is centre-adjusted");
	checkNear(tweener->end.x, to.x - halfW,
	          "the destination is centre-adjusted x");
	checkNear(tweener->end.y, to.y - halfH,
	          "the destination is centre-adjusted y");
	checkNear(tweener->interval, 100.0f / 240.0f,
	          "the flight time is the arc length over SPEED");
	checkNear(missile.speed.x, 240.0f, "the speed vector is SPEED along +x");
	checkNear(missile.speed.y, 0.0f, "the speed vector has no y component");
	checkEq(callback->calls, 0, "the callback waits for arrival");

	// Complete the tweener: Tweener::update applies progress 1, then calls
	// MissileSprite::onComplete -> kill() + callback.call().
	tweener->stop(true);
	tweener->update();

	checkEq(callback->calls, 1, "arrival fires the callback");
	check(!missile.alive, "arrival kills the missile sprite");
	checkNear(missile.x, to.x - halfW, "the missile lands on the destination");
	checkNear(missile.y, to.y - halfH, "the missile lands on the destination");
}

// ---------------------------------------------------------------------------
// 5. MissileSprite dart speed: a Crossbow in either hand triples it.
// ---------------------------------------------------------------------------
void testMissileDartSpeed() {
	WorldScope world;
	const spd::Ref<heroes::Hero> hero = makeHero();
	const spd::Ref<items::weapon::missiles::darts::Dart> dart =
	    spd::makeRef<items::weapon::missiles::darts::Dart>();

	noosa::Group group;
	sprites::MissileSprite missile;
	missile.parent = &group;
	const spd::Ref<CountingCallback> callback =
	    spd::makeRef<CountingCallback>();

	missile.reset(utils::PointF(0, 0), utils::PointF(100, 0), dart.get(),
	              callback);
	auto* const plain = static_cast<tweeners::PosTweener*>(group.get(0).get());
	checkNear(plain->interval, 100.0f / 240.0f,
	          "a dart without a crossbow flies at SPEED");

	hero->belongings.weapon_ =
	    spd::makeRef<items::weapon::melee::Crossbow>();
	missile.reset(utils::PointF(0, 0), utils::PointF(100, 0), dart.get(),
	              callback);
	auto* const crossbow =
	    static_cast<tweeners::PosTweener*>(group.get(1).get());
	checkNear(crossbow->interval, 100.0f / 720.0f,
	          "an equipped crossbow triples the dart's speed");

	hero->belongings.weapon_ = nullptr;
	hero->belongings.secondWep_ =
	    spd::makeRef<items::weapon::melee::Crossbow>();
	missile.reset(utils::PointF(0, 0), utils::PointF(100, 0), dart.get(),
	              callback);
	auto* const second =
	    static_cast<tweeners::PosTweener*>(group.get(2).get());
	checkNear(second->interval, 100.0f / 720.0f,
	          "a crossbow in the second slot triples it too");
}

// ---------------------------------------------------------------------------
// 6. doThrow headless: no GameScene selector, so selectCell is a no-op.
// ---------------------------------------------------------------------------
void testDoThrowHeadless() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = makeHero();
	const spd::Ref<items::Item> item = spd::makeRef<items::Item>();

	item->doThrow(hero.get());

	check(scenes::GameScene::scene == nullptr,
	      "headless doThrow installs nothing: there is no scene");
	check(scenes::GameScene::cellSelector() == nullptr,
	      "headless doThrow finds no cell selector");
}

}  // namespace

int main() {
	testThrowerPrompt();
	testTargetRejection();
	testThrowerCasts();
	testMissileFlight();
	testMissileDartSpeed();
	testDoThrowHeadless();

	if (g_failures == 0) {
		std::printf("test_wave53_throw: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave53_throw: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
