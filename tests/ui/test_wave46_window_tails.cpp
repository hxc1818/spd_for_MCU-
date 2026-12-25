// Wave 46 lane D: window/UI tails.
//
// WHAT THIS PINS
//  1. The HUD tag strip: Tag::SIZE geometry, right-edge placement, the loot
//     tag stacking above the attack tag, and the flipTags(true) mirroring.
//  2. The right-click examine menu: the heap cell's title and option labels,
//     and that picking "Examine" opens WndInfoItem with a live hero; the
//     Item::info() custom-note prefix is pinned separately.
//  3. One catalog grid entry: WndJournal::catalogItemIdx round-trips and the
//     lore catalog tab builds clickable GridItems.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/AttackIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/LootIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RightClickMenu.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollingGridPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Tag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDSettings;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Actor;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::Rat;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::Gold;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::Heap;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::journal::Notes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::messages::Messages;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::RightClickMenu;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::ScrollingGridPane;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Tag;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndJournal;
using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Group;
using spd::game::com::watabou::noosa::ui::Component;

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
	if (std::fabs(got - want) > 0.01f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// Dungeon.hero as a Char: Actor::init() (GameScene::create seeds the scheduler)
// adds the hero and Mob::onAdd() asks for it through Dungeon::heroChar().
Char* heroAsChar() {
	return Dungeon::hero.get();
}

// The smallest concrete Level (Level is abstract), like test_game_scene.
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
	std::printf("wave46_window_tails: all %d checks passed\n", g_checks);
	return 0;
}

// Step markers: a crash with no assertion line still names the last step in
// the CI log (the earlier waves' convention).
void step(const char* what) {
	std::printf("[wave46d] %s\n", what);
	std::fflush(stdout);
}

// Group::erase keeps a null hole (Group.h) and add()/addToFront() reuses the
// first hole, so a group's `length` does not grow when a gizmo is added after
// one was erased (the fade-in Fader is erased during the warm-up frames).
// Counting live members is the composition-preserving check.
int liveMemberCount(const Group& group) {
	int count = 0;
	for (int i = 0; i < group.length; ++i) {
		if (group.get(i) != nullptr) ++count;
	}
	return count;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// A 10x10 level with a hero at (5,4) = cell 45, observed like
	// Dungeon::switchLevel would before the GameScene boots.
	auto level = spd::makeRef<TestLevel>();
	level->setSize(10, 10);
	for (int y = 0; y < 10; ++y) {
		for (int x = 0; x < 10; ++x) {
			const bool border = x == 0 || y == 0 || x == 9 || y == 9;
			level->map[static_cast<std::size_t>(y * 10 + x)] =
			    border ? Terrain::WALL : Terrain::EMPTY;
		}
	}
	level->buildFlagMaps();

	Dungeon::level = level;
	Dungeon::hero = spd::makeRef<Hero>();
	Dungeon::hero->pos = 4 * 10 + 5;
	Dungeon::setHeroCharProvider(&heroAsChar);
	Dungeon::depth = 1;
	// Dungeon::init resets the journal notes at the start of a run; Item::info
	// reads them for custom notes, so the headless run does the same.
	Notes::reset();
	Dungeon::observe();

	Game game(&GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	// Render past the 0.25 s fade-in.
	for (int frame = 0; frame < 40; ++frame) {
		game.render();
	}

	GameScene* const active = GameScene::scene;
	check(active != nullptr, "the GameScene is active");
	if (active == nullptr) {
		game.destroy();
		Dungeon::hero = nullptr;
		Dungeon::setHeroCharProvider(nullptr);
		Dungeon::level = nullptr;
		return finish();
	}

	// ---------------------------------------------------- 1: the tag strip
	step("tag strip: accessors");
	check(active->attackTag() != nullptr, "the attack tag exists");
	check(active->lootTag() != nullptr, "the loot tag exists");

	// Spawn an adjacent enemy so AttackIndicator activates with a real target.
	auto rat = spd::makeRef<Rat>();
	rat->pos = Dungeon::hero->pos - 1;
	level->mobs.add(rat);
	Actor::add(rat);
	Dungeon::observe();
	Dungeon::hero->checkVisibleMobs();
	spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::
	    AttackIndicator::updateState();
	GameScene::updateTags = true;
	game.render();

	const int tagSize = Tag::SIZE;
	const float uiWidth = PixelScene::uiCamera != nullptr
	                          ? static_cast<float>(PixelScene::uiCamera->width)
	                          : 480.0f;
	auto* const attack = active->attackTag();
	checkEq(static_cast<int>(attack->width()), tagSize, "attack tag width");
	checkEq(static_cast<int>(attack->height()), tagSize, "attack tag height");
	// Tags default to the right edge (SPDSettings::flipTags() is false).
	checkNear(attack->right(), uiWidth, "attack tag on the right edge");

	// A heap under the hero makes the loot tag visible; Java stacks it above
	// the attack tag (attack, loot, action, resume).
	step("tag strip: loot tag with a heap under the hero");
	spd::Ref<Heap> heap = spd::makeRef<Heap>();
	heap->items.add(spd::makeRef<Gold>());
	Dungeon::hero->ready_ = true;
	level->heaps.put(Dungeon::hero->pos, heap);
	game.render();

	auto* const loot = active->lootTag();
	check(loot->visible, "the loot tag is visible over a heap");
	checkNear(loot->bottom(), attack->top(), "the loot tag stacks above attack");
	checkNear(loot->left(), attack->left(), "the tags share the same edge");

	// flipTags(true) mirrors the strip to the left edge.
	step("tag strip: flipTags");
	SPDSettings::flipTags(true);
	GameScene::updateTags = true;
	Dungeon::hero->ready_ = true;
	game.render();
	checkNear(attack->left(), 0.0f, "the flipped attack tag is on the left edge");
	checkNear(loot->left(), 0.0f, "the flipped loot tag is on the left edge");
	checkNear(attack->right(), static_cast<float>(tagSize),
	          "the flipped tag keeps its width");
	SPDSettings::flipTags(false);
	GameScene::updateTags = true;
	game.render();

	// ------------------------------------------- 2: the examine menu
	// A visited cell with one seen heap. Cell 46 = (6,4).
	step("examine menu: right-click a heap cell");
	const int heapCell = Dungeon::hero->pos + 1;
	level->visited[static_cast<std::size_t>(heapCell)] = true;
	spd::Ref<Heap> seenHeap = spd::makeRef<Heap>();
	seenHeap->seen = true;
	seenHeap->pos = heapCell;
	seenHeap->items.add(spd::makeRef<Gold>());
	level->heaps.put(heapCell, seenHeap);

	const int liveBeforeMenu = liveMemberCount(*active);
	Dungeon::hero->ready_ = true;
	if (auto selector = GameScene::cellSelector()) {
		selector->enabled = true;
		selector->select(heapCell, PointerEvent::RIGHT);
	}
	checkEq(liveMemberCount(*active), liveBeforeMenu + 1,
	        "the right click adds one context menu");

	// addToFront reuses the trailing hole the fade-in Fader left (or appends),
	// so the menu is the top member either way.
	const auto topMember = active->get(active->length - 1);
	check(topMember != nullptr, "the context menu is the top member");
	auto* const menu = static_cast<RightClickMenu*>(topMember.get());
	check(menu->title() ==
	          Messages::titleCase(seenHeap->title()).str(),
	      "the menu title is the title-cased heap title");
	const std::vector<std::string>& options = menu->optionLabels();
	checkEq(static_cast<int>(options.size()), 2,
	        "a single heap offers two options");
	if (options.size() == 2) {
		check(options[0] == "_Pick Up_", "the first option is Pick Up");
		check(options[1] == "_Examine_", "the second option is Examine");
	}

	// Picking "Examine" opens the heap's info window (WndInfoItem). With a
	// live hero Item::info() reads the journal's custom notes; Notes was
	// reset above exactly like Dungeon::init does.
	step("examine menu: select Examine");
	const int liveBeforeExamine = liveMemberCount(*active);
	menu->onSelect(1);
	step("examine menu: info window added");
	checkEq(liveMemberCount(*active), liveBeforeExamine + 1,
	        "Examine opens one window");
	check(GameScene::showingWindow(), "the examine window is shown");

	// ------------------------------- 2b: Item::info() custom-note path
	step("item info: custom notes");
	{
		const spd::Ref<Gold> noteItem = spd::makeRef<Gold>();
		const spd::Ref<Notes::CustomRecord> note =
		    spd::makeRef<Notes::CustomRecord>(spd::String("My_Note"),
		                                     spd::String("note body"));
		Notes::add(note);
		noteItem->customNoteID = note->ID;

		// Java swaps '_' for the low macron so the note title does not
		// toggle the text block's highlighting.
		const spd::String macronTitle = spd::String("My_Note").replace(
		    '_', static_cast<spd::jchar>(0x2CD));
		check(noteItem->info().contains(macronTitle),
		      "a specific item's custom note prefixes info()");
		check(noteItem->info().endsWith(noteItem->desc()),
		      "info() keeps the description after the note");

		const spd::Class* const goldClass =
		    spd::findClass(noteItem->javaClassName());
		check(goldClass != nullptr, "Gold is in the class registry");
		if (goldClass != nullptr) {
			Notes::add(spd::makeRef<Notes::CustomRecord>(
			    goldClass, spd::String("Gold note"),
			    spd::String("type body")));
			noteItem->customNoteID = -1;
			check(noteItem->info().contains(spd::String("Gold note")),
			      "a class-wide custom note prefixes info()");
		}
	}

	// -------------------------------------- 3: one catalog grid entry
	step("catalog: tab construction");
	checkEq(WndJournal::catalogItemIdx(), 0,
	        "the catalog starts on the equipment tab");
	WndJournal::catalogItemIdx(3);
	checkEq(WndJournal::catalogItemIdx(), 3, "catalogItemIdx round-trips");

	// JournalScene hosts its tab on a camera-carrying group; the GameScene
	// root has no camera of its own, so a host group stands in for it.
	const spd::Ref<Group> journalHost = spd::makeRef<Group>();
	journalHost->camera_ = PixelScene::uiCamera.get();
	active->add(journalHost);

	const spd::Ref<Component> tab = WndJournal::createSceneTab(
	    *journalHost, 1, 0.0f, 0.0f, 200.0f, 150.0f);
	check(tab != nullptr, "the catalog tab is constructed");
	checkEq(tab->length, 5, "the catalog tab is 4 buttons + the grid");
	if (tab->length == 5) {
		const auto grid =
		    std::static_pointer_cast<ScrollingGridPane>(tab->get(4));
		const spd::Ref<Component> content = grid->content();
		ScrollingGridPane::GridItem* firstEntry = nullptr;
		int entryCount = 0;
		for (int i = 0; i < content->length; ++i) {
			// GridItems are laid out at ITEM_SIZE (17); headers span the
			// pane width. No RTTI: the size is the by-construction marker.
			auto* const child = static_cast<Component*>(content->get(i).get());
			if (child->width() == 17.0f) {
				++entryCount;
				if (firstEntry == nullptr) {
					firstEntry = static_cast<ScrollingGridPane::GridItem*>(
					    child);
				}
			}
		}
		check(entryCount > 0, "the lore catalog draws grid entries");

		if (firstEntry != nullptr) {
			step("catalog: click one grid entry");
			const int liveBeforeClick = liveMemberCount(*active);
			firstEntry->onClick(firstEntry->left() + 8.5f,
			                    firstEntry->top() + 8.5f);
			checkEq(liveMemberCount(*active), liveBeforeClick + 1,
			        "a catalog entry opens its journal item window");
		}
	}
	WndJournal::catalogItemIdx(0);

	// ------------------------------------------------------- cleanup
	step("cleanup: destroy");
	game.destroy();
	check(GameScene::scene == nullptr, "destroy() clears GameScene::scene");

	SPDSettings::flipTags(false);
	GameScene::updateTags = false;
	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::level = nullptr;

	return finish();
}
