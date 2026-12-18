// Wave 49 lane A: quickslot restore through Belongings and the journal badge
// tab.
//
// WHAT THIS PINS
//  1. A Belongings bundle round-trip restores every saved "quickslotpos" with
//     the adopted item's identity: backpack items and the equipped weapon land
//     in their saved slots, unsaved slots stay empty, and the restore leaves
//     Belongings::bundleRestoring cleared.
//  2. The hint is only consumed while Belongings restores: restoring an item
//     directly (the split()/duplicate() shape) never touches
//     Dungeon::quickslot and leaves no hint stashed.
//  3. Dungeon::loadGame's order -- quickslot.reset(), restorePlaceholders(),
//     then the hero restore -- lets a saved real item replace the placeholder
//     a used-up stack left in the same slot.
//  4. A full run round-trips through Dungeon::saveAll()/loadGame() with the
//     quickslot layout (backpack item, equipped weapon, another backpack item)
//     intact.
//  5. WndJournal::badgesTabGlobal forwards WndJournal.BadgesTab.global, and
//     PixelScene::showBadge selects the overall tab for a non-local badge and
//     the this-run tab for a local one (PixelScene.java:402-403).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BadgeBanner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/VelvetPouch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/BitmapCache.h"
#include "game/com/watabou/utils/FileUtils.h"

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace scenes = game::scenes;
namespace windows = game::windows;
namespace items = game::items;
namespace hero_ns = game::actors::hero;
namespace watabou = spd::game::com::watabou;

using game::Badges;
using game::Dungeon;
using game::GamesInProgress;
using game::SPDSettings;
using hero_ns::Belongings;
using hero_ns::HeroClass;
using watabou::noosa::Game;

namespace {

// The dotted Java class names the Belongings lookup needs (-fno-rtti).
const char* const kFood =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Food";
const char* const kThrowingStone =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"ThrowingStone";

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

// The badges atlas is the only asset showBadge draws; the headless HAL has no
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

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// The save layer: every slot/badges file lives under a scratch dir. The
	// badge section injects the one texture it draws.
	const std::filesystem::path saveDir =
	    std::filesystem::temp_directory_path() / "spd_wave49_quickslot_restore";
	std::filesystem::remove_all(saveDir);
	hal_stub_files_reset(saveDir.string().c_str());
	watabou::utils::FileUtils::setDefaultFileProperties(
	    watabou::utils::FileUtils::FileType::Local, spd::String(""));
	watabou::utils::BitmapCache::setLoader(&testAssetLoader);

	Dungeon::resetRun();
	GamesInProgress::slotStates.clear();
	Badges::unload();
	Badges::loadGlobal();
	SPDSettings::customSeed("");
	Dungeon::customSeedText = spd::String("");
	Dungeon::daily = Dungeon::dailyReplay = false;

	// ============ 1: Belongings round-trip restores the quickslot layout
	{
		Dungeon::quickslot.reset();
		Belongings belongings(nullptr);

		const spd::Ref<items::Item> potion =
		    spd::makeRef<items::potions::PotionOfHealing>();
		const spd::Ref<items::weapon::melee::WornShortsword> sword =
		    spd::makeRef<items::weapon::melee::WornShortsword>();
		const spd::Ref<items::bags::VelvetPouch> pouch =
		    spd::makeRef<items::bags::VelvetPouch>();
		const spd::Ref<items::Item> scroll =
		    spd::makeRef<items::scrolls::ScrollOfIdentify>();
		pouch->items.add(scroll);
		belongings.backpack.items.add(potion);
		belongings.backpack.items.add(pouch);
		belongings.weapon_ = sword;

		// The store side writes "quickslotpos" for items the bar holds.
		Dungeon::quickslot.setSlot(2, potion);
		Dungeon::quickslot.setSlot(4, scroll);
		Dungeon::quickslot.setSlot(5, sword);

		spd::Bundle saved;
		belongings.storeInBundle(saved);

		Dungeon::quickslot.reset();
		belongings.restoreFromBundle(saved);

		check(!Belongings::bundleRestoring,
		      "bundleRestoring is cleared after the restore");
		checkEq(belongings.backpack.items.size(), 2,
		        "the backpack round-tripped its items");

		const spd::Ref<items::Item> restoredPotion =
		    belongings.backpack.items.get(0);
		const spd::Ref<items::Item> restoredSword = belongings.weapon();
		check(restoredPotion != potion,
		      "the restore rebuilt the item instead of reusing the saved one");
		check(Dungeon::quickslot.getItem(2) == restoredPotion,
		      "the backpack item is back in its saved slot");
		check(Dungeon::quickslot.getItem(5) == restoredSword,
		      "the equipped weapon is back in its saved slot");

		// A bag's contents are adopted by the nested bag; the flattened
		// walk must still find the hinted item.
		const spd::Ref<items::Item> restoredPouch =
		    belongings.backpack.items.get(1);
		check(restoredPouch->isInstanceOf(
		          "com.shatteredpixel.shatteredpixeldungeon.items.bags."
		          "VelvetPouch"),
		      "the nested bag round-tripped");
		const spd::Ref<items::Item> restoredScroll =
		    static_cast<items::bags::Bag*>(restoredPouch.get())
		        ->items.get(0);
		check(Dungeon::quickslot.getItem(4) == restoredScroll,
		      "an item inside a nested bag is back in its saved slot");

		check(Dungeon::quickslot.getItem(0) == nullptr,
		      "an unsaved slot stays empty (0)");
		check(Dungeon::quickslot.getItem(3) == nullptr,
		      "an unsaved slot stays empty (3)");
	}

	// ========== 2: the hint is ignored outside a Belongings restore
	{
		Dungeon::quickslot.reset();
		const spd::Ref<items::Item> potion =
		    spd::makeRef<items::potions::PotionOfHealing>();
		Dungeon::quickslot.setSlot(4, potion);

		// split()/duplicate() store the item and restore a copy from it.
		spd::Bundle copy;
		potion->storeInBundle(copy);
		Dungeon::quickslot.reset();

		const spd::Ref<items::Item> dupe =
		    spd::makeRef<items::potions::PotionOfHealing>();
		dupe->restoreFromBundle(copy);

		check(Dungeon::quickslot.getItem(4) == nullptr,
		      "a hint restored outside Belongings leaves the quickslot "
		      "alone");
		checkEq(dupe->takeQuickslotHint(), -1,
		        "no hint was stashed outside the restore");
		checkEq(dupe->quantity(), 1, "the item itself still restored");
	}

	// ============ 3: load order -- placeholder first, real item wins the slot
	{
		// Dungeon::loadGame: quickslot.reset(); restorePlaceholders(); then
		// the hero restore. A saved real item must win its slot over the
		// placeholder a used-up stack left there.
		Dungeon::quickslot.reset();
		Belongings belongings(nullptr);
		const spd::Ref<items::Item> potion =
		    spd::makeRef<items::potions::PotionOfHealing>();
		belongings.backpack.items.add(potion);
		Dungeon::quickslot.setSlot(1, potion);
		spd::Bundle belongingsBundle;
		belongings.storeInBundle(belongingsBundle);

		// The placeholder half of the same save: a zero-quantity stack.
		const spd::Ref<items::Item> placeholder =
		    spd::makeRef<items::potions::PotionOfHealing>();
		placeholder->quantity(0);
		Dungeon::quickslot.reset();
		Dungeon::quickslot.setSlot(1, placeholder);
		spd::Bundle placeholders;
		Dungeon::quickslot.storePlaceholders(placeholders);

		Dungeon::quickslot.reset();
		Dungeon::quickslot.restorePlaceholders(placeholders);
		check(Dungeon::quickslot.isPlaceholder(1),
		      "the placeholder was restored first");

		belongings.restoreFromBundle(belongingsBundle);
		check(!Dungeon::quickslot.isPlaceholder(1),
		      "the real item replaced its placeholder");
		check(Dungeon::quickslot.getItem(1) ==
		          belongings.backpack.items.get(0),
		      "the real item is in the saved slot");
	}

	// ================= 4: a full run survives saveAll()/loadGame()
	{
		installRun(7);
		check(Dungeon::hero != nullptr, "the run has a hero");

		// initHero already quickslotted one starter item (the warrior's
		// throwing stones at slot 0; the waterskin may take the next slot).
		check(Dungeon::quickslot.getItem(0) != nullptr,
		      "initHero quickslots the warrior's throwing stones");

		const spd::Ref<items::Item> sword =
		    Dungeon::hero->belongings.weapon();
		check(sword != nullptr, "the warrior has a weapon");
		Dungeon::quickslot.setSlot(3, sword);

		const spd::Ref<items::Item> food =
		    Dungeon::hero->belongings.getItem(kFood);
		check(food != nullptr, "the warrior carries food");
		Dungeon::quickslot.setSlot(5, food);

		// The game loop stamps Game.realTime every frame; a headless test
		// drives no loop, so set it before saveAll() reads it.
		Game::realTime = 123456789;
		Dungeon::saveAll();
		check(Dungeon::saveLoadError.isEmpty(), "saveAll succeeded");

		Dungeon::quickslot.reset();
		Dungeon::resetRun();
		Dungeon::loadGame(7);

		check(Dungeon::hero != nullptr, "loadGame restores the hero");
		check(!Belongings::bundleRestoring,
		      "the hero restore cleared bundleRestoring");

		const spd::Ref<items::Item> stones =
		    Dungeon::hero->belongings.getItem(kThrowingStone);
		check(stones != nullptr, "the throwing stones are back in the bag");
		check(Dungeon::quickslot.getItem(0) == stones,
		      "the throwing stones are back in slot 0");
		check(Dungeon::quickslot.getItem(3) ==
		          spd::Ref<items::Item>(Dungeon::hero->belongings.weapon()),
		      "the weapon is back in slot 3");
		check(Dungeon::quickslot.getItem(5) ==
		          Dungeon::hero->belongings.getItem(kFood),
		      "the food is back in slot 5");
		check(Dungeon::quickslot.getItem(4) == nullptr,
		      "an empty slot stays empty");
	}

	// ============ 5: the badge tab's global flag and showBadge plumbing
	{
		Game game(&scenes::TitleScene::createScene, 480, 320);
		game.create();
		game.setFrameDelta(0.2f);
		game.render();
		check(scenes::PixelScene::uiCamera != nullptr,
		      "the title scene installed the UI camera");
		check(!windows::WndJournal::badgesTabGlobal(),
		      "the badge tab starts on the this-run tab");

		windows::WndJournal::badgesTabGlobal(true);
		check(windows::WndJournal::badgesTabGlobal(),
		      "the accessor forwards the global flag");

		const std::size_t before = game::effects::BadgeBanner::showing.size();
		scenes::PixelScene::showBadge(Badges::Badge::UNLOCK_MAGE);
		check(Badges::badgeType(Badges::Badge::UNLOCK_MAGE) ==
		          Badges::BadgeType::LOCAL,
		      "UNLOCK_MAGE is a local badge");
		check(!windows::WndJournal::badgesTabGlobal(),
		      "a local badge selects the this-run tab");
		check(game::effects::BadgeBanner::showing.size() == before + 1,
		      "the badge banner was added to the scene");
		checkEq(windows::WndJournal::last_index, 4,
		        "showBadge points the journal at the badge tab");

		scenes::PixelScene::showBadge(Badges::Badge::GAMES_PLAYED_1);
		check(Badges::badgeType(Badges::Badge::GAMES_PLAYED_1) ==
		          Badges::BadgeType::GLOBAL,
		      "GAMES_PLAYED_1 is a global badge");
		check(windows::WndJournal::badgesTabGlobal(),
		      "a global badge selects the overall tab");

		game.destroy();
	}

	Dungeon::resetRun();
	Badges::unload();
	watabou::utils::BitmapCache::setLoader(nullptr);
	std::filesystem::remove_all(saveDir);

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("wave49_quickslot_restore: all %d checks passed\n", g_checks);
	return 0;
}
