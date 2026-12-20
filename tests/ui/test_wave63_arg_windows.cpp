// Wave 63 lane B: the argument-taking restorable window factories.
//
// WHAT THIS PINS
//  1. PixelScene::makeRestorableWindow<T>(args...) builds T with its
//     arguments and records it under T's registered zero-arg factory entry,
//     so saveWindows() saves the class exactly like a zero-arg
//     makeRestorableWindow<T>() creation.
//  2. WndEnchantSelect survives a scene-switch round trip: the original
//     window is destroyed before restoreWindows() runs, and a FRESH instance
//     is rebuilt from the saved static weapon/enchantments.
//  3. WndGlyphSelect does the same for the saved armor/glyphs.
//  4. WndMetamorphReplace does the same for replacing/tier/replaceOptions:
//     its (talent, tier) constructor snapshots them, so restore still works
//     after the destructor cleared INSTANCE.
//  5. Without saved state the WndMetamorphReplace restore constructor still
//     hides itself (Java's `if (INSTANCE != null)` else branch).
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_wave61_window_restore.cpp and test_wave58_selector_windows.cpp.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Flow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Thorns.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Viscosity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMetamorphosis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Chilling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vampiric.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndEnchantSelect.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGlyphSelect.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphReplace.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace windows = spdn::windows;
namespace exotic = spdn::items::scrolls::exotic;
namespace weapon = spdn::items::weapon;
namespace armor = spdn::items::armor;
namespace hero = spdn::actors::hero;
namespace ui = spdn::ui;
using spdn::scenes::PixelScene;

namespace {

int g_failures = 0;
int g_checks = 0;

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
	std::printf("[wave63b] %s\n", what);
	std::fflush(stdout);
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave63 argument windows: all %d checks passed\n", g_checks);
	return 0;
}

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

// A plain PixelScene that marks itself as an in-game scene: the saved window
// bundle's scene-kind token (Java's getClass() stand-in) must match across the
// switch.
class RestoreScene : public PixelScene {
public:
	void create() override {
		PixelScene::create();
		inGameScene = true;
	}
};

spd::Ref<noosa::Scene> sceneFactory() {
	g_switchedScene = spd::makeRef<RestoreScene>();
	return g_switchedScene;
}

PixelScene* currentScene() {
	return static_cast<PixelScene*>(noosa::Game::scene());
}

// Live Window members (Group holes are skipped).
int windowCount(noosa::Scene* scene) {
	int count = 0;
	if (scene == nullptr) return 0;
	for (int i = 0; i < scene->length; ++i) {
		const spd::Ref<noosa::Gizmo> member = scene->get(i);
		if (member != nullptr && spdn::ui::Window::isWindow(member.get())) {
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

// Detaches and destroys every Window in a scene (erase() transfers the owning
// Ref to us; dropping it runs the window destructor and its listener cleanup).
void clearWindows(noosa::Scene* scene) {
	if (scene == nullptr) return;
	for (int i = scene->length - 1; i >= 0; --i) {
		const spd::Ref<noosa::Gizmo> member = scene->get(i);
		if (member != nullptr && spdn::ui::Window::isWindow(member.get())) {
			scene->erase(member.get());
		}
	}
}

// The one requested scene switch: the old scene (and its windows) is
// destroyed, the new scene's create() runs and the saved bundle restores in
// the switch callback's afterCreate (ShatteredPixelDungeon.cpp).
void switchScene(noosa::Game& game) {
	spdn::ShatteredPixelDungeon::switchNoFade(&sceneFactory);
	game.render();
}

// ---------------------------------------------------------------------------
// 1. WndEnchantSelect.
// ---------------------------------------------------------------------------
void testEnchantRoundTrip(noosa::Game& game) {
	step("WndEnchantSelect: argument factory round trip");

	PixelScene* const scene = currentScene();
	check(scene != nullptr, "a scene is active");
	if (scene == nullptr) return;
	clearWindows(scene);

	const spd::Ref<weapon::melee::Dagger> dagger =
		spd::makeRef<weapon::melee::Dagger>();
	const spd::Ref<weapon::Weapon::Enchantment> e0 =
		spd::makeRef<weapon::enchantments::Blazing>();
	const spd::Ref<weapon::Weapon::Enchantment> e1 =
		spd::makeRef<weapon::enchantments::Chilling>();
	const spd::Ref<weapon::Weapon::Enchantment> e2 =
		spd::makeRef<weapon::enchantments::Vampiric>();

	spd::Ref<ui::Window> created =
		PixelScene::makeRestorableWindow<windows::WndEnchantSelect>(
			dagger, e0, e1, e2);
	check(created != nullptr, "the argument factory built WndEnchantSelect");
	if (created == nullptr) return;
	check(windows::WndEnchantSelect::savedWeapon() == dagger,
	      "the argument constructor saved the weapon");
	const std::weak_ptr<ui::Window> originalWeak = created;

	scene->add(created);
	scene->saveWindows();
	checkEq(PixelScene::savedWindowCount(), 1,
	        "saveWindows saved the argument-created WndEnchantSelect");

	// Real teardown: drop every owner so the original instance dies (the
	// scene switch destroys it in the game).
	created = nullptr;
	clearWindows(scene);

	switchScene(game);
	PixelScene* const next = currentScene();
	check(next != nullptr && next != scene, "a fresh scene was created");
	if (next == nullptr) return;
	checkEq(PixelScene::savedWindowCount(), 0, "the bundle is consumed");
	checkEq(windowCount(next), 1, "one window was restored");

	const spd::Ref<noosa::Gizmo> top = topMember(next);
	check(originalWeak.expired(),
	      "the original WndEnchantSelect was destroyed before the restore");
	const spd::Ref<windows::WndEnchantSelect> restored =
		std::static_pointer_cast<windows::WndEnchantSelect>(top);
	check(restored != nullptr, "the restored window is WndEnchantSelect");
	check(windows::WndEnchantSelect::savedWeapon() == dagger,
	      "the restored window kept the saved weapon");
	const std::vector<spd::Ref<weapon::Weapon::Enchantment>>& enchantments =
		windows::WndEnchantSelect::savedEnchantments();
	checkEq(static_cast<int>(enchantments.size()), 3,
	        "the restored window kept three enchantments");
	check(enchantments.size() == 3 && enchantments[0] == e0 &&
	          enchantments[1] == e1 && enchantments[2] == e2,
	      "the restored window kept the same enchantments");
}

// ---------------------------------------------------------------------------
// 2. WndGlyphSelect.
// ---------------------------------------------------------------------------
void testGlyphRoundTrip(noosa::Game& game) {
	step("WndGlyphSelect: argument factory round trip");

	PixelScene* const scene = currentScene();
	if (scene == nullptr) return;
	clearWindows(scene);

	const spd::Ref<armor::ClothArmor> cloth =
		spd::makeRef<armor::ClothArmor>();
	const spd::Ref<armor::Armor::Glyph> g0 =
		spd::makeRef<armor::glyphs::Thorns>();
	const spd::Ref<armor::Armor::Glyph> g1 =
		spd::makeRef<armor::glyphs::Viscosity>();
	const spd::Ref<armor::Armor::Glyph> g2 =
		spd::makeRef<armor::glyphs::Flow>();

	spd::Ref<ui::Window> created =
		PixelScene::makeRestorableWindow<windows::WndGlyphSelect>(
			cloth, g0, g1, g2);
	check(created != nullptr, "the argument factory built WndGlyphSelect");
	if (created == nullptr) return;
	check(windows::WndGlyphSelect::savedArmor() == cloth,
	      "the argument constructor saved the armor");

	scene->add(created);
	scene->saveWindows();
	checkEq(PixelScene::savedWindowCount(), 1,
	        "saveWindows saved the argument-created WndGlyphSelect");

	created = nullptr;
	clearWindows(scene);

	switchScene(game);
	PixelScene* const next = currentScene();
	if (next == nullptr) return;
	checkEq(PixelScene::savedWindowCount(), 0, "the bundle is consumed");
	checkEq(windowCount(next), 1, "one window was restored");

	const spd::Ref<windows::WndGlyphSelect> restored =
		std::static_pointer_cast<windows::WndGlyphSelect>(topMember(next));
	check(restored != nullptr, "the restored window is WndGlyphSelect");
	check(windows::WndGlyphSelect::savedArmor() == cloth,
	      "the restored window kept the saved armor");
	const std::vector<spd::Ref<armor::Armor::Glyph>>& glyphs =
		windows::WndGlyphSelect::savedGlyphs();
	checkEq(static_cast<int>(glyphs.size()), 3,
	        "the restored window kept three glyphs");
	check(glyphs.size() == 3 && glyphs[0] == g0 && glyphs[1] == g1 &&
	          glyphs[2] == g2,
	      "the restored window kept the same glyphs");
}

// ---------------------------------------------------------------------------
// 3. WndMetamorphReplace: the restore state survives the original's death.
// ---------------------------------------------------------------------------
void testMetamorphRoundTrip(noosa::Game& game) {
	step("WndMetamorphReplace: argument factory round trip");

	PixelScene* const scene = currentScene();
	if (scene == nullptr) return;
	clearWindows(scene);

	// The restore constructor's setup() needs curItem (IconTitle) alive.
	const spd::Ref<exotic::ScrollOfMetamorphosis> scroll =
		spd::makeRef<exotic::ScrollOfMetamorphosis>();
	scroll->setCurrent(spdn::Dungeon::hero.get());

	spd::Ref<windows::WndMetamorphReplace> created =
		PixelScene::makeRestorableWindow<windows::WndMetamorphReplace>(
			hero::Talent::HEARTY_MEAL, 1);
	check(created != nullptr, "the argument factory built WndMetamorphReplace");
	if (created == nullptr) return;

	const hero::Talent replacing = created->replacing;
	const int tier = created->tier;
	const spd::LinkedHashMap<hero::Talent, int32_t> options =
		created->replaceOptions;
	const std::vector<hero::Talent> optionKeys = options.keySet().toArray();
	check(!optionKeys.empty(), "the window collected replacement options");

	scene->add(created);
	scene->saveWindows();
	checkEq(PixelScene::savedWindowCount(), 1,
	        "saveWindows saved the argument-created WndMetamorphReplace");

	// The original dies before the restore, exactly like the scene teardown
	// does in the game; its destructor clears INSTANCE.
	created = nullptr;
	clearWindows(scene);
	check(windows::WndMetamorphReplace::INSTANCE == nullptr,
	      "destroying the original cleared INSTANCE");

	switchScene(game);
	PixelScene* const next = currentScene();
	if (next == nullptr) return;
	checkEq(PixelScene::savedWindowCount(), 0, "the bundle is consumed");
	checkEq(windowCount(next), 1, "one window was restored");

	const spd::Ref<windows::WndMetamorphReplace> restored =
		std::static_pointer_cast<windows::WndMetamorphReplace>(topMember(next));
	check(restored != nullptr, "the restored window is WndMetamorphReplace");
	if (restored == nullptr) return;
	check(windows::WndMetamorphReplace::INSTANCE == restored.get(),
	      "the restored window became INSTANCE");
	check(restored->replacing == replacing,
	      "the restored window kept the replaced talent");
	checkEq(restored->tier, tier, "the restored window kept the tier");
	checkEq(static_cast<int>(restored->replaceOptions.size()),
	        static_cast<int>(optionKeys.size()),
	        "the restored window kept every option");
	bool sameOptions = true;
	for (const hero::Talent t : optionKeys) {
		if (!restored->replaceOptions.containsKey(t) ||
		    restored->replaceOptions.get(t) != options.get(t)) {
			sameOptions = false;
		}
	}
	check(sameOptions, "the restored options have the same values");
}

// ---------------------------------------------------------------------------
// 4. No saved state: the restore constructor still hides itself.
// ---------------------------------------------------------------------------
void testNoSavedState() {
	step("WndMetamorphReplace: no saved state hides the restore window");

	clearWindows(currentScene());
	windows::WndMetamorphReplace::clearSaved();

	const spd::Ref<ui::Window> pinned =
		PixelScene::makeRestorableWindow<windows::WndMetamorphReplace>();
	check(pinned != nullptr, "the WndMetamorphReplace factory exists");
	check(pinned != nullptr && !pinned->exists,
	      "without saved state the restore constructor hides itself");
	check(windows::WndMetamorphReplace::INSTANCE == nullptr,
	      "nothing was rebuilt");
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
	// The class talent tree (HeroClass::initHero does this at game start).
	hero::talent::initClassTalents(*spdn::Dungeon::hero);

	noosa::Game game(&sceneFactory, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	game.render();

	if (currentScene() == nullptr) {
		check(false, "the initial scene is active");
		game.destroy();
		return finish();
	}
	check(true, "the initial scene is active");

	testEnchantRoundTrip(game);
	testGlyphRoundTrip(game);
	testMetamorphRoundTrip(game);
	testNoSavedState();

	step("cleanup: destroy");
	PixelScene::noFade = false;
	game.destroy();
	g_switchedScene = nullptr;

	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::level = nullptr;

	return finish();
}
