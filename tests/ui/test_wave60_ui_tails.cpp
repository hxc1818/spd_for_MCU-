// Wave 60 lane B: the remaining UI and scene tails.
//
// WHAT THIS PINS
//  1. TalentButton's METAMORPH_CHOOSE branch: the click opens WndInfoTalent;
//     its prompt button hides WndMetamorphChoose and shows
//     WndMetamorphReplace.
//  2. TalentButton's METAMORPH_REPLACE branch: the click opens WndInfoTalent;
//     its prompt button moves the talent into the replaced slot, records the
//     swap in hero.metamorphedTalents, and hides the replace window.
//  3. PixelScene.saveWindows()/restoreWindows(): a registered window class is
//     saved, rebuilt as a FRESH instance in the next scene of the same kind
//     (the reused instance would have lost its listeners and window camera to
//     the scene teardown), and the scene-kind guard drops a mismatched bundle.
//  4. TitleScene's version label ("v" + Game.version).
//  5. DangerIndicator's onClick camera follow: the owning reference path from
//     Char::sprite through the parent Group (danger click with no visible
//     enemies leaves the camera alone; owningSpriteRef keeps the sprite).
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_wave58_selector_windows.cpp.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMetamorphosis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/DangerIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoTalent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphChoose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphReplace.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/PointF.h"

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace input = spd::game::com::watabou::input;
namespace utils = spd::game::com::watabou::utils;
namespace windows = spdn::windows;
namespace exotic = spdn::items::scrolls::exotic;
namespace hero = spdn::actors::hero;
namespace ui = spdn::ui;

namespace {

int g_failures = 0;
int g_checks = 0;

spdn::scenes::GameScene* g_active = nullptr;
spd::Ref<noosa::Scene> g_switchedScene;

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

void step(const char* what) {
	std::printf("[wave60b] %s\n", what);
	std::fflush(stdout);
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave60 ui tails: all %d checks passed\n", g_checks);
	return 0;
}

// Dungeon.hero as a Char (the provider Dungeon::newGame installs in a live run).
spdn::actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// The smallest concrete Level (Level is abstract), like test_wave58.
class TestLevel : public spdn::levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevel";
	}
};

// A plain PixelScene used as the post-switch scene for the window bundle.
class WindowTestScene : public spdn::scenes::PixelScene {
public:
	void create() override {
		PixelScene::create();
		inGameScene = true;
		fadeIn();
	}
};

// A restorable window: Java's "public zero-arg constructor" requirement. The
// live counter lets the test see the fresh instance the restore builds.
class TestWindow : public ui::Window {
public:
	TestWindow() : ui::Window(80, 50) { ++liveCount; }
	~TestWindow() override { --liveCount; }

	inline static int liveCount = 0;
};

constexpr const char* TEST_WINDOW_NAME =
    "com.shatteredpixel.shatteredpixeldungeon.windows.TestWindow";

spd::Ref<noosa::Scene> windowSceneFactory() {
	g_switchedScene = spd::makeRef<WindowTestScene>();
	return g_switchedScene;
}

// Exposes the protected onClick of TalentButton.
class ProbeTalentButton : public ui::TalentButton {
public:
	ProbeTalentButton(int tier, hero::Talent talent, int points, Mode mode)
	    : TalentButton(tier, talent, points, mode) {}

	void click() { onClick(); }
};

// Exposes the protected onClick of DangerIndicator.
class ProbeDangerIndicator : public ui::DangerIndicator {
public:
	void click() { onClick(); }
};

void sendPointer(int x, int y, int id, input::PointerEvent::Type type,
                 int button) {
	input::PointerEvent::addPointerEvent(
	    spd::makeRef<input::PointerEvent>(x, y, id, type, button));
}

void clickPointer(int x, int y, int button) {
	sendPointer(x, y, 0, input::PointerEvent::Type::DOWN, button);
	input::PointerEvent::processPointerEvents();
	sendPointer(x, y, 0, input::PointerEvent::Type::UP, button);
	input::PointerEvent::processPointerEvents();
}

int windowCount(noosa::Scene* scene) {
	int count = 0;
	if (scene == nullptr) return 0;
	for (int i = 0; i < scene->length; ++i) {
		const spd::Ref<noosa::Gizmo> member = scene->get(i);
		if (member != nullptr && ui::Window::isWindow(member.get())) {
			++count;
		}
	}
	return count;
}

// The top member: addToFront fills trailing holes, so length-1 may be null.
spd::Ref<noosa::Gizmo> topMember(noosa::Scene* scene) {
	if (scene == nullptr) return nullptr;
	for (int i = scene->length - 1; i >= 0; --i) {
		const spd::Ref<noosa::Gizmo> member = scene->get(i);
		if (member != nullptr) return member;
	}
	return nullptr;
}

// The WndInfoTalent TalentButton::onClick just showed (GameScene::show puts it
// on top; no RTTI, so the downcast is justified by that call sequence).
spd::Ref<windows::WndInfoTalent> topInfoTalent(noosa::Scene* scene) {
	return std::static_pointer_cast<windows::WndInfoTalent>(topMember(scene));
}

// Clicks WndInfoTalent's prompt button. It is the full-width RedButton at the
// bottom of the window: x in [0, width], y in [height-19, height-1].
void clickPromptButton(const spd::Ref<windows::WndInfoTalent>& info) {
	check(info != nullptr, "the info window is on top");
	if (info == nullptr) return;
	noosa::Camera* cam = info->camera();
	check(cam != nullptr, "the info window has its window camera");
	if (cam == nullptr) return;
	const utils::PointF p = cam->worldToScreen(
	    static_cast<float>(info->width()) / 2.0f,
	    static_cast<float>(info->height()) - 10.0f);
	clickPointer(static_cast<int>(p.x), static_cast<int>(p.y),
	             input::PointerEvent::LEFT);
}

// ---------------------------------------------------------------------------
// 1 + 2. The metamorph click branches.
// ---------------------------------------------------------------------------
void testMetamorphClicks() {
	step("metamorph: choose branch opens WndInfoTalent");

	const spd::Ref<exotic::ScrollOfMetamorphosis> scroll =
		spd::makeRef<exotic::ScrollOfMetamorphosis>();
	scroll->setCurrent(spdn::Dungeon::hero.get());

	// The callback hides WndMetamorphChoose through its INSTANCE.
	const spd::Ref<windows::WndMetamorphChoose> choose =
		spd::makeRef<windows::WndMetamorphChoose>();
	spdn::scenes::GameScene::show(choose);
	check(windows::WndMetamorphChoose::INSTANCE == choose.get(),
	      "the choose window is INSTANCE");

	const spd::Ref<ProbeTalentButton> chooseButton =
		spd::makeRef<ProbeTalentButton>(
		    1, hero::Talent::HEARTY_MEAL, 0,
		    ui::TalentButton::Mode::METAMORPH_CHOOSE);
	chooseButton->init();
	chooseButton->click();
	check(spdn::scenes::GameScene::showingWindow(),
	      "the choose click shows a window");

	clickPromptButton(topInfoTalent(g_active));

	check(windows::WndMetamorphChoose::INSTANCE == nullptr,
	      "the choose callback hides WndMetamorphChoose");
	check(windows::WndMetamorphReplace::INSTANCE != nullptr,
	      "the choose callback shows WndMetamorphReplace");

	step("metamorph: replace branch rewrites the hero maps");
	windows::WndMetamorphReplace* const replace =
		windows::WndMetamorphReplace::INSTANCE;
	check(replace != nullptr, "the replace window is INSTANCE");
	if (replace == nullptr) return;

	const int tierIndex = replace->tier - 1;
	const hero::Talent replacing = replace->replacing;
	check(spdn::Dungeon::hero->talents.get(tierIndex).containsKey(replacing),
	      "the replaced talent is in the hero's tier");
	check(!spdn::Dungeon::hero->talents.get(tierIndex).containsKey(
	          hero::Talent::EMPOWERING_MEAL),
	      "the replacement talent is new to that tier");

	const spd::Ref<ProbeTalentButton> replaceButton =
		spd::makeRef<ProbeTalentButton>(
		    replace->tier, hero::Talent::EMPOWERING_MEAL, 0,
		    ui::TalentButton::Mode::METAMORPH_REPLACE);
	replaceButton->init();
	replaceButton->click();
	check(spdn::scenes::GameScene::showingWindow(),
	      "the replace click shows a window");

	clickPromptButton(topInfoTalent(g_active));

	check(windows::WndMetamorphReplace::INSTANCE == nullptr,
	      "the replace callback hides WndMetamorphReplace");
	check(spdn::Dungeon::hero->talents.get(tierIndex).containsKey(
	          hero::Talent::EMPOWERING_MEAL),
	      "the replacement talent is in the tier map");
	check(!spdn::Dungeon::hero->talents.get(tierIndex).containsKey(replacing),
	      "the replaced talent left the tier map");
	check(spdn::Dungeon::hero->metamorphedTalents.containsKey(replacing),
	      "the swap is recorded in metamorphedTalents");
	check(spdn::Dungeon::hero->metamorphedTalents.get(replacing) ==
	          hero::Talent::EMPOWERING_MEAL,
	      "metamorphedTalents maps the old talent to the new one");

	// readAnimation() spends the hero's turn; a later scene test wants a
	// ready hero again.
	spdn::Dungeon::hero->ready_ = true;
}

// ---------------------------------------------------------------------------
// 3. Window save/restore.
// ---------------------------------------------------------------------------
void testWindowSaveRestore(noosa::Game& game) {
	using PixelScene = spdn::scenes::PixelScene;

	step("windows: register the restorable test window");
	PixelScene::clearWindowFactoriesForTest();
	TestWindow::liveCount = 0;
	check(PixelScene::registerWindowType<TestWindow>(TEST_WINDOW_NAME),
	      "the test window registers");
	check(!PixelScene::registerWindowType<TestWindow>(TEST_WINDOW_NAME),
	      "a duplicate registration is refused");
	checkEq(PixelScene::savedWindowCount(), 0, "nothing is saved yet");

	step("windows: saveWindows records the window class");
	checkEq(windowCount(g_active), 0, "no windows are open before the bundle");
	const spd::Ref<ui::Window> savedWindow =
	    PixelScene::makeRestorableWindow(TEST_WINDOW_NAME);
	check(savedWindow != nullptr, "the factory built the window");
	checkEq(TestWindow::liveCount, 1, "one window is alive");
	check(PixelScene::makeRestorableWindow("unregistered.Window") == nullptr,
	      "an unregistered name builds nothing");
	spdn::scenes::GameScene::show(savedWindow);
	checkEq(windowCount(g_active), 1, "the window is on the scene");

	g_active->saveWindows();
	checkEq(PixelScene::savedWindowCount(), 1,
	        "saveWindows saved the window class");
	checkEq(windowCount(g_active), 1,
	        "saveWindows leaves the open window in place (Java does)");

	step("windows: the bundle restores into the next scene");
	PixelScene::switchNoFade(&windowSceneFactory);
	game.render();
	check(g_switchedScene != nullptr, "the new scene was created");
	auto* const nextScene =
	    static_cast<PixelScene*>(noosa::Game::scene());
	check(nextScene != nullptr && nextScene == g_switchedScene.get(),
	      "the switched scene is active");
	if (nextScene == nullptr) return;

	// The old scene's teardown destroyed the original window; the test's Ref
	// only keeps the husk alive.
	checkEq(windowCount(nextScene), 0,
	        "the window is not in the new scene before restore");
	const int liveBefore = TestWindow::liveCount;
	nextScene->restoreWindows();
	checkEq(PixelScene::savedWindowCount(), 0,
	        "restoreWindows clears the bundle");
	checkEq(windowCount(nextScene), 1, "a window came back");
	checkEq(TestWindow::liveCount, liveBefore + 1,
	        "the restore built a FRESH window instance");
	const spd::Ref<noosa::Gizmo> restored = topMember(nextScene);
	check(restored != nullptr && restored != savedWindow,
	      "the restored window is a new object");
	if (restored != nullptr) {
		check(restored->parent == nextScene,
		      "the restored window is parented to the new scene");
	}

	// A second restore must not duplicate it.
	nextScene->restoreWindows();
	checkEq(windowCount(nextScene), 1, "a second restore is a no-op");

	step("windows: the scene-kind guard drops a mismatched bundle");
	nextScene->saveWindows();
	checkEq(PixelScene::savedWindowCount(), 1,
	        "the restored window is saved again");
	nextScene->inGameScene = false;  // no RTTI: the scene-kind token differs
	nextScene->restoreWindows();
	checkEq(windowCount(nextScene), 1,
	        "a different scene kind restores nothing");
	checkEq(PixelScene::savedWindowCount(), 0,
	        "the mismatched bundle is cleared");
	nextScene->inGameScene = true;

	PixelScene::clearWindowFactoriesForTest();
}

// ---------------------------------------------------------------------------
// 4. The TitleScene version label.
// ---------------------------------------------------------------------------
void testTitleVersion(noosa::Game& game) {
	step("title: the version label");
	spdn::scenes::PixelScene::switchNoFade(
	    &spdn::scenes::TitleScene::createScene);
	game.render();

	auto* const title =
	    static_cast<spdn::scenes::TitleScene*>(noosa::Game::scene());
	check(title != nullptr, "the TitleScene is active");
	if (title == nullptr) return;

	check(std::string(spdn::scenes::TitleScene::GAME_VERSION) == "4.0.3",
	      "GAME_VERSION is the release string");
	const spd::Ref<noosa::BitmapText> version = title->versionText();
	check(version != nullptr, "the version label exists");
	if (version != nullptr) {
		check(version->text() == "v4.0.3",
		      "the label is 'v' + the version");
		check(version->x >= 0.0f &&
		          version->x + version->widthScaled() <=
		              static_cast<float>(noosa::Game::width),
		      "the label fits horizontally");
		check(version->y >= 0.0f &&
		          version->y + version->heightScaled() <=
		              static_cast<float>(noosa::Game::height),
		      "the label fits vertically");
	}
}

// ---------------------------------------------------------------------------
// 5. The danger click camera follow.
// ---------------------------------------------------------------------------
void testDangerClick() {
	step("danger: the owning reference path");
	check(ui::DangerIndicator::owningSpriteRef(nullptr) == nullptr,
	      "a null sprite has no owning reference");

	const spd::Ref<noosa::Group> group = spd::makeRef<noosa::Group>();
	const spd::Ref<noosa::ColorBlock> block =
		spd::makeRef<noosa::ColorBlock>(8.0f, 8.0f,
		                               static_cast<int>(0xFFFF00FFu));
	group->add(block);

	const spd::Ref<noosa::Visual> owned =
		ui::DangerIndicator::owningSpriteRef(block.get());
	check(owned == block, "the parent Group's slot is the owning Ref");
	check(owned.use_count() >= 2,
	      "the returned Ref shares ownership with the Group");

	// Dropping the Group slot must not dangle the returned Ref.
	group->erase(block.get());
	check(block->parent == nullptr, "the sprite left the group");
	check(owned != nullptr, "the owning Ref keeps the sprite alive");
	checkEq(static_cast<int>(owned.use_count()), 2,
	        "the test and the owning Ref are the only owners");

	step("danger: the click drives Camera.panFollow");
	noosa::Camera::main->snapTo(0.0f, 0.0f);
	check(noosa::Camera::main->followTarget() == nullptr,
	      "snapTo clears the follow target");
	noosa::Camera::main->panFollow(owned, 5.0f);
	check(noosa::Camera::main->followTarget() == owned.get(),
	      "panFollow follows the owning Ref");
	noosa::Camera::main->snapTo(0.0f, 0.0f);
	check(noosa::Camera::main->followTarget() == nullptr,
	      "the camera releases the target");

	step("danger: a click with no visible enemies leaves the camera alone");
	const spd::Ref<ProbeDangerIndicator> danger =
		spd::makeRef<ProbeDangerIndicator>();
	danger->init();
	checkEq(spdn::Dungeon::hero->visibleEnemies(), 0,
	        "the test hero sees no enemies");
	danger->click();
	check(noosa::Camera::main->followTarget() == nullptr,
	      "no visible enemy means no camera pan");
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	// ItemSprite/IconTitle frames: placeholder sheets of the real dimensions.
	spdn::sprites::ItemSpriteSheet::init(
	    spd::makeRef<noosa::Texture>(spd::makeRef<noosa::Bitmap>(256, 512, 0u)),
	    spd::makeRef<noosa::Texture>(spd::makeRef<noosa::Bitmap>(128, 64, 0u)));

	// A 10x10 level with a hero at (5,4) = cell 45.
	auto level = spd::makeRef<TestLevel>();
	level->setSize(10, 10);
	for (int y = 0; y < 10; ++y) {
		for (int x = 0; x < 10; ++x) {
			const bool border = x == 0 || y == 0 || x == 9 || y == 9;
			level->map[static_cast<std::size_t>(y * 10 + x)] =
				border ? spdn::levels::Terrain::WALL
				       : spdn::levels::Terrain::EMPTY;
		}
	}
	level->buildFlagMaps();

	spdn::Dungeon::level = level;
	spdn::Dungeon::hero = spd::makeRef<spdn::actors::hero::Hero>();
	spdn::Dungeon::hero->pos = 4 * 10 + 5;
	spdn::Dungeon::hero->heroClass = hero::HeroClass::WARRIOR;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	spdn::Dungeon::depth = 1;
	spdn::journal::Notes::reset();
	spdn::Dungeon::observe();
	hero::talent::initClassTalents(*spdn::Dungeon::hero);

	noosa::Game game(&spdn::scenes::GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	for (int frame = 0; frame < 40; ++frame) {
		game.render();
	}

	g_active = spdn::scenes::GameScene::scene;
	check(g_active != nullptr, "the GameScene is active");
	if (g_active == nullptr) {
		game.destroy();
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::level = nullptr;
		return finish();
	}

	testMetamorphClicks();
	testWindowSaveRestore(game);
	testTitleVersion(game);
	testDangerClick();

	step("cleanup: destroy");
	game.destroy();

	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::level = nullptr;

	return finish();
}
