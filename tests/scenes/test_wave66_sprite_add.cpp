// Wave 66 lane B: GameScene::addSprite( Mob ) and Item::detachAll().
//
// WHAT THIS PINS
//  1. addSprite() on a live scene gives the mob its sprite: the sprite joins
//     the mobs group, Char::sprite and CharSprite::ch are linked both ways,
//     the scene tracks it (mobSpriteCount()/charSprite()), it is placed on
//     the mob's cell (CharSprite::place via link), its visibility follows
//     Dungeon.level.heroFOV, and adding the same mob twice is a no-op
//     (Java's addMobSprite guard).
//  2. The addSprite pin survives GameScene::update()'s sprite reconcile while
//     the mob is absent from level.mobs but alive (a downed, life-linked
//     Ghoul); an ordinary departed mob is still dropped, and the pin clears
//     once the ghoul is back on the level.
//  3. Item::detach() for a single stackable food (the HornOfPlenty
//     onSelectFood path): the quickslot placeholder pass runs, detachAll()
//     removes the item from the backpack and returns the same object.
//  4. detachAll() recurses into a nested Bag when the item is not a direct
//     child of the container it is asked about.
//  5. detach() on a stack splits one item off (quantity 2 -> 1 + 1) and
//     leaves the original stack in the bag.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.
// The addSprite-without-a-scene NPE is a fatal path pinned by
// tests/mobs/test_ghoul.cpp.

#include <cstddef>
#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Ghoul.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Blandfruit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace hero_ns = actors::hero;
namespace mobs = actors::mobs;
namespace sprites = actors::sprites;
namespace items = game::items;
namespace bags = items::bags;
namespace food = items::food;
namespace levels = game::levels;
namespace scenes = game::scenes;
namespace noosa = spd::game::com::watabou::noosa;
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

// Blank world: no actors, no level, no hero, no scene, default RNG.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	scenes::GameScene::scene = nullptr;
	scenes::GameScene::updateItemDisplays = false;
	utils::Random::resetGenerators();
}

// The smallest concrete Level (Level is abstract in Java too).
class TestLevel : public levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.testwave66.TestLevel";
	}
};

// A fully open w x h floor installed as Dungeon.level.
spd::Ref<TestLevel> openLevel(int w, int h) {
	const auto level = spd::makeRef<TestLevel>();
	level->setSize(w, h);
	level->map.assign(static_cast<size_t>(w * h), levels::Terrain::EMPTY);
	level->buildFlagMaps();
	game::Dungeon::level = level;
	return level;
}

// Dungeon.hero as a Char (the provider seam update()/link() ask for).
actors::Char* heroAsChar() {
	return game::Dungeon::hero.get();
}

// update()'s guard needs a hero; 0 HP keeps it from running the actor pump
// (the same trick tests/scenes/test_wave42_scene_sprites.cpp uses).
void installIdleHero() {
	game::Dungeon::hero = spd::makeRef<hero_ns::Hero>();
	game::Dungeon::hero->pos = 1;
	game::Dungeon::hero->HP = 0;
	game::Dungeon::setHeroCharProvider(&heroAsChar);
}

// ---------------------------------------------------------------------------
// 1. addSprite adds, links, tracks and positions the mob's sprite
// ---------------------------------------------------------------------------

void testAddSprite() {
	resetWorld();
	const auto level = openLevel(9, 9);

	const auto scene = spd::makeRef<scenes::GameScene>();
	scene->mobs = spd::makeRef<noosa::Group>();
	scenes::GameScene::scene = scene.get();

	const auto ghoul = spd::makeRef<mobs::Ghoul>();
	ghoul->pos = 40;
	level->mobs.add(ghoul);
	level->heroFOV[40] = 1;

	scenes::GameScene::addSprite(ghoul);

	checkEq(scene->mobSpriteCount(), 1, "addSprite tracks one mob sprite");
	sprites::CharSprite* const sprite = scene->charSprite(ghoul.get());
	check(sprite != nullptr, "addSprite records the mob's sprite");
	check(static_cast<actors::Char&>(*ghoul).sprite == sprite,
	      "Char::sprite is the linked sprite");
	check(sprite != nullptr && sprite->ch == ghoul.get(),
	      "CharSprite::ch points back at the mob");
	checkEq(scene->mobs->length, 1, "the sprite joins the mobs group");
	check(scene->mobs->get(0).get() == sprite,
	      "the mobs group holds the linked sprite");
	check(sprite != nullptr && sprite->visible,
	      "a mob in the hero FOV gets a visible sprite");

	if (sprite != nullptr) {
		// link() -> place( pos ): the sprite sits on the mob's cell, i.e. at
		// the same world point worldToCamera computes for that cell. Cell 40
		// on a 9-wide level is not the origin.
		const utils::PointF placed = sprite->worldToCamera(40);
		check(sprite->x == placed.x && sprite->y == placed.y,
		      "addSprite positions the sprite on the mob's cell");
		check(sprite->x > 0.0f && sprite->y > 0.0f,
		      "the positioned sprite is not at the origin");
	}

	// Java's addMobSprite returns early for a mob that is already tracked.
	scenes::GameScene::addSprite(ghoul);
	checkEq(scene->mobSpriteCount(), 1, "a second addSprite is a no-op");
	checkEq(scene->mobs->length, 1, "no duplicate sprite joins the group");

	// A mob outside the hero FOV gets a hidden sprite (Java :1079).
	const auto hidden = spd::makeRef<mobs::Ghoul>();
	hidden->pos = 41;
	level->mobs.add(hidden);
	scenes::GameScene::addSprite(hidden);
	sprites::CharSprite* const hiddenSprite = scene->charSprite(hidden.get());
	check(hiddenSprite != nullptr && !hiddenSprite->visible,
	      "a mob outside the hero FOV gets a hidden sprite");
	checkEq(scene->mobSpriteCount(), 2, "both mobs are tracked");

	scenes::GameScene::scene = nullptr;
	static_cast<actors::Char&>(*ghoul).sprite = nullptr;
	static_cast<actors::Char&>(*hidden).sprite = nullptr;
}

// ---------------------------------------------------------------------------
// 2. The addSprite pin survives the per-frame reconcile
// ---------------------------------------------------------------------------

void testAddSpriteSurvivesSync() {
	resetWorld();
	const auto level = openLevel(9, 9);
	const auto scene = spd::makeRef<scenes::GameScene>();
	scene->mobs = spd::makeRef<noosa::Group>();
	scenes::GameScene::scene = scene.get();
	installIdleHero();

	// This scene was never create()'d, so its spriteLevel_ baseline is null and
	// the first reconcile would take the level-change branch (clear everything)
	// before the pin is ever consulted. One empty sync establishes the baseline
	// exactly as create() does in a real scene.
	scene->update();

	// A downed Ghoul left level.mobs (Ghoul::die) but beingLifeLinked keeps
	// it alive; GhoulLifeLink::fx added its crumpled sprite through addSprite.
	const auto downed = spd::makeRef<mobs::Ghoul>();
	downed->pos = 40;
	downed->beingLifeLinked = true;
	scenes::GameScene::addSprite(downed);
	checkEq(scene->mobSpriteCount(), 1, "the downed ghoul's sprite is tracked");

	scene->update();
	check(scene->charSprite(downed.get()) != nullptr,
	      "a life-linked ghoul's addSprite survives a sync");
	check(static_cast<actors::Char&>(*downed).sprite != nullptr,
	      "its Char::sprite back-reference survives a sync");
	checkEq(scene->mobSpriteCount(), 1, "the pinned entry is still tracked");

	// Control: an ordinary level mob that leaves still loses its sprite.
	const auto normal = spd::makeRef<mobs::Ghoul>();
	normal->pos = 41;
	level->mobs.add(normal);
	scene->update();  // sync gives it an unpinned sprite
	check(scene->charSprite(normal.get()) != nullptr,
	      "a level mob gets a sprite from the sync");
	level->mobs.remove(normal);
	scene->update();
	check(scene->charSprite(normal.get()) == nullptr,
	      "a departed mob without the pin is dropped");
	checkEq(scene->mobSpriteCount(), 1, "only the pinned ghoul remains");

	// Revival puts the ghoul back on the level: the pin is cleared, normal
	// tracking resumes, and a later departure drops the sprite.
	level->mobs.add(downed);
	scene->update();
	checkEq(scene->mobSpriteCount(), 1, "the revived ghoul keeps its sprite");
	level->mobs.remove(downed);
	scene->update();
	check(scene->charSprite(downed.get()) == nullptr,
	      "after revival the pin is cleared, so a later departure drops it");
	checkEq(scene->mobSpriteCount(), 0, "no tracked sprites remain");

	scenes::GameScene::scene = nullptr;
}

// ---------------------------------------------------------------------------
// 3. detach() of a single stackable food (the horn path)
// ---------------------------------------------------------------------------

void testDetachSingleItem() {
	resetWorld();
	const auto backpack = spd::makeRef<bags::Bag>();
	const auto fruit = spd::makeRef<food::Blandfruit>();
	backpack->items.add(fruit);

	// Java: item.detach( hero.belongings.backpack ) in
	// HornOfPlenty.onSelectFood(). Quantity 1 + stackable runs the quickslot
	// placeholder pass and then detachAll().
	const spd::Ref<items::Item> detached = fruit->detach(backpack.get());
	check(detached.get() == fruit.get(),
	      "a single stackable food detaches itself");
	check(!backpack->items.contains(fruit),
	      "detachAll removes it from the bag");
	check(scenes::GameScene::updateItemDisplays,
	      "detachAll updates the item displays");
}

// ---------------------------------------------------------------------------
// 4. detachAll() finds the item inside a nested bag
// ---------------------------------------------------------------------------

void testDetachAllNestedBag() {
	resetWorld();
	const auto backpack = spd::makeRef<bags::Bag>();
	const auto pouch = spd::makeRef<bags::Bag>();
	const auto fruit = spd::makeRef<food::Blandfruit>();
	pouch->items.add(fruit);
	backpack->items.add(pouch);

	check(backpack->contains(fruit.get()),
	      "the food is inside the nested bag");

	const spd::Ref<items::Item> detached =
		fruit->detachAll(backpack.get());
	check(detached.get() == fruit.get(),
	      "detachAll recurses into the nested bag");
	check(!pouch->items.contains(fruit), "the nested bag lost the item");
	check(backpack->items.contains(pouch), "the nested bag itself stays");
}

// ---------------------------------------------------------------------------
// 5. detach() splits a stack
// ---------------------------------------------------------------------------

void testDetachSplitsStack() {
	resetWorld();
	const auto backpack = spd::makeRef<bags::Bag>();
	const auto fruit = spd::makeRef<food::Blandfruit>();
	fruit->quantity(2);
	backpack->items.add(fruit);

	const spd::Ref<items::Item> one = fruit->detach(backpack.get());
	check(one != nullptr && one.get() != fruit.get(),
	      "detach splits one item off a stack");
	checkEq(one != nullptr ? one->quantity() : -1, 1,
	        "the split item has quantity 1");
	checkEq(fruit->quantity(), 1, "the stack keeps the remaining item");
	check(backpack->items.contains(fruit),
	      "the original stack stays in the bag");
}

}  // namespace

int main() {
	testAddSprite();
	testAddSpriteSurvivesSync();
	testDetachSingleItem();
	testDetachAllNestedBag();
	testDetachSplitsStack();

	if (g_failures == 0) {
		std::printf("test_wave66_sprite_add: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave66_sprite_add: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
