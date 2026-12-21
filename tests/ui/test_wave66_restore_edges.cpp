// Wave 66 lane C: restore edges.
//
// WHAT THIS PINS
//  1. Hero::earnExp drives an attached HornOfPlenty::hornRecharge (Java's
//     `horn.gainCharge(percent)`), instead of refusing while the buff is on.
//  2. ShadowBox sets the shared shadow texture to LINEAR, the outcome of
//     Java's `if (texture.id == -1) texture.filter(LINEAR, LINEAR)` on the
//     first (and only) user of interfaces/shadow.png.
//  3. A saved WndEnchantSelect/WndGlyphSelect whose static restore state is
//     gone restores NOTHING: Java's no-arg constructor NPEs and
//     PixelScene.restoreWindows() catches and eats it.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_wave63_arg_windows.cpp.

#include <cmath>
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShadowBox.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Flow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Thorns.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Viscosity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HornOfPlenty.h"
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
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace windows = spdn::windows;
namespace effects = spdn::effects;
namespace artifacts = spdn::items::artifacts;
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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	if (std::fabs(got - want) > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

void step(const char* what) {
	std::printf("[wave66c] %s\n", what);
	std::fflush(stdout);
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave66 restore edges: all %d checks passed\n", g_checks);
	return 0;
}

spdn::actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// The smallest concrete Level (Level is abstract), like test_wave63.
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
// bundle's scene-kind token (Java's getClass() stand-in) must match.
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
		if (member != nullptr && ui::Window::isWindow(member.get())) {
			++count;
		}
	}
	return count;
}

// Detaches and destroys every Window in a scene (erase() transfers the owning
// Ref to us; dropping it runs the window destructor and listener cleanup).
void clearWindows(noosa::Scene* scene) {
	if (scene == nullptr) return;
	for (int i = scene->length - 1; i >= 0; --i) {
		const spd::Ref<noosa::Gizmo> member = scene->get(i);
		if (member != nullptr && ui::Window::isWindow(member.get())) {
			scene->erase(member.get());
		}
	}
}

// The one requested scene switch: the old scene (and its windows) is
// destroyed, the new scene is created and the saved bundle restores in the
// switch callback's afterCreate (ShatteredPixelDungeon.cpp).
void switchScene(noosa::Game& game) {
	spdn::ShatteredPixelDungeon::switchNoFade(&sceneFactory);
	game.render();
}

// ---------------------------------------------------------------------------
// 1. Hero::earnExp drives hornRecharge.
// ---------------------------------------------------------------------------

// Exposes Artifact's protected charge fields (the test_artifacts_b pattern).
class TestHorn : public artifacts::HornOfPlenty {
public:
	int chargeNow() const { return charge_; }
	float partialNow() const { return partialCharge; }
};

void testHornExp() {
	step("Hero::earnExp charges an attached hornRecharge");

	// A shared owner is required: Buff::attachTo -> Char::add calls
	// selfRefAsActor(), which refuses a stack-constructed Char.
	spd::Ref<hero::Hero> h = spd::makeRef<hero::Hero>();
	// lvl 1 -> maxExp() == 10
	TestHorn horn;
	const spd::Ref<artifacts::HornOfPlenty::hornRecharge> recharge =
		std::static_pointer_cast<artifacts::HornOfPlenty::hornRecharge>(
			horn.passiveBuff());
	check(recharge != nullptr, "the horn's passive buff is hornRecharge");
	if (recharge == nullptr) return;
	check(recharge->horn_ == &horn, "the passive buff is bound to its horn");
	check(recharge->attachTo(*h), "the hornRecharge attaches to the hero");

	h->earnExp(1, nullptr);  // percent = 1/10: 450 * 0.1 * 0.25 / 90 = 0.125
	checkNear(horn.partialNow(), 0.125f,
	          "earnExp runs hornRecharge::gainCharge (Java's horn tail)");
	checkEq(horn.chargeNow(), 0, "a tenth of a level does not fill a charge");

	recharge->detach();
	h = nullptr;
}

// ---------------------------------------------------------------------------
// 2. ShadowBox's texture filter.
// ---------------------------------------------------------------------------
void testShadowBoxFilter() {
	step("ShadowBox: the shared shadow texture is LINEAR");

	const spd::Ref<noosa::Texture> shadow =
		spd::makeRef<noosa::Texture>(spd::makeRef<noosa::Bitmap>(32, 32, 0u));
	check(shadow->filter() == noosa::Texture::Filter::NEAREST,
	      "a fresh software texture starts NEAREST (SmartTexture default)");

	const effects::ShadowBox box(shadow);
	check(box.texture() == shadow, "the box keeps the given texture");
	check(shadow->filter() == noosa::Texture::Filter::LINEAR,
	      "ShadowBox sets LINEAR like Java's first-generation branch");

	// Java's guard is `id == -1`; a second box over the cached texture does
	// nothing because the shared mode is already LINEAR.
	const effects::ShadowBox second(shadow);
	check(shadow->filter() == noosa::Texture::Filter::LINEAR,
	      "a second ShadowBox keeps the shared texture LINEAR");
}

// ---------------------------------------------------------------------------
// 3. Restore with missing static state.
// ---------------------------------------------------------------------------
void testMissingEnchantRestore(noosa::Game& game) {
	step("restore: WndEnchantSelect with no static selection restores nothing");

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
	scene->add(created);
	scene->saveWindows();
	checkEq(PixelScene::savedWindowCount(), 1,
	        "saveWindows saved the WndEnchantSelect");

	created = nullptr;
	clearWindows(scene);

	// The static selection the no-arg constructor reads is gone: Java's
	// constructor NPEs and PixelScene.restoreWindows catches it.
	windows::WndEnchantSelect::clearSaved();
	check(windows::WndEnchantSelect::savedEnchantments().empty(),
	      "the saved enchantment selection is gone");

	switchScene(game);
	PixelScene* const next = currentScene();
	check(next != nullptr && next != scene, "a fresh scene was created");
	if (next == nullptr) return;
	checkEq(windowCount(next), 0,
	        "the missing-static window restored nothing (Java's caught NPE)");
	checkEq(PixelScene::savedWindowCount(), 0, "the bundle is consumed");
}

void testMissingGlyphRestore(noosa::Game& game) {
	step("restore: WndGlyphSelect with no static selection restores nothing");

	PixelScene* const scene = currentScene();
	check(scene != nullptr, "a scene is active");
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
	scene->add(created);
	scene->saveWindows();
	checkEq(PixelScene::savedWindowCount(), 1,
	        "saveWindows saved the WndGlyphSelect");

	created = nullptr;
	clearWindows(scene);

	windows::WndGlyphSelect::clearSaved();
	check(windows::WndGlyphSelect::savedGlyphs().empty(),
	      "the saved glyph selection is gone");

	switchScene(game);
	PixelScene* const next = currentScene();
	check(next != nullptr && next != scene, "a fresh scene was created");
	if (next == nullptr) return;
	checkEq(windowCount(next), 0,
	        "the missing-static window restored nothing (Java's caught NPE)");
	checkEq(PixelScene::savedWindowCount(), 0, "the bundle is consumed");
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

	testHornExp();
	testShadowBoxFilter();
	testMissingEnchantRestore(game);
	testMissingGlyphRestore(game);

	step("cleanup: destroy");
	PixelScene::noFade = false;
	game.destroy();
	g_switchedScene = nullptr;

	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::level = nullptr;

	return finish();
}
