// Wave 58 lane B: the remaining selector windows.
//
// WHAT THIS PINS
//  1. WndEnchantSelect: the saved static selection, the three INFO rows, an
//     enchant choice, and the cancel option opening WndConfirmCancel.
//  2. WndConfirmCancel: "No" reopens the picker from the saved selection
//     (glyph picker when no weapon is saved), "Yes" clears the selection.
//  3. WndGlyphSelect: an inscribe choice writes Armor::glyph.
//  4. WndMetamorphReplace: the per-class tier filtering, INSTANCE
//     bookkeeping, the restore constructor and BACK asking for confirmation.
//  5. WndMetamorphChoose: doRead shows it, INSTANCE bookkeeping, BACK with
//     and without identifiedByUse, and confirming the cancel hiding it.
//  6. WndUpgrade: getItemSelector() for both upgrader kinds and the
//     Back/Cancel selector restore.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_wave46_window_tails.cpp.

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Flow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Thorns.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Viscosity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/InventoryScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfEnchantment.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMetamorphosis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/InventorySpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/MagicalInfusion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Chilling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vampiric.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndEnchantSelect.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGlyphSelect.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphChoose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphReplace.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUpgrade.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace windows = spdn::windows;
namespace exotic = spdn::items::scrolls::exotic;
namespace scrolls = spdn::items::scrolls;
namespace spells = spdn::items::spells;
namespace weapon = spdn::items::weapon;
namespace armor = spdn::items::armor;
namespace hero = spdn::actors::hero;

namespace {

int g_failures = 0;
int g_checks = 0;

spdn::scenes::GameScene* g_active = nullptr;

int g_scrollSelectorCalls = 0;
int g_spellSelectorCalls = 0;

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
	std::printf("[wave58b] %s\n", what);
	std::fflush(stdout);
}

// Dungeon.hero as a Char: Actor::init() (GameScene::create seeds the
// scheduler) adds the hero and Mob::onAdd() asks for it through
// Dungeon::heroChar().
spdn::actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// The smallest concrete Level (Level is abstract), like test_wave46.
class TestLevel : public spdn::levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevel";
	}
};

// Live Window members of the GameScene (Group holes are skipped).
int windowCount() {
	int count = 0;
	for (int i = 0; i < g_active->length; ++i) {
		const spd::Ref<noosa::Gizmo> member = g_active->get(i);
		if (member != nullptr &&
		    spdn::ui::Window::isWindow(member.get())) {
			++count;
		}
	}
	return count;
}

// The top member: addToFront fills trailing holes, so length-1 may be null.
spd::Ref<noosa::Gizmo> topMember() {
	for (int i = g_active->length - 1; i >= 0; --i) {
		const spd::Ref<noosa::Gizmo> member = g_active->get(i);
		if (member != nullptr) return member;
	}
	return nullptr;
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave58 selector windows: all %d checks passed\n", g_checks);
	return 0;
}

// Exposes the protected WndOptions hooks of the selector windows.
class ProbeEnchantSelect : public windows::WndEnchantSelect {
public:
	using WndEnchantSelect::WndEnchantSelect;

	void choose(int index) { onSelect(index); }
	void openInfo(int index) { onInfo(index); }
	bool hasInfoAt(int index) { return hasInfo(index); }
};

class ProbeGlyphSelect : public windows::WndGlyphSelect {
public:
	using WndGlyphSelect::WndGlyphSelect;

	void choose(int index) { onSelect(index); }
	bool hasInfoAt(int index) { return hasInfo(index); }
};

class ProbeConfirmCancel : public windows::WndConfirmCancel {
public:
	ProbeConfirmCancel() = default;
	void choose(int index) { onSelect(index); }
};

// Exposes the protected identifiedByUse of ScrollOfMetamorphosis.
class ProbeMetamorphosis : public exotic::ScrollOfMetamorphosis {
public:
	static void setIdentifiedByUse(bool value) { identifiedByUse = value; }
	static bool identifiedByUseNow() { return identifiedByUse; }
};

void countScrollSelect(scrolls::InventoryScroll&) {
	++g_scrollSelectorCalls;
}

void countSpellSelect(spells::InventorySpell&) {
	++g_spellSelectorCalls;
}

// ---------------------------------------------------------------------------
// 1 + 2. The enchant selector and its cancel window.
// ---------------------------------------------------------------------------
void testEnchantSelector() {
	step("enchant selector: construction and saved state");
	const spd::Ref<exotic::ScrollOfEnchantment> scroll =
		spd::makeRef<exotic::ScrollOfEnchantment>();
	scroll->setCurrent(spdn::Dungeon::hero.get());

	const spd::Ref<weapon::melee::Dagger> dagger =
		spd::makeRef<weapon::melee::Dagger>();
	const spd::Ref<weapon::Weapon::Enchantment> e0 =
		spd::makeRef<weapon::enchantments::Blazing>();
	const spd::Ref<weapon::Weapon::Enchantment> e1 =
		spd::makeRef<weapon::enchantments::Chilling>();
	const spd::Ref<weapon::Weapon::Enchantment> e2 =
		spd::makeRef<weapon::enchantments::Vampiric>();

	const spd::Ref<ProbeEnchantSelect> wnd =
		spd::makeRef<ProbeEnchantSelect>(dagger, e0, e1, e2);

	check(windows::WndEnchantSelect::savedWeapon() == dagger,
	      "the enchant selector saves the weapon");
	checkEq(static_cast<int>(
	            windows::WndEnchantSelect::savedEnchantments().size()),
	        3, "the enchant selector saves three options");
	check(windows::WndGlyphSelect::savedArmor() == nullptr,
	      "the enchant selector clears the saved armor");

	check(wnd->hasInfoAt(0) && wnd->hasInfoAt(2),
	      "the three enchant options have INFO rows");
	check(!wnd->hasInfoAt(3), "the cancel option has no INFO row");

	step("enchant selector: INFO opens WndTitledMessage");
	const int windowsBeforeInfo = windowCount();
	wnd->openInfo(0);
	checkEq(windowCount(), windowsBeforeInfo + 1,
	        "the INFO button opens one window");

	step("enchant selector: choice");
	wnd->choose(0);
	check(dagger->enchantment == e0,
	      "choice 0 enchants the weapon with the first option");
	check(!spdn::Dungeon::hero->ready_,
	      "readAnimation leaves the hero busy");
	spdn::Dungeon::hero->ready_ = true;

	step("enchant selector: cancel option");
	const int windowsBeforeCancel = windowCount();
	wnd->choose(3);
	checkEq(windowCount(), windowsBeforeCancel + 1,
	        "the cancel option opens WndConfirmCancel");

	step("confirm cancel: No reopens the picker");
	const int windowsBeforeNo = windowCount();
	const spd::Ref<ProbeConfirmCancel> confirmNo =
		spd::makeRef<ProbeConfirmCancel>();
	confirmNo->choose(1);
	checkEq(windowCount(), windowsBeforeNo + 1,
	        "No reopens WndEnchantSelect from the saved selection");
	check(windows::WndEnchantSelect::savedWeapon() == dagger,
	      "reopening keeps the saved weapon");

	step("confirm cancel: Yes clears the selection");
	const spd::Ref<ProbeConfirmCancel> confirmYes =
		spd::makeRef<ProbeConfirmCancel>();
	confirmYes->choose(0);
	check(windows::WndEnchantSelect::savedWeapon() == nullptr,
	      "Yes clears the saved weapon");
	check(windows::WndEnchantSelect::savedEnchantments().empty(),
	      "Yes clears the saved enchantments");
	check(windows::WndGlyphSelect::savedArmor() == nullptr,
	      "Yes clears the saved armor");
}

// ---------------------------------------------------------------------------
// 3. The glyph selector.
// ---------------------------------------------------------------------------
void testGlyphSelector() {
	step("glyph selector: construction");
	const spd::Ref<exotic::ScrollOfEnchantment> scroll =
		spd::makeRef<exotic::ScrollOfEnchantment>();
	scroll->setCurrent(spdn::Dungeon::hero.get());
	step("glyph selector: scroll reader installed");

	const spd::Ref<armor::ClothArmor> cloth =
		spd::makeRef<armor::ClothArmor>();
	step("glyph selector: armor created");
	const spd::Ref<armor::Armor::Glyph> g0 =
		spd::makeRef<armor::glyphs::Thorns>();
	const spd::Ref<armor::Armor::Glyph> g1 =
		spd::makeRef<armor::glyphs::Viscosity>();
	const spd::Ref<armor::Armor::Glyph> g2 =
		spd::makeRef<armor::glyphs::Flow>();
	step("glyph selector: three glyphs created");

	const spd::Ref<ProbeGlyphSelect> wnd =
		spd::makeRef<ProbeGlyphSelect>(cloth, g0, g1, g2);
	step("glyph selector: window constructed");

	check(windows::WndGlyphSelect::savedArmor() == cloth,
	      "the glyph selector saves the armor");
	checkEq(static_cast<int>(windows::WndGlyphSelect::savedGlyphs().size()),
	        3, "the glyph selector saves three options");
	check(windows::WndEnchantSelect::savedWeapon() == nullptr,
	      "the glyph selector clears the saved weapon");
	check(wnd->hasInfoAt(1) && !wnd->hasInfoAt(3),
	      "glyph options have INFO rows, cancel does not");
	step("glyph selector: saved state checked");

	step("glyph selector: choice");
	wnd->choose(1);
	check(cloth->glyph == g1, "the glyph choice inscribes the armor");
	spdn::Dungeon::hero->ready_ = true;
	step("glyph selector: choice applied");

	step("confirm cancel: No reopens the glyph picker");
	const int windowsBeforeNo = windowCount();
	const spd::Ref<ProbeConfirmCancel> confirm =
		spd::makeRef<ProbeConfirmCancel>();
	confirm->choose(1);
	step("confirm cancel: glyph picker reopened");
	checkEq(windowCount(), windowsBeforeNo + 1,
	        "No reopens a picker when no weapon is saved");
	const spd::Ref<noosa::Gizmo> top = topMember();
	check(top != nullptr &&
	          std::static_pointer_cast<windows::WndGlyphSelect>(top) !=
	              nullptr,
	      "the reopened picker is WndGlyphSelect");

	windows::WndEnchantSelect::clearSaved();
	windows::WndGlyphSelect::clearSaved();
}

// ---------------------------------------------------------------------------
// 4. WndMetamorphReplace.
// ---------------------------------------------------------------------------
void testMetamorphReplace() {
	step("metamorph replace: construction");
	const spd::Ref<exotic::ScrollOfMetamorphosis> scroll =
		spd::makeRef<exotic::ScrollOfMetamorphosis>();
	scroll->setCurrent(spdn::Dungeon::hero.get());

	const spd::Ref<windows::WndMetamorphReplace> replace =
		spd::makeRef<windows::WndMetamorphReplace>(
			hero::Talent::HEARTY_MEAL, 1);

	check(windows::WndMetamorphReplace::INSTANCE == replace.get(),
	      "INSTANCE records the replace window");
	checkEq(replace->tier, 1, "the window keeps its tier");
	check(replace->replacing == hero::Talent::HEARTY_MEAL,
	      "the window keeps the replaced talent");
	checkEq(replace->replaceOptions.size(), 5,
	        "one option per other hero class at tier 1");
	check(!replace->replaceOptions.containsKey(hero::Talent::HEARTY_MEAL),
	      "the replaced talent is not an option");
	bool noneAlreadyKnown = true;
	for (const hero::Talent t : replace->replaceOptions.keySet()) {
		if (spdn::Dungeon::hero->talents.get(0).containsKey(t)) {
			noneAlreadyKnown = false;
		}
	}
	check(noneAlreadyKnown, "options skip talents the hero already has");
	bool allZero = true;
	for (const int32_t points : replace->replaceOptions.values()) {
		if (points != 0) allZero = false;
	}
	check(allZero, "option values mirror pointsInTalent(replacing)");

	step("metamorph replace: restore constructor");
	const spd::Ref<windows::WndMetamorphReplace> restored =
		spd::makeRef<windows::WndMetamorphReplace>();
	check(restored->replacing == replace->replacing,
	      "the restore constructor copies replacing");
	checkEq(restored->tier, replace->tier,
	        "the restore constructor copies the tier");
	checkEq(restored->replaceOptions.size(), replace->replaceOptions.size(),
	        "the restore constructor copies the options");
	check(windows::WndMetamorphReplace::INSTANCE == restored.get(),
	      "the restored window becomes INSTANCE");

	step("metamorph replace: BACK asks for confirmation");
	const int windowsBeforeBack = windowCount();
	restored->onBackPressed();
	checkEq(windowCount(), windowsBeforeBack + 1,
	        "BACK opens the confirmation window");
	check(windows::WndMetamorphReplace::INSTANCE == restored.get(),
	      "the replace window stays open until confirmed");

	step("metamorph replace: confirm hides the window");
	scroll->onCancelSelected(0, restored.get());
	check(windows::WndMetamorphReplace::INSTANCE == nullptr,
	      "confirming the cancel hides the replace window");
}

// ---------------------------------------------------------------------------
// 5. WndMetamorphChoose.
// ---------------------------------------------------------------------------
void testMetamorphChoose() {
	step("metamorph choose: doRead shows the window");
	const spd::Ref<exotic::ScrollOfMetamorphosis> scroll =
		spd::makeRef<exotic::ScrollOfMetamorphosis>();
	scroll->setCurrent(spdn::Dungeon::hero.get());
	ProbeMetamorphosis::setIdentifiedByUse(false);

	scroll->doRead();
	windows::WndMetamorphChoose* choose =
		windows::WndMetamorphChoose::INSTANCE;
	check(choose != nullptr, "doRead shows WndMetamorphChoose");
	if (choose != nullptr) {
		check(choose->width() > 0.0f && choose->height() > 0.0f,
		      "the choose window is laid out");
		choose->hide();
	}
	check(windows::WndMetamorphChoose::INSTANCE == nullptr,
	      "hiding clears INSTANCE");

	step("metamorph choose: BACK without identifiedByUse");
	ProbeMetamorphosis::setIdentifiedByUse(false);
	const spd::Ref<windows::WndMetamorphChoose> plain =
		spd::makeRef<windows::WndMetamorphChoose>();
	check(windows::WndMetamorphChoose::INSTANCE == plain.get(),
	      "INSTANCE records the choose window");
	plain->onBackPressed();
	check(windows::WndMetamorphChoose::INSTANCE == nullptr,
	      "BACK without identifiedByUse hides the window");

	step("metamorph choose: BACK with identifiedByUse");
	ProbeMetamorphosis::setIdentifiedByUse(true);
	const spd::Ref<windows::WndMetamorphChoose> byUse =
		spd::makeRef<windows::WndMetamorphChoose>();
	const int windowsBeforeBack = windowCount();
	byUse->onBackPressed();
	checkEq(windowCount(), windowsBeforeBack + 1,
	        "BACK with identifiedByUse asks for confirmation");
	check(windows::WndMetamorphChoose::INSTANCE == byUse.get(),
	      "the choose window stays open until confirmed");

	step("metamorph choose: confirm hides the choose window");
	scroll->onCancelSelected(0, byUse.get());
	check(windows::WndMetamorphChoose::INSTANCE == nullptr,
	      "confirming the cancel hides the choose window");
	check(!ProbeMetamorphosis::identifiedByUseNow(),
	      "confirming clears identifiedByUse");
}

// ---------------------------------------------------------------------------
// 6. WndUpgrade's remaining TODOs.
// ---------------------------------------------------------------------------
void testUpgradeWindow() {
	step("upgrade window: no selector for a plain upgrader");
	const spd::Ref<weapon::melee::Dagger> target =
		spd::makeRef<weapon::melee::Dagger>();
	const spd::Ref<weapon::melee::Dagger> plainUpgrader =
		spd::makeRef<weapon::melee::Dagger>();
	const spd::Ref<windows::WndUpgrade> plainWnd =
		spd::makeRef<windows::WndUpgrade>(plainUpgrader, target, false);
	step("upgrade window: plain window constructed");
	check(plainWnd->getItemSelector() == nullptr,
	      "a non-scroll upgrader has no item selector");

	step("upgrade window: ScrollOfUpgrade selector");
	const spd::Ref<scrolls::ScrollOfUpgrade> scroll =
		spd::makeRef<scrolls::ScrollOfUpgrade>();
	const spd::Ref<weapon::melee::Dagger> target2 =
		spd::makeRef<weapon::melee::Dagger>();
	const spd::Ref<windows::WndUpgrade> wnd =
		spd::makeRef<windows::WndUpgrade>(scroll, target2, true);
	step("upgrade window: ScrollOfUpgrade window constructed");
	scroll->setCurrent(spdn::Dungeon::hero.get());
	const spd::Ref<windows::WndBag::ItemSelector> selector =
		wnd->getItemSelector();
	check(selector != nullptr, "ScrollOfUpgrade returns its selector");
	if (selector != nullptr) {
		check(!selector->textPrompt().empty(), "the selector has a prompt");
	}

	step("upgrade window: Back restores the scroll selector");
	g_scrollSelectorCalls = 0;
	scrolls::InventoryScroll::setSelectItemHookForTest(&countScrollSelect);
	wnd->onBackPressed();
	checkEq(g_scrollSelectorCalls, 1, "Back reopens the scroll's selector");
	scrolls::InventoryScroll::setSelectItemHookForTest(nullptr);

	step("upgrade window: MagicalInfusion selector adapter");
	const spd::Ref<spells::MagicalInfusion> infusion =
		spd::makeRef<spells::MagicalInfusion>();
	const spd::Ref<weapon::melee::Dagger> target3 =
		spd::makeRef<weapon::melee::Dagger>();
	const spd::Ref<windows::WndUpgrade> infusionWnd =
		spd::makeRef<windows::WndUpgrade>(infusion, target3, false);
	step("upgrade window: MagicalInfusion window constructed");
	const spd::Ref<windows::WndBag::ItemSelector> infusionSelector =
		infusionWnd->getItemSelector();
	check(infusionSelector != nullptr,
	      "MagicalInfusion's selector is adapted");
	if (infusionSelector != nullptr) {
		check(!infusionSelector->textPrompt().empty(),
		      "the adapted selector has a prompt");
	}

	step("upgrade window: Back restores the infusion selector");
	g_spellSelectorCalls = 0;
	spells::InventorySpell::setSelectItemHookForTest(&countSpellSelect);
	infusionWnd->onBackPressed();
	checkEq(g_spellSelectorCalls, 1, "Back reopens the infusion's selector");
	spells::InventorySpell::setSelectItemHookForTest(nullptr);
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	// ItemSprite/Wand/... frames: placeholder sheets of the real dimensions.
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

	testEnchantSelector();
	testGlyphSelector();
	testMetamorphReplace();
	testMetamorphChoose();
	testUpgradeWindow();

	step("cleanup: destroy");
	game.destroy();
	check(spdn::scenes::GameScene::scene == nullptr,
	      "destroy() clears GameScene::scene");

	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::level = nullptr;

	return finish();
}
