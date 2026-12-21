// Wave 70 lane C: three frontend seams.
//
// WHAT THIS PINS
//  1. TerrainFeaturesTilemap::growPlant runs Java's ScaleTweener grow
//     animation (:185-202) when the tilemap has a parent: the image starts at
//     scale 0 with origin (8,12) and the cell's world point, scales up with the
//     tweener and is killed when the tween completes, and only then does the
//     map cell get its new visual. With no parent (Java would NPE at
//     parent.add) the documented guard applies the map update directly.
//  2. GameScene::updateAvatar is a no-op with no active scene
//     (GameScene.java:1356-1358) -- HeroDisguise::fx now calls it.
//  3. The bestiary mob pieces: a mob instantiates through the registry, its
//     CharSprite is an Image (idle() frame copied by Image's copy
//     constructor), and the Ward tier upgrades of WndJournal's catalog branch
//     (:897-906) raise tier/HT exactly like Java.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfWarding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Earthroot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/TerrainFeaturesTilemap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/tweeners/ScaleTweener.h"
#include "game/com/watabou/utils/PointF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::Mob;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::wands::
    WandOfWarding;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::plants::Earthroot;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    CharSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::
    DungeonTilemap;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::
    TerrainFeaturesTilemap;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Group;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::tweeners::ScaleTweener;
using spd::game::com::watabou::utils::PointF;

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

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got > want ? got - want : want - got;
	if (diff > 1e-5f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// The smallest concrete Level: Level is abstract (build/createMobs/
// createItems).
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevel";
	}
};

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave70 frontend: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// ------------------------------------------------- 2: updateAvatar guard
	// No scene has been created: Java's `if (scene != null && status != null)`
	// is false and the call does nothing.
	check(GameScene::scene == nullptr, "no scene is active yet");
	GameScene::updateAvatar();
	check(true, "GameScene::updateAvatar with no scene does not crash");

	// ------------------------------------------------------- the level
	const int kWidth = 8;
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
	Dungeon::level = level;
	Dungeon::depth = 1;

	const int kCell = 3 * kWidth + 4;  // (4,3)
	level->plants.put(kCell, spd::makeRef<Earthroot>());
	const int kPlantVisual = level->plants.get(kCell)->image + 7 * 16;

	// ------------------------------------- 1a: growPlant with no parent
	// Java NPEs at parent.add; the port's documented guard applies the map
	// update directly instead of animating.
	{
		const spd::Ref<TerrainFeaturesTilemap> tilemap =
		    spd::makeRef<TerrainFeaturesTilemap>(&level->plants,
		                                         &level->traps);
		check(tilemap->parent == nullptr, "the bare tilemap has no parent");
		tilemap->growPlant(kCell);
		checkEq(tilemap->visualAt(kCell), kPlantVisual,
		        "no parent: the map cell is updated directly");
	}

	// ------------------------------------- 1b: growPlant with a parent
	{
		const spd::Ref<Group> group = spd::makeRef<Group>();
		const spd::Ref<TerrainFeaturesTilemap> tilemap =
		    spd::makeRef<TerrainFeaturesTilemap>(&level->plants,
		                                         &level->traps);
		group->add(tilemap);
		checkEq(group->length, 1, "the tilemap is the group's only member");

		tilemap->growPlant(kCell);
		checkEq(group->length, 3,
		        "the plant image and its ScaleTweener join the parent");

		// add() appends: [tilemap, plant image, tweener]. The image slot is
		// kept as a Ref because completion erases the group's reference and
		// the tweener releases its capture; the checks below then still read
		// a live object.
		const spd::Ref<spd::game::com::watabou::noosa::Gizmo> plantSlot =
		    group->get(1);
		auto* const plant = static_cast<Image*>(plantSlot.get());
		auto* const tween =
		    static_cast<ScaleTweener*>(group->get(2).get());
		check(plant != nullptr, "slot 1 is the plant image");
		check(tween != nullptr, "slot 2 is a ScaleTweener");
		if (plant == nullptr || tween == nullptr) {
			group->clear();
			Dungeon::level = nullptr;
			return finish();
		}

		// Java: plant.origin.set( 8, 12 ); plant.scale.set( 0 );
		//       plant.point( DungeonTilemap.tileToWorld( pos ) );
		checkNear(plant->origin.x, 8.0f, "the origin x is 8");
		checkNear(plant->origin.y, 12.0f, "the origin y is 12");
		checkNear(plant->scale.x, 0.0f, "the plant starts at scale 0 (x)");
		checkNear(plant->scale.y, 0.0f, "the plant starts at scale 0 (y)");
		const PointF world = DungeonTilemap::tileToWorld(kCell);
		checkNear(plant->x, world.x, "the plant is at the cell's world x");
		checkNear(plant->y, world.y, "the plant is at the cell's world y");

		// Java: new ScaleTweener( plant, new PointF(1, 1), 0.2f ).
		checkNear(tween->interval, 0.2f, "the grow lasts 0.2s");
		checkNear(tween->end.x, 1.0f, "the grow ends at scale 1 (x)");
		checkNear(tween->end.y, 1.0f, "the grow ends at scale 1 (y)");
		check(tween->target == plant, "the tweener targets the plant image");

		// The map cell is still the old visual while the plant grows.
		const float oldElapsed = Game::elapsed;
		Game::elapsed = 0.1f;
		group->update();
		checkNear(plant->scale.x, 0.5f, "halfway through the plant is at 0.5");
		check(plant->exists, "the plant is alive mid-tween");

		group->update();
		check(!plant->exists, "the plant image is killed at completion");
		check(!tween->exists, "the tweener kills itself at completion");
		check(group->get(1) == nullptr,
		      "the killed plant image is erased from the parent");
		checkEq(tilemap->visualAt(kCell), kPlantVisual,
		        "the map cell is updated by the completion callback");
		Game::elapsed = oldElapsed;

		group->clear();
	}

	// ------------------------------------------- 3: the bestiary mob pieces
	{
		// Java: mob = (Mob) Reflection.newInstance(entityCls).
		const spd::Ref<Mob> rat(static_cast<Mob*>(spd::newInstance(
		    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat")));
		check(rat != nullptr, "Rat is in the class registry");
		if (rat != nullptr) {
			// Java: CharSprite sprite = mob.sprite(); sprite.idle();
			//       icon = new Image(sprite);
			const spd::Ref<CharSprite> sprite = rat->newSprite();
			check(sprite != nullptr, "RatSprite is ported");
			if (sprite != nullptr) {
				sprite->idle();
				const spd::Ref<Image> icon = spd::makeRef<Image>(*sprite);
				check(icon->texture == sprite->texture,
				      "the catalog icon copies the sprite texture");
				check(icon->frame().left == sprite->frame().left &&
				          icon->frame().top == sprite->frame().top &&
				          icon->frame().right == sprite->frame().right &&
				          icon->frame().bottom == sprite->frame().bottom,
				      "the catalog icon copies the sprite frame");
				checkNear(icon->width, sprite->width,
				          "the catalog icon keeps the frame width");
				checkNear(icon->height, sprite->height,
				          "the catalog icon keeps the frame height");
			}
		}

		// Java: if (mob instanceof WandOfWarding.Ward) { if (WardSentry)
		//   upgrade(3) x4; else upgrade(0); }
		const spd::Ref<Mob> ward(static_cast<Mob*>(spd::newInstance(
		    "com.shatteredpixel.shatteredpixeldungeon.items.wands."
		    "WandOfWarding$Ward")));
		check(ward != nullptr, "Ward is in the class registry");
		if (ward != nullptr) {
			auto& w = static_cast<WandOfWarding::Ward&>(*ward);
			checkEq(w.tier, 1, "a fresh Ward is tier 1");
			w.upgrade(0);
			checkEq(w.tier, 2,
			        "upgrade(0) raises the tier to 2 (the catalog's one call)");
			w.upgrade(0);
			w.upgrade(0);
			checkEq(w.tier, 4, "three upgrades reach tier 4");
			checkEq(w.HT, 35, "the tier-3 upgrade set HT to 35");
		}

		const spd::Ref<Mob> sentry(static_cast<Mob*>(spd::newInstance(
		    "com.shatteredpixel.shatteredpixeldungeon.items.wands."
		    "WandOfWarding$Ward$WardSentry")));
		check(sentry != nullptr, "WardSentry is in the class registry");
		if (sentry != nullptr) {
			auto& s = static_cast<WandOfWarding::Ward&>(*sentry);
			s.upgrade(3);
			s.upgrade(3);
			s.upgrade(3);
			s.upgrade(3);
			checkEq(s.tier, 5, "four upgrade(3) calls reach tier 5");
			checkEq(s.HT, 54, "tier 4 sets HT to 54");
		}
	}

	Dungeon::level = nullptr;
	return finish();
}
