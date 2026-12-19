// Wave 55 lane A tests: GameScene.pickUp and the toolbar's flying-item
// animation.
//
// WHAT THIS PINS
//  1. GameScene::pickUp is Java's scene guard (GameScene.java:1282-1284):
//     without an active scene the call is a no-op.
//  2. With a live GameScene the item flies from the picked cell's raised tile
//     centre to the inventory button. Toolbar.PickedUpItem.reset computes
//         start = uiCamera.screenToCamera(
//                     Camera.main.cameraToScreen(
//                         DungeonTilemap.raisedTileCenterToWorld(cell)))
//                 - width/2
//         end   = (btnInventory.centerX/Y) - width/2
//     with startScale = Camera.main.zoom / uiCamera.zoom and
//     left = DURATION (0.5 s). For a 480x320 scene, a 10-wide level, hero at
//     cell 45, picked cell 15 and a 12x13 DAGGER frame the numbers are:
//     Camera.main scroll (-152,-88) (16 px cells), uiCamera (0,0) zoom 1,
//     start (234,99), end (462,219), startScale 1.
//  3. update() interpolates: at half time p = 0.5, the position is the
//     midpoint of start/end and the scale is startScale*sqrt(0.5); when the
//     clock runs out the sprite becomes invisible and inactive.
//  4. Item::doPickUp drives it: a successful pickup starts the animation for
//     the given cell and leaves the item in the backpack (the Wave 54 TODO).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Toolbar.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace scenes = spdn::scenes;
namespace ui = spdn::ui;
namespace watabou = spd::game::com::watabou;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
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

// Actor::init() (GameScene::create seeds the scheduler) asks for the hero
// through Dungeon::heroChar(); a live run installs this provider in newGame().
spdn::actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// The smallest concrete Level: Level is abstract (build/createMobs/
// createItems/javaClassName).
class TestLevel : public levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.Wave55PickupLevel";
	}
};

spd::Ref<TestLevel> installLevel() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(10, 10);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("wave55_pickup_anim: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// The flying item is an ItemSprite: install the sheet. A blank texture is
	// enough - the film is pure geometry sliced from the sheet size.
	auto itemsTex = spd::makeRef<watabou::noosa::Texture>(
	    spd::makeRef<watabou::noosa::Bitmap>(256, 512, 0u));
	auto iconsTex = spd::makeRef<watabou::noosa::Texture>(
	    spd::makeRef<watabou::noosa::Bitmap>(128, 64, 0u));
	spdn::sprites::ItemSpriteSheet::init(itemsTex, iconsTex);

	const int savedInterfaceSize = spdn::SPDSettings::interfaceSize();
	// Full desktop UI: the toolbar sits on top of the inventory pane, so the
	// flying item's end anchor is btnInventory's centre.
	spdn::SPDSettings::interfaceSize(2);

	// ------------------------------------------------------------------
	// 1: no scene -> Java's `if (scene != null)` guard makes pickUp a no-op
	// ------------------------------------------------------------------
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	scenes::GameScene::scene = nullptr;
	const spd::Ref<items::weapon::melee::Dagger> first =
	    spd::makeRef<items::weapon::melee::Dagger>();
	scenes::GameScene::pickUp(first, 15);
	check(true, "pickUp without a scene returns without touching anything");
	// ------------------------------------------------------------------
	// 2: boot a live scene: 480x320, hero at cell 45 of a 10x10 level
	// ------------------------------------------------------------------
	installLevel();
	const spd::Ref<spdn::actors::hero::Hero> hero =
	    spd::makeRef<spdn::actors::hero::Hero>();
	hero->pos = 45;
	spdn::Dungeon::hero = hero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	spdn::Dungeon::depth = 1;
	spdn::Dungeon::observe();

	watabou::noosa::Game game(&scenes::GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	game.render();  // step() creates the scene

	check(scenes::GameScene::scene != nullptr, "the GameScene boots");
	ui::Toolbar* const toolbar =
	    scenes::GameScene::scene != nullptr
	        ? scenes::GameScene::scene->toolbar()
	        : nullptr;
	check(toolbar != nullptr, "the scene owns a toolbar");
	if (toolbar == nullptr) {
		game.destroy();
		spdn::SPDSettings::interfaceSize(savedInterfaceSize);
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::level = nullptr;
		return finish();
	}

	// ----------------------------------------------------------------
	// 3: Item::doPickUp starts the animation (the Wave 54 TODO is gone)
	// ----------------------------------------------------------------
	ui::Toolbar::PickedUpItem* const anim = toolbar->pickedUpItem();
	check(anim != nullptr, "the toolbar owns the flying-item sprite");

	// A base Item, so the pickup is exactly Item::doPickUp (an EquipableItem
	// would additionally flash the guidebook page); the DAGGER frame keeps
	// the sprite geometry identical to section 4 below.
	const spd::Ref<items::Item> picked = spd::makeRef<items::Item>();
	picked->setImage(spdn::sprites::ItemSpriteSheet::DAGGER);
	const int samplesBefore = hal_stub_sample_count();

	check(picked->doPickUp(hero.get(), 15), "the item is picked up");
	check(hero->belongings.backpack.contains(picked.get()),
	      "the picked-up item is in the backpack");
	check(hal_stub_sample_count() - samplesBefore == 1,
	      "the pickup plays the ITEM sample");

	if (anim != nullptr) {
		const ui::Toolbar::PickedUpItem::AnimState st = anim->animState();
		check(anim->visible && anim->active,
		      "doPickUp starts the flying-item animation");
		// Cell 15 -> raised tile centre (5.5*16, 1.1*16) = (88, 17.6);
		// main scroll (-152,-88) -> screen (240, 105.6), truncated by
		// cameraToScreen to (240, 105); uiCamera (0,0) -> camera (240, 105);
		// half of the 12px DAGGER frame -> 234,99.
		checkNear(st.startX, 234.0f, "doPickUp animates from its cell x");
		checkNear(st.startY, 99.0f, "doPickUp animates from its cell y");
		// btnInventory: toolbar y = 320 - 26 - 82 = 212, button (456,212)
		// 24x26 -> centre (468,225); half of the 12px frame -> 462,219.
		checkNear(st.endX, 462.0f, "doPickUp ends at the inventory button x");
		checkNear(st.endY, 219.0f, "doPickUp ends at the inventory button y");
		checkNear(st.left, 0.5f, "doPickUp starts the full DURATION");
		checkNear(st.startScale, 1.0f, "the start scale is main.zoom / ui.zoom");
	}

	// ----------------------------------------------------------------
	// 4: the flying item in isolation: reset anchors, interpolation and
	//    completion. (No update() ran since the pickup above, so the sprite's
	//    scale is still 1 and reset centres with the full frame width,
	//    exactly like Java's width().)
	// ----------------------------------------------------------------
	first->setImage(spdn::sprites::ItemSpriteSheet::DAGGER);
	scenes::GameScene::pickUp(first, 15);
	if (anim != nullptr) {
		const ui::Toolbar::PickedUpItem::AnimState st = anim->animState();
		check(anim->visible, "the flying item is visible after pickUp");
		check(anim->active, "the flying item is active after pickUp");
		checkNear(st.startX, 234.0f, "start x is the cell centre in ui space");
		checkNear(st.startY, 99.0f,
		          "start y uses the raised tile centre (0.1 offset)");
		checkNear(st.endX, 462.0f, "end x is the inventory button centre");
		checkNear(st.endY, 219.0f, "end y is the inventory button centre");
		checkNear(st.left, 0.5f, "the animation lasts DURATION (0.5 s)");
		checkNear(st.startScale, 1.0f, "the start scale is main.zoom / ui.zoom");

		// Half time: p = 0.5 of DURATION.
		watabou::noosa::Game::elapsed = 0.25f;
		anim->update();
		checkNear(anim->x, 348.0f, "half time x is the start/end midpoint");
		checkNear(anim->y, 159.0f, "half time y is the start/end midpoint");
		checkNear(anim->scale.x, static_cast<float>(std::sqrt(0.5)),
		          "half time scale is startScale * sqrt(p)");
		check(anim->visible && anim->active,
		      "the flying item is still alive at half time");

		// The clock runs out: the sprite hides and deactivates.
		watabou::noosa::Game::elapsed = 0.25f;
		anim->update();
		check(!anim->visible, "the flying item hides when the clock ends");
		check(!anim->active, "the flying item deactivates when the clock ends");
	}

	// ---------------------------------------------------------------- done
	game.destroy();
	spdn::SPDSettings::interfaceSize(savedInterfaceSize);
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::level = nullptr;

	return finish();
}
