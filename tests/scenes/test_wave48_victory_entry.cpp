// Wave 48 lane C: victory entry, badge display and the ranking items tab.
//
// WHAT THIS PINS
//  1. Badges::displayBadge() is headless-safe: with no scene it still unlocks
//     the badge and logs, and draws no banner.
//  2. Amulet::execute(END) enters AmuletScene through Game::switchScene with
//     the afterCreate callback: AmuletScene.noText = !showText,
//     Badges::validateVictory / validateChampion(challenges), Dungeon::saveAll
//     and Badges::saveGlobal all ran (badges.dat and the run save exist).
//  3. PixelScene::showBadge() in a live scene adds a BadgeBanner per live
//     badge, centred on the UI camera, and points WndJournal at its badge tab;
//     the banners die with their scene.
//  4. Belongings::bundleRestoring is true while a bundled item restores and is
//     cleared afterwards.
//  5. WndRanking's ItemsTab lays out the quickslot row (one slot per active
//     quickslot, Java's width formula) and the EscapeCrystal vault button.
//
// SEAMS AT THE TIME OF WRITING (all three are now closed)
//  * Item::restoreFromBundle no longer drops "quickslotpos": Wave 49 stashes
//    the slot while Belongings restores and applies it after adoption. The
//    ranking quickslot row below is still pinned through a directly prepared
//    Dungeon.quickslot rather than a restored save.
//  * WndJournal::badgesTabGlobal now forwards BadgesTab.global, so showBadge
//    can set the badge tab's local/global toggle (windows/WndJournal.h).
//  * AmuletScene.h's entry note is corrected: showAmuletScene() is real.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BadgeBanner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Amulet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/EscapeCrystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AmuletScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndRanking.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/ui/Component.h"
#include "game/com/watabou/utils/BitmapCache.h"
#include "game/com/watabou/utils/FileUtils.h"
#include "game/com/watabou/utils/Signal.h"

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace scenes = game::scenes;
namespace windows = game::windows;
namespace levels = game::levels;
namespace items = game::items;
namespace hero_ns = game::actors::hero;
namespace utils = game::utils;
namespace watabou = spd::game::com::watabou;

using game::Badges;
using game::Dungeon;
using game::GamesInProgress;
using game::QuickSlot;
using game::Rankings;
using game::SPDSettings;
using game::Statistics;
using hero_ns::Belongings;
using hero_ns::HeroClass;
using watabou::noosa::Game;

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

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	if (std::fabs(got - want) > 0.001f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// Captures GLog's dispatched lines (the update signal).
class GLogCapture : public watabou::utils::Signal<spd::String>::Listener {
public:
	std::vector<spd::String> lines;

	bool onSignal(const spd::String& t) override {
		lines.push_back(t);
		return false;
	}
};

// The badges atlas is the only asset showBadge needs; the headless HAL has no
// real asset loader, so the test provides a solid sheet of the right shape
// (BadgeBanner slices it into 16x16 frames). Every other asset keeps the
// absent-asset behaviour.
std::shared_ptr<watabou::noosa::Bitmap> testAssetLoader(
    const std::string& assetName) {
	if (assetName == game::Assets::Interfaces::BADGES) {
		return std::make_shared<watabou::noosa::Bitmap>(256, 256, 0xFF808080u);
	}
	return nullptr;
}

// Starts a fresh depth-1 run in `slot` (the real newGame() the save tests
// drive).
void installRun(int slot) {
	Dungeon::resetRun();
	GamesInProgress::slotStates.clear();
	GamesInProgress::curSlot = slot;
	GamesInProgress::selectedClass = HeroClass::WARRIOR;
	// The seed the full-run scene test uses: a starter floor already proven
	// to boot without hitting an unported branch.
	Dungeon::seed = 0x45C0DE;
	Dungeon::challenges = 0;
	Dungeon::newGame(HeroClass::WARRIOR);
}

// The first component of `g` whose top-left corner is (x, y), or null.
watabou::noosa::ui::Component* componentAt(watabou::noosa::Group& g, float x,
                                          float y) {
	for (int i = 0; i < g.length; ++i) {
		const spd::Ref<watabou::noosa::Gizmo> child = g.get(i);
		if (child == nullptr) continue;
		auto* const c =
		    static_cast<watabou::noosa::ui::Component*>(child.get());
		if (std::fabs(c->left() - x) < 0.001f &&
		    std::fabs(c->top() - y) < 0.001f) {
			return c;
		}
	}
	return nullptr;
}

// Section 4's item: records Belongings::bundleRestoring as seen from inside
// its own restore.
class ProbeItem : public items::Item {
public:
	static bool sawRestoring;
	static int restoreCount;

	void storeInBundle(spd::Bundle& bundle) const override {
		Item::storeInBundle(bundle);
	}

	void restoreFromBundle(spd::Bundle& bundle) override {
		sawRestoring = Belongings::bundleRestoring;
		restoreCount++;
		Item::restoreFromBundle(bundle);
	}

	const char* javaClassName() const override {
		return "com.wave48.test.ProbeItem";
	}
};

bool ProbeItem::sawRestoring = false;
int ProbeItem::restoreCount = 0;

const bool kProbeRegistered =
    SPD_REGISTER_CLASS("com.wave48.test.ProbeItem", ProbeItem);

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// The save layer: every slot/rankings/badges file lives under a scratch
	// dir. The badge test injects the one texture it draws.
	const std::filesystem::path saveDir =
	    std::filesystem::temp_directory_path() / "spd_wave48_victory_entry";
	std::filesystem::remove_all(saveDir);
	hal_stub_files_reset(saveDir.string().c_str());
	watabou::utils::FileUtils::setDefaultFileProperties(
	    watabou::utils::FileUtils::FileType::Local, spd::String(""));
	watabou::utils::BitmapCache::setLoader(&testAssetLoader);

	Dungeon::resetRun();
	GamesInProgress::slotStates.clear();
	Rankings::INSTANCE.unload();
	Badges::unload();
	Badges::loadGlobal();
	SPDSettings::customSeed("");
	Dungeon::customSeedText = spd::String("");
	Dungeon::daily = Dungeon::dailyReplay = false;
	Statistics::upgradesUsed = 0;
	Statistics::sneakAttacks = 0;

	Game game(&scenes::TitleScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(0.2f);

	// ================================= 1: badge display with no scene
	// Java's showBadge only draws when a scene exists; the unlock and the log
	// must still happen. No render yet, so Game::scene() is null.
	{
		check(Game::scene() == nullptr, "no scene before the first frame");

		auto capture = spd::makeRef<GLogCapture>();
		utils::GLog::update.add(capture);

		Statistics::upgradesUsed = 1;
		Badges::validateMageUnlock();

		check(Badges::isUnlocked(Badges::Badge::UNLOCK_MAGE),
		      "headless display still unlocks the badge");
		check(game::effects::BadgeBanner::showing.empty(),
		      "headless display draws no banner");
		check(!capture->lines.empty(),
		      "headless display still logs through GLog");

		utils::GLog::update.remove(capture);
	}

	// Bring up the title scene, then start a run.
	game.render();

	// ============================= 2: Amulet::execute(END) entry
	{
		installRun(2);
		check(Dungeon::hero != nullptr, "the run has a hero");

		// A live challenge so validateChampion has something to unlock.
		Dungeon::challenges = 1;
		// saveAll() does not clear a previous failure; start clean so the
		// check below is about this save.
		Dungeon::saveLoadError = spd::String("");

		auto amulet = spd::makeRef<items::Amulet>();
		amulet->execute(Dungeon::hero.get(), spd::String(items::Amulet::AC_END));

		check(Game::switchingScene(), "END requests the AmuletScene switch");
		// Java sets AmuletScene.noText synchronously in showAmuletScene(),
		// before Game applies the switch: noText = !showText.
		check(scenes::AmuletScene::noText,
		      "execute(END) sets AmuletScene.noText before the scene exists");

		game.render();

		auto* const scene = static_cast<scenes::AmuletScene*>(Game::scene());
		check(scene != nullptr, "AmuletScene boots from the item");
		check(scenes::AmuletScene::noText,
		      "showAmuletScene(false) sets AmuletScene.noText");
		check(scene != nullptr && scene->exitButton() != nullptr,
		      "the AmuletScene EXIT button exists");

		// The afterCreate callback: validateVictory + validateChampion.
		check(Badges::isUnlocked(Badges::Badge::VICTORY),
		      "afterCreate ran Badges::validateVictory");
		check(Badges::isUnlocked(Badges::Badge::CHAMPION_1),
		      "afterCreate ran Badges::validateChampion with the challenge");
		checkEq(static_cast<long long>(
		            game::effects::BadgeBanner::showing.size()),
		        2, "one banner per newly unlocked badge");

		// Dungeon::saveAll + Badges::saveGlobal.
		check(Dungeon::saveLoadError.isEmpty(),
		      "Dungeon::saveAll succeeded");
		check(GamesInProgress::gameExists(2),
		      "afterCreate saved the run");
		spd::Bundle badgeBundle;
		check(watabou::utils::FileUtils::bundleFromFile(
		          Badges::BADGES_FILE, badgeBundle),
		      "afterCreate wrote badges.dat");

		// ===================== 3: showBadge inside the live scene
		auto capture = spd::makeRef<GLogCapture>();
		utils::GLog::update.add(capture);

		const size_t before = game::effects::BadgeBanner::showing.size();
		Statistics::sneakAttacks = 10;
		Badges::validateRogueUnlock();

		check(Badges::isUnlocked(Badges::Badge::UNLOCK_ROGUE),
		      "a scene-live display unlocks the badge");
		check(game::effects::BadgeBanner::showing.size() == before + 1,
		      "a scene-live display adds one banner");

		// GLog dispatches the message, then a newline; find the message.
		const spd::String* lastMessage = nullptr;
		for (const spd::String& line : capture->lines) {
			if (line.startsWith("@@ ")) lastMessage = &line;
		}
		check(lastMessage != nullptr,
		      "the unlock is logged as a highlight");
		check(lastMessage != nullptr && lastMessage->contains("Rogue"),
		      "the log names the badge");
		checkEq(windows::WndJournal::last_index, 4,
		        "showBadge points the journal at the badge tab");

		// Java centres the whole banner row on the UI camera.
		auto* const uiCamera = scenes::PixelScene::uiCamera.get();
		check(uiCamera != nullptr, "the scene installed a UI camera");
		if (uiCamera != nullptr && !game::effects::BadgeBanner::showing.empty()) {
			const size_t n = game::effects::BadgeBanner::showing.size();
			auto* const first = game::effects::BadgeBanner::showing.front();
			check(first->camera() == uiCamera,
			      "the banner uses the UI camera");
			checkNear(first->x,
			          scenes::PixelScene::align(
			              uiCamera,
			              static_cast<float>(uiCamera->width / 2 - 8) -
			                  24.0f * static_cast<float>(n - 1)),
			          "the banner row is centred on the UI camera");
			if (n > 1) {
				auto* const second = game::effects::BadgeBanner::showing[1];
				checkNear(second->x - first->x, 48.0f,
				          "consecutive banners are 48px apart");
			}
		}

		utils::GLog::update.remove(capture);

		// Leaving the scene destroys its banners (the registry is cleared).
		Game::switchScene(&scenes::TitleScene::createScene);
		game.render();
		check(game::effects::BadgeBanner::showing.empty(),
		      "the scene teardown removes its banners");
	}

	// ===================== 4: Belongings::bundleRestoring lifecycle
	{
		Belongings belongings(nullptr);
		auto probe = spd::makeRef<ProbeItem>();
		belongings.backpack.items.add(probe);

		// The store side writes quickslotpos while the item is slotted.
		Dungeon::quickslot.reset();
		Dungeon::quickslot.setSlot(2, probe);

		spd::Bundle saved;
		belongings.storeInBundle(saved);

		Dungeon::quickslot.reset();
		ProbeItem::sawRestoring = false;
		ProbeItem::restoreCount = 0;

		belongings.restoreFromBundle(saved);

		check(ProbeItem::restoreCount == 1, "the probe restored once");
		check(ProbeItem::sawRestoring,
		      "bundleRestoring is true inside the item restore");
		check(!Belongings::bundleRestoring,
		      "bundleRestoring is cleared after the restore");
		checkEq(belongings.backpack.items.size(), 1,
		        "the backpack round-tripped its item");

		Dungeon::quickslot.reset();
	}

	// ===================== 5: WndRanking ItemsTab quickslot + vault
	{
		installRun(5);

		const spd::Ref<items::Item> crystal =
		    spd::makeRef<items::quest::EscapeCrystal>();
		Dungeon::hero->belongings.backpack.items.add(crystal);

		Dungeon::quickslot.reset();
		for (int i = 0; i < 5; i++) {
			Dungeon::quickslot.setSlot(
			    i, spd::makeRef<items::potions::PotionOfHealing>());
		}

		const spd::Ref<watabou::noosa::Group> tab =
		    windows::WndRanking::createItemsTab();
		check(tab != nullptr, "the items tab is built");

		// Java: slotWidth = min(28, (WIDTH - slotsActive + 1) / slotsActive)
		// with 5 active slots -> 22.2. WndRanking::WIDTH is private, so the
		// test spells its value (pinned at 115 by the ranking window tests).
		const float kTabWidth = 115.0f;
		const float slotWidth =
		    std::min(28.0f, (kTabWidth - 5 + 1) / 5.0f);

		int quickSlots = 0;
		for (int i = 0; i < tab->length; ++i) {
			const spd::Ref<watabou::noosa::Gizmo> child = tab->get(i);
			if (child == nullptr) continue;
			auto* const c =
			    static_cast<watabou::noosa::ui::Component*>(child.get());
			if (std::fabs(c->top() - 120.0f) < 0.001f) {
				// Java: slot.setRect(pos, 120, slotWidth, 23) followed by
				// PixelScene.align(slot), which snaps x to device pixels
				// (23.2 -> 23 at zoom 1). The width is not aligned.
				checkNear(c->left(),
				          scenes::PixelScene::align(
				              static_cast<float>(quickSlots) *
				              (slotWidth + 1.0f)),
				          "quickslot row x follows the width formula, aligned");
				checkNear(c->width(), slotWidth,
				          "quickslot row width follows the formula");
				quickSlots++;
			}
		}
		checkEq(quickSlots, 5, "one quickslot button per active quickslot");

		check(componentAt(*tab, 115.0f - 16.0f, 2.0f) != nullptr,
		      "the EscapeCrystal vault button is laid out");
	}

	Dungeon::resetRun();
	game.destroy();
	Rankings::INSTANCE.unload();
	Badges::unload();
	watabou::utils::BitmapCache::setLoader(nullptr);
	std::filesystem::remove_all(saveDir);

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("wave48_victory_entry: all %d checks passed\n", g_checks);
	return 0;
}
