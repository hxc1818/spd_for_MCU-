// Wave 70 lane B tests: two consumable tails.
//
// WHAT THIS PINS
//  1. PotionOfPurity::apply on a Ref-owned hero: GLog.w("protected"), the
//     BlobImmunity buff prolonged to BlobImmunity.DURATION, the SpellSprite
//     call (a no-op headless), and identify().
//  2. ScrollOfRemoveCurse is a real InventoryScroll: the instance/message
//     chain, preferredBag = Belongings$Backpack, and doRead()'s selector path
//     driven through InventoryScroll::setSelectItemHookForTest(): an
//     unidentified scroll is identified and detached from the backpack, then
//     onSelect(item) dispatches to onItemSelected() (uncurse + GLog).
//
// SEAMS not exercised here: the WndBag/WndOptions UI itself (it needs a live
// scene) and the sprite VFX (there is no sprite headless).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/BlobImmunity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfPurity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/InventoryScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Signal.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace messages = spdn::messages;
namespace potions = items::potions;
namespace scenes = spdn::scenes;
namespace scrolls = items::scrolls;
namespace utils = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	"ScrollOfRemoveCurse";
const char* const kInventoryScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.InventoryScroll";
const char* const kScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kBlobImmunity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.BlobImmunity";
const char* const kBackpack =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$Backpack";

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

// Records GLog lines so the protected/cleansed messages can be pinned.
class LogCapture : public utils::Signal<spd::String>::Listener {
public:
	std::vector<std::string> lines;

	bool onSignal(const spd::String& line) override {
		lines.push_back(line.str());
		return false;
	}

	bool contains(const std::string& needle) const {
		for (const std::string& line : lines) {
			if (line.find(needle) != std::string::npos) return true;
		}
		return false;
	}
};

// Exposes Item's protected statics so curUser/curItem are cleared between
// cases.
class ItemStaticsProbe : public items::Item {
public:
	static void clear() {
		curUser = nullptr;
		curItem = nullptr;
	}
};

// Exposes InventoryScroll's protected preferredBag field.
class BagProbe : public scrolls::ScrollOfRemoveCurse {
public:
	const spd::Class* bag() const { return preferredBag; }
};

// Installed as the selector hook; onSelect() is then driven by the test.
scrolls::InventoryScroll* g_selector = nullptr;

void captureSelector(scrolls::InventoryScroll& selector) {
	g_selector = &selector;
}

// A blank world around each case: no hero, no scene, no item statics.
struct WorldScope {
	spd::Ref<heroes::Hero> oldHero;

	WorldScope() : oldHero(spdn::Dungeon::hero) {
		actors::Actor::clear();
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::quickslot.reset();
		scenes::GameScene::scene = nullptr;
		ItemStaticsProbe::clear();
		g_selector = nullptr;
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::quickslot.reset();
		scenes::GameScene::scene = nullptr;
		ItemStaticsProbe::clear();
		scrolls::InventoryScroll::setSelectItemHookForTest(nullptr);
		g_selector = nullptr;
	}
};

// ---------------------------------------------------------------------------
// 1. PotionOfPurity::apply
// ---------------------------------------------------------------------------

void testPurityApply() {
	WorldScope world;
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->HP = hero->HT;
	spdn::Dungeon::hero = hero;

	const spd::Ref<LogCapture> log = spd::makeRef<LogCapture>();
	spdn::utils::GLog::update.add(log);

	potions::PotionOfPurity potion;
	potion.apply(hero.get());

	check(potion.levelKnown, "apply(): identify() sets levelKnown");
	check(potion.cursedKnown, "apply(): identify() sets cursedKnown");
	check(log->contains(
	          messages::Messages::get(potion.messageClass(), "protected").str()),
	      "apply(): GLog.w prints the protected message");

	const spd::Ref<buffs::Buff> immunity = hero->buff(kBlobImmunity);
	check(immunity != nullptr, "apply(): BlobImmunity is attached");
	if (immunity != nullptr) {
		checkNear(immunity->cooldown(), buffs::BlobImmunity::DURATION,
		          "apply(): BlobImmunity is prolonged for DURATION");
	}

	spdn::utils::GLog::update.remove(log);
}

// ---------------------------------------------------------------------------
// 2. ScrollOfRemoveCurse's real InventoryScroll identity
// ---------------------------------------------------------------------------

void testRemoveCurseIdentity() {
	scrolls::ScrollOfRemoveCurse scroll;

	check(scroll.isInstanceOf(kName), "isInstanceOf itself");
	check(scroll.isInstanceOf(kInventoryScroll),
	      "isInstanceOf InventoryScroll");
	check(scroll.isInstanceOf(kScroll), "isInstanceOf Scroll");
	check(scroll.isInstanceOf(kItem), "isInstanceOf Item");

	const messages::MessageClass* c = scroll.messageClass();
	check(c != nullptr && std::string(c->name) == kName,
	      "chain: ScrollOfRemoveCurse");
	if (c != nullptr) c = c->superclass;
	check(c != nullptr && std::string(c->name) == kInventoryScroll,
	      "chain: InventoryScroll");
	if (c != nullptr) c = c->superclass;
	check(c != nullptr && std::string(c->name) == kScroll, "chain: Scroll");
	if (c != nullptr) c = c->superclass;
	check(c != nullptr && std::string(c->name) == kItem, "chain: Item");

	const BagProbe probe;
	const spd::Class* const bag = probe.bag();
	check(bag != nullptr, "preferredBag resolves");
	if (bag != nullptr) {
		check(std::string(bag->name) == kBackpack,
		      "preferredBag is Belongings$Backpack");
	}

	check(!scroll.bones, "bones stays false (no initializer)");
}

// ---------------------------------------------------------------------------
// 3. doRead's selector path
// ---------------------------------------------------------------------------

void testRemoveCurseSelectorPath() {
	WorldScope world;
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->pos = 40;
	hero->HP = hero->HT;
	spdn::Dungeon::hero = hero;
	actors::Actor::add(hero);

	const spd::Ref<scrolls::ScrollOfRemoveCurse> scroll =
		spd::makeRef<scrolls::ScrollOfRemoveCurse>();
	hero->belongings.backpack.items.add(scroll);

	const spd::Ref<items::weapon::melee::Dagger> dagger =
		spd::makeRef<items::weapon::melee::Dagger>();
	dagger->cursed = true;
	dagger->cursedKnown = true;
	dagger->levelKnown = true;

	const spd::Ref<LogCapture> log = spd::makeRef<LogCapture>();
	spdn::utils::GLog::update.add(log);

	scrolls::InventoryScroll::setSelectItemHookForTest(&captureSelector);
	scroll->execute(hero.get(), scroll->defaultAction());

	check(scroll->isKnown(), "doRead identifies the scroll");
	check(!hero->belongings.backpack.contains(scroll.get()),
	      "doRead detaches the scroll from the backpack");
	check(g_selector != nullptr, "doRead opens the item selector");
	if (g_selector != nullptr) {
		check(g_selector->textPrompt().equals(
		          messages::Messages::get(scroll->messageClass(), "inv_title")),
		      "selector prompt is inv_title");
		check(g_selector->itemSelectable(*dagger),
		      "selector offers the cursed dagger");
		g_selector->onSelect(dagger.get());
	}

	check(!dagger->cursed,
	      "selector onSelect dispatches to onItemSelected (uncurse)");
	check(log->contains(messages::Messages::get(scroll->messageClass(),
	                                           "cleansed")
	                        .str()),
	      "onItemSelected logs the cleansed message");

	spdn::utils::GLog::update.remove(log);
}

}  // namespace

int main() {
	testPurityApply();
	testRemoveCurseIdentity();
	testRemoveCurseSelectorPath();

	if (g_failures == 0) {
		std::printf("test_wave70_consumables: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave70_consumables: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
