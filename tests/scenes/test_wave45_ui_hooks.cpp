// Wave 45 lane B -- UI scene hooks and bag/belongings wiring.
//
// WHAT THIS PINS
//  1. Belongings::getBags(): the backpack first, then every Bag the
//     belongings iterator reaches (nested bags flattened, lost inventory
//     ignored -- Java's "ignores lost inventory debuff").
//  2. KeyBindings::getKeyName() over the HAL action codes.
//  3. BuffIcon's small/large atlas lookup (buffs.png vs large_buffs.png):
//     the same icon id frames 7x7 vs 16x16 cells.
//  4. GameScene selector state: selectCell() installs the listener, syncs the
//     enabled flag and records the prompt; cancelCellSelector() cancels it
//     once; cancel() clears a rest/action before falling through to the
//     selector.
//  5. GameScene inventory hook: interface size 2 creates the InventoryPane,
//     toggleInvPane() flips its visibility (and the remembered invVisible),
//     centerNextWndOnInvPane()/nextWndOffset() record the next window offset
//     that show() applies, and update() clears it.
//  6. GameScene::examineCell(): unseen/null cells are ignored, an empty seen
//     cell opens WndInfoCell (which needs a live DungeonTerrainTilemap), the
//     hero cell opens WndHero, and a cell with two objects opens the
//     multi-object WndOptions.
//  7. GameScene installs the DungeonTerrainTilemap instance behind the static
//     tile() lookup and clears it on destroy.

#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/ScrollHolder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/VelvetPouch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTerrainTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventoryPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Toolbar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/utils/Point.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDAction;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDSettings;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::Gold;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::Heap;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::bags::Bag;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::bags::ScrollHolder;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::bags::VelvetPouch;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::CellSelector;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::DungeonTerrainTilemap;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::BuffIcon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::BuffIndicator;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::InventoryPane;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Toolbar;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Window;
using spd::game::com::watabou::input::KeyBindings;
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

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkStr(const std::string& got, const std::string& want,
              const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want.c_str());
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got > want ? got - want : want - got;
	if (diff > 0.0001f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

Char* heroAsChar() {
	return Dungeon::hero.get();
}

// The smallest concrete Level (Level is abstract).
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevel";
	}
};

// A CellSelector.Listener that records what the selector does to it.
class ProbeListener : public CellSelector::Listener {
public:
	explicit ProbeListener(std::string promptText)
	    : promptText(std::move(promptText)) {}

	void onSelect(std::optional<int32_t> cell) override {
		lastCell = cell;
		++selects;
	}

	std::string prompt() override { return promptText; }

	std::optional<int32_t> lastCell;
	int selects = 0;
	std::string promptText;
};

// Closes the topmost Window of the scene through its own onBackPressed(),
// without depending on key-listener ordering.
void closeTopWindow(GameScene* scene) {
	if (scene == nullptr) return;
	for (int i = scene->length - 1; i >= 0; --i) {
		spd::game::com::watabou::noosa::Gizmo* const g =
		    scene->get(i).get();
		if (g != nullptr && Window::isWindow(g)) {
			static_cast<Window*>(g)->onBackPressed();
			return;
		}
	}
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave45_ui_hooks: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// --------------------------------------------- 1: Belongings::getBags
	{
		Dungeon::hero = spd::makeRef<Hero>();
		Dungeon::hero->pos = 4 * 10 + 5;

		auto pouch = spd::makeRef<VelvetPouch>();
		auto holder = spd::makeRef<ScrollHolder>();
		auto nestedHolder = spd::makeRef<ScrollHolder>();
		// The backpack owns the pouch and the holder; the pouch owns a
		// nested holder. The bag iterator descends into a bag right after
		// yielding it, so the walk order is backpack, pouch, nested holder,
		// holder.
		Dungeon::hero->belongings.backpack.items.add(pouch);
		Dungeon::hero->belongings.backpack.items.add(holder);
		pouch->items.add(nestedHolder);

		std::vector<Bag*> bags = Dungeon::hero->belongings.getBags();
		checkEq(static_cast<int>(bags.size()), 4,
		        "getBags() returns backpack + two bags + nested bag");
		check(bags[0] == &Dungeon::hero->belongings.backpack,
		      "getBags() starts with the backpack");
		check(bags[1] == pouch.get(), "getBags() second is the pouch");
		check(bags[2] == nestedHolder.get(),
		      "getBags() third is the pouch's nested bag");
		check(bags[3] == holder.get(), "getBags() fourth is the holder");

		// Java: "ignores lost inventory debuff".
		Dungeon::hero->belongings.lostInventory(true);
		checkEq(static_cast<int>(Dungeon::hero->belongings.getBags().size()),
		        4, "getBags() ignores the lost-inventory filter");
		Dungeon::hero->belongings.lostInventory(false);

		// A second call walks again and returns the same order.
		const std::vector<Bag*> again = Dungeon::hero->belongings.getBags();
		check(again.size() == bags.size() && again[1] == bags[1],
		      "getBags() is repeatable");
	}

	// ------------------------------------------- 2: KeyBindings::getKeyName
	{
		checkStr(KeyBindings::getKeyName(HAL_ACT_NONE), "None",
		         "getKeyName(NONE)");
		checkStr(KeyBindings::getKeyName(HAL_ACT_N), "W",
		         "getKeyName(N) is the default move key");
		checkStr(KeyBindings::getKeyName(HAL_ACT_BACK), "Esc",
		         "getKeyName(BACK)");
		checkStr(KeyBindings::getKeyName(HAL_ACT_QUICKSLOT_3), "3",
		         "getKeyName(QUICKSLOT_3)");
		checkStr(KeyBindings::getKeyName(9999), "None",
		         "getKeyName(unknown) is None");

		// The game action -> HAL action -> display name bridge used by the
		// toolbar tooltips.
		checkStr(KeyBindings::getKeyName(
		             SPDAction::halActionFor(SPDAction::INVENTORY())),
		         "I", "INVENTORY displays as the I key");
		checkStr(
		    KeyBindings::getKeyName(SPDAction::halActionFor(SPDAction::BACK())),
		    "Esc", "BACK displays as Esc");
	}

	// ------------------------------------ 3: BuffIcon small/large lookup
	{
		// HUNGER is icon id 5: column 5 of the atlas grid.
		BuffIcon small(BuffIndicator::HUNGER, false);
		BuffIcon large(BuffIndicator::HUNGER, true);

		check(!small.large(), "small BuffIcon reports small");
		check(large.large(), "large BuffIcon reports large");

		checkNear(small.width, 7.0f, "small buff icon is a 7x7 cell");
		checkNear(small.height, 7.0f, "small buff icon height");
		checkNear(large.width, 16.0f, "large buff icon is a 16x16 cell");
		checkNear(large.height, 16.0f, "large buff icon height");

		// buffs.png is 128x64: icon 5 is column 5 -> left = 5*7/128.
		checkNear(small.frame().left, 35.0f / 128.0f,
		          "small frame column from the small atlas");
		// large_buffs.png is 256x128: icon 5 -> left = 5*16/256.
		checkNear(large.frame().left, 80.0f / 256.0f,
		          "large frame column from the large atlas");

		// Different ids pick different cells.
		BuffIcon large2(BuffIndicator::LEVITATION, true);
		check(large2.frame().left != large.frame().left,
		      "large frames follow the buff icon id");
	}

	// ------------------------------------------------ the live GameScene
	const int savedInterfaceSize = SPDSettings::interfaceSize();
	SPDSettings::interfaceSize(2);  // full UI: inventory pane exists

	auto level = spd::makeRef<TestLevel>();
	level->setSize(10, 10);
	for (int y = 0; y < 10; ++y) {
		for (int x = 0; x < 10; ++x) {
			const bool border = x == 0 || y == 0 || x == 9 || y == 9;
			level->map[static_cast<size_t>(y * 10 + x)] =
			    border ? Terrain::WALL : Terrain::EMPTY;
		}
	}
	level->map[static_cast<size_t>(1 * 10 + 1)] = Terrain::ENTRANCE;
	level->map[static_cast<size_t>(8 * 10 + 8)] = Terrain::EXIT;
	level->buildFlagMaps();

	Dungeon::level = level;
	Dungeon::setHeroCharProvider(&heroAsChar);
	Dungeon::depth = 1;
	Dungeon::observe();

	Game game(&GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);

	// Render past the fade-in.
	for (int frame = 0; frame < 40; ++frame) {
		game.render();
	}

	check(GameScene::scene != nullptr, "GameScene is live");
	check(PixelScene::inGameScene, "GameScene is the in-game scene");

	// WndInfoCell's tile image reads the static terrain instance; Java's
	// GameScene always has one, so the port's scene must install it too.
	check(DungeonTerrainTilemap::instance != nullptr,
	      "the scene backs the terrain tile lookup");

	GameScene* const active = GameScene::scene;
	if (active == nullptr) {
		Dungeon::hero = nullptr;
		Dungeon::setHeroCharProvider(nullptr);
		Dungeon::level = nullptr;
		return finish();
	}

	Dungeon::hero->ready_ = true;

	// -------------------------------------- 4: selector state transitions
	{
		const spd::Ref<CellSelector> selector = GameScene::cellSelector();
		check(selector != nullptr, "the scene owns a cell selector");
		checkStr(GameScene::cellSelectorPrompt().str(), "",
		         "the default listener has an empty prompt");

		auto probe = spd::makeRef<ProbeListener>("Pick a cell");
		GameScene::selectCell(probe);
		check(selector->listener == probe,
		      "selectCell() installs the listener");
		check(selector->enabled,
		      "selectCell() enables the selector from hero.ready");
		checkStr(GameScene::cellSelectorPrompt().str(), "Pick a cell",
		         "selectCell() records the listener prompt");

		check(GameScene::cancelCellSelector(),
		      "cancelCellSelector() cancels a custom listener");
		// Java quirk: CellSelector.cancel() signals the listener, then
		// GameScene.ready() -> selectCell(default) signals it once more
		// before replacing it.
		checkEq(probe->selects, 2, "the listener got both cancel callbacks");
		check(!probe->lastCell.has_value(), "the cancel callback got null");
		check(selector->listener != probe,
		      "cancel restored the default listener");
		check(!GameScene::cancelCellSelector(),
		      "cancelling with the default listener reports false");

		// cancel() prefers a resting/acting hero over the selector.
		GameScene::selectCell(probe);
		Dungeon::hero->resting = true;
		check(GameScene::cancel(), "cancel() clears a resting hero");
		check(!Dungeon::hero->resting, "cancel() cleared resting");
		checkEq(probe->selects, 2,
		        "the selector was not cancelled while resting");
		check(selector->listener == probe,
		      "the custom listener survives the rest cancel");

		check(GameScene::cancel(),
		      "a second cancel() cancels the selector");
		checkEq(probe->selects, 4,
		        "the selector cancel signalled the listener twice more");
		check(selector->listener != probe,
		      "the selector is back to the default listener");
	}

	// ----------------------------------------- 5: inventory pane hooks
	{
		InventoryPane* const pane = active->inventoryPane();
		check(pane != nullptr,
		      "interface size 2 creates the InventoryPane");
		check(GameScene::invVisible, "the inventory starts visible");

		GameScene::toggleInvPane();
		check(!GameScene::invVisible, "toggleInvPane() hides it");
		check(pane != nullptr && !pane->visible,
		      "the hidden pane is not visible");
		check(pane != nullptr && !pane->active,
		      "the hidden pane is not active");

		GameScene::toggleInvPane();
		check(GameScene::invVisible, "toggleInvPane() shows it again");
		check(pane != nullptr && pane->visible,
		      "the shown pane is visible");
		check(pane != nullptr && pane->active,
		      "the shown pane is active");

		// centerNextWndOnInvPane records the pane-centre minus camera-centre
		// offset; the pane sits at (480-187, 320-82) -> centre (386, 279).
		GameScene::lastOffset.reset();
		GameScene::centerNextWndOnInvPane();
		check(GameScene::lastOffset.has_value(),
		      "centerNextWndOnInvPane() records an offset");
		if (GameScene::lastOffset.has_value()) {
			checkEq(GameScene::lastOffset->x, 146,
			        "centred window offset x");
			checkEq(GameScene::lastOffset->y, 119,
			        "centred window offset y");
		}

		// show() applies the recorded offset to the next window.
		GameScene::nextWndOffset(
		    spd::game::com::watabou::utils::Point(10, 5));
		auto wnd = spd::makeRef<
		    spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Window>(
		    80, 50);
		GameScene::show(wnd);
		check(wnd->getOffset().x == 10 && wnd->getOffset().y == 5,
		      "show() applies the recorded window offset");
		wnd->hide();

		// update() clears lastOffset at the start of every frame (Java :852).
		GameScene::nextWndOffset(
		    spd::game::com::watabou::utils::Point(3, 4));
		check(GameScene::lastOffset.has_value(),
		      "nextWndOffset() records while the scene is live");
		game.render();
		check(!GameScene::lastOffset.has_value(),
		      "update() clears lastOffset");
	}

	// ------------------------------------------- 5b: toolbar is functional
	{
		check(Toolbar::SWAP_INSTANCE != nullptr,
		      "the toolbar created its quickslot swap tool");
		Toolbar::updateLayout();
		Toolbar::updateSwapVisuals();
		check(true, "toolbar layout/swap visuals run without a crash");
	}

	// ----------------------------------------------- 6: examineCell flow
	{
		Dungeon::level->visited[15] = 1;

		GameScene::examineCell(15);
		check(GameScene::showingWindow(),
		      "an empty seen cell opens WndInfoCell");
		closeTopWindow(active);
		check(!GameScene::showingWindow(), "back closes the info window");

		GameScene::examineCell(std::nullopt);
		check(!GameScene::showingWindow(), "a null cell examines nothing");

		Dungeon::level->visited[99] = 0;
		Dungeon::level->mapped[99] = 0;
		GameScene::examineCell(99);
		check(!GameScene::showingWindow(),
		      "an unseen cell examines nothing");

		// Java's `cell > length()` would index past visited[]; the port treats
		// length() itself as out of range.
		GameScene::examineCell(Dungeon::level->length());
		check(!GameScene::showingWindow(),
		      "a cell equal to length() is out of range");

		// The hero cell has exactly one object -> WndHero.
		GameScene::examineCell(Dungeon::hero->pos);
		check(GameScene::showingWindow(),
		      "the hero cell opens WndHero");
		closeTopWindow(active);
		check(!GameScene::showingWindow(), "back closes WndHero");

		// A heap on the hero cell makes two objects -> the WndOptions chooser.
		// An empty heap is not a normal game state: Heap::title() throws for
		// it in Java too, so a real item has to be inside before examining.
		auto heap = spd::makeRef<Heap>();
		heap->pos = Dungeon::hero->pos;
		heap->seen = true;
		heap->items.add(spd::makeRef<Gold>(10));
		Dungeon::level->heaps.put(Dungeon::hero->pos, heap);
		GameScene::examineCell(Dungeon::hero->pos);
		check(GameScene::showingWindow(),
		      "two objects open the multi-object chooser");
		closeTopWindow(active);
		check(!GameScene::showingWindow(), "back closes the chooser");
	}

	game.destroy();
	check(GameScene::scene == nullptr, "destroy() clears GameScene::scene");
	check(DungeonTerrainTilemap::instance == nullptr,
	      "destroy() clears the terrain tilemap instance");

	// The pane's static lastBag is an aliasing Ref that would keep the hero
	// alive past Dungeon::hero = nullptr.
	InventoryPane::lastBag = nullptr;
	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::level = nullptr;
	GameScene::invVisible = true;
	SPDSettings::interfaceSize(savedInterfaceSize);

	return finish();
}
