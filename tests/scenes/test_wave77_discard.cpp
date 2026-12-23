// Tests for Wave 77 lane C: GameScene::discard(Heap) and the discarded heap
// sprite.
//
// WHAT THIS PINS
//  1. A heap added while a GameScene is active gets an ItemSprite from the
//     heaps group (GameScene::add -> addHeapSprite).
//  2. GameScene::discard(heap) replaces it with a DiscardedItemSprite that is
//     linked back to the heap and owned by the heaps group, and the old
//     sprite is killed -- Java's addDiscardedSprite (:1064-1069).
//  3. Without an active scene discard() is a no-op, like Java's
//     `if (scene != null)` (:1162-1166).
//
// This is the path PitfallTrap$DelayedPit::act() takes for a heap with a
// sprite (:125-127).
//
// No gtest: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/watabou/noosa/Game.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::Gold;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::Heap;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSprite;
using spd::game::com::watabou::noosa::Game;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

// Dungeon.hero as a Char: Actor::init() (seeded by GameScene::create) adds the
// hero, and Mob::onAdd() asks for the hero through Dungeon::heroChar().
Char* heroAsChar() {
	return Dungeon::hero.get();
}

// The smallest concrete Level: Level is abstract (build/createMobs/
// createItems).
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestLevelWave77Discard";
	}
};

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave77 discard: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	const int kWidth = 10;
	const int kHeroCell = 8 * kWidth + 2;   // (2,8)
	const int kHeapCell = 5 * kWidth + 5;   // (5,5)

	auto level = spd::makeRef<TestLevel>();
	level->setSize(kWidth, kWidth);
	for (int y = 0; y < kWidth; ++y) {
		for (int x = 0; x < kWidth; ++x) {
			const bool border =
			    x == 0 || y == 0 || x == kWidth - 1 || y == kWidth - 1;
			level->map[static_cast<size_t>(y * kWidth + x)] =
			    border ? Terrain::WALL : Terrain::EMPTY;
		}
	}
	level->buildFlagMaps();
	level->cleanWalls();

	Dungeon::level = level;
	Dungeon::hero = spd::makeRef<Hero>();
	Dungeon::hero->pos = kHeroCell;
	Dungeon::setHeroCharProvider(&heroAsChar);
	Dungeon::depth = 1;
	Dungeon::observe();

	Game game(&GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	for (int frame = 0; frame < 40; ++frame) {
		game.render();
	}

	check(GameScene::scene != nullptr, "the GameScene boots");
	if (GameScene::scene == nullptr) {
		game.destroy();
		Dungeon::hero = nullptr;
		Dungeon::setHeroCharProvider(nullptr);
		Dungeon::level = nullptr;
		return finish();
	}
	GameScene* const active = GameScene::scene;

	// --------------------------------------- 1: a heap gets its ItemSprite
	const spd::Ref<Heap> heap = spd::makeRef<Heap>();
	heap->pos = kHeapCell;
	heap->drop(spd::makeRef<Gold>());
	GameScene::add(heap);
	check(heap->sprite != nullptr, "add(Heap) links an ItemSprite");
	ItemSprite* const oldSprite = heap->sprite;
	check(oldSprite != nullptr &&
	          oldSprite->parent == active->heaps.get(),
	      "the heap sprite is owned by the heaps group");
	if (oldSprite == nullptr) {
		game.destroy();
		Dungeon::hero = nullptr;
		Dungeon::setHeroCharProvider(nullptr);
		Dungeon::level = nullptr;
		return finish();
	}

	// -------------------------------- 2: discard() swaps in a discarded one
	// Java (PitfallTrap.java:125-127): heap.sprite.kill(); GameScene.discard(
	// heap); heap.sprite.drop();
	heap->sprite->kill();
	GameScene::discard(heap);
	check(heap->sprite != nullptr, "discard leaves the heap with a sprite");
	check(heap->sprite != oldSprite, "discard replaces the heap's sprite");
	check(heap->sprite != nullptr && heap->sprite->heap == heap.get(),
	      "the discarded sprite links back to the heap");
	check(heap->sprite != nullptr &&
	          heap->sprite->parent == active->heaps.get(),
	      "the discarded sprite joins the heaps group");
	check(!oldSprite->exists, "the old heap sprite is killed");

	// ------------------------------- 3: no scene -> discard is a no-op
	game.destroy();
	check(GameScene::scene == nullptr, "destroy() clears GameScene::scene");

	const spd::Ref<Heap> orphan = spd::makeRef<Heap>();
	GameScene::discard(orphan);
	check(orphan->sprite == nullptr,
	      "discard without a scene does nothing (Java's null guard)");

	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::level = nullptr;

	return finish();
}
