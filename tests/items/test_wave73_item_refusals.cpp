// Wave 73 lane B: the item refusals closed in this wave, pinned.
//
// WHAT THIS PINS
//   * Heap: the TippedDart lost-darts re-drop, burn()'s content families
//     (MysteryMeat -> ChargrilledMeat, Dewdrop evaporates), freeze()'s
//     MysteryMeat -> FrozenCarpaccio, explode()'s Potion shatter on a real
//     level, the FOR_SALE title (Shopkeeper.sellPrice) and the CRYSTAL_CHEST
//     info classification (Ring/Wand), and the Guidebook journal pruning in
//     restoreFromBundle.
//   * RingOfForce::BrawlersStance::icon() returning BuffIndicator.DUEL_BRAWL.
//   * MissileWeapon/Dart/SpiritBow damage helpers that no longer refuse when
//     a hero exists (RingOfSharpshooting is ported) and Dart's Crossbow
//     branches.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Dewdrop.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/ChargrilledMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/FrozenCarpaccio.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/MysteryMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/Guidebook.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfForce.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Crossbow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingStone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/Dart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/TippedDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace darts = spdn::items::weapon::missiles::darts;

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

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: a w x h open floor (the shape every suite
// duplicates, since check_includes forbids `../` includes).
class Wave73TestLevel final : public spdn::levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave73TestLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) {
			tile = spdn::levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

protected:
	bool build() override {
		return true;
	}
	void createMobs() override {}
	void createItems() override {}
};

spd::Ref<Wave73TestLevel> g_level;
spd::Ref<spdn::actors::hero::Hero> g_hero;

void resetWorld() {
	spdn::actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	g_level = nullptr;
	g_hero = nullptr;
}

void makeWorld() {
	resetWorld();
	g_level = spd::makeRef<Wave73TestLevel>();
	g_level->open(13, 9);
	spdn::Dungeon::level = g_level;
	g_hero = spd::makeRef<spdn::actors::hero::Hero>();
	g_hero->pos = 1 + 1 * 13;
	spdn::Dungeon::hero = g_hero;
}

// A Dart subclass that reaching the protected static bow from a test is a
// deliberate, narrow seam (Java's field is protected too).
class TestDart : public darts::Dart {
public:
	static void setBow(const spd::Ref<items::Item>& b) {
		bow = b;
	}
	static spd::Ref<items::Item> getBow() {
		return bow;
	}
};

// ---------------------------------------------------------------------------
// Heap
// ---------------------------------------------------------------------------

void testHeapLostDartsRedrop() {
	resetWorld();
	darts::TippedDart::lostDarts = 2;

	items::Heap heap;
	heap.drop(spd::makeRef<items::Item>());

	checkEq(darts::TippedDart::lostDarts, 0,
	        "the lost-darts counter is cleared");
	checkEq(heap.size(), 2, "the lost darts are re-dropped as an extra stack");
	bool foundDart = false;
	for (const spd::Ref<items::Item>& i : heap.items) {
		if (i->isInstanceOf(
		        "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
		        "missiles.darts.Dart")) {
			foundDart = true;
			checkEq(i->quantity(), 2, "the re-dropped dart stack has quantity 2");
		}
	}
	check(foundDart, "the re-dropped item is a Dart");
}

void testHeapBurnContent() {
	resetWorld();
	items::Heap heap;
	heap.drop(spd::makeRef<items::food::MysteryMeat>());
	heap.drop(spd::makeRef<items::Dewdrop>());
	heap.drop(spd::makeRef<items::weapon::melee::Dagger>());

	heap.burn();

	checkEq(heap.size(), 2, "burn: dewdrop is gone, meat is replaced");
	bool meatCooked = false;
	bool dewdropGone = true;
	for (const spd::Ref<items::Item>& i : heap.items) {
		if (i->isInstanceOf(
		        "com.shatteredpixel.shatteredpixeldungeon.items.food."
		        "ChargrilledMeat")) {
			meatCooked = true;
		}
		if (i->isInstanceOf(
		        "com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop")) {
			dewdropGone = false;
		}
	}
	check(meatCooked, "burn: MysteryMeat becomes ChargrilledMeat");
	check(dewdropGone, "burn: Dewdrop evaporates");
}

void testHeapFreezeContent() {
	resetWorld();
	items::Heap heap;
	heap.drop(spd::makeRef<items::food::MysteryMeat>());
	heap.drop(spd::makeRef<items::weapon::melee::Dagger>());

	heap.freeze();

	checkEq(heap.size(), 2, "freeze keeps both entries");
	bool carpaccio = false;
	for (const spd::Ref<items::Item>& i : heap.items) {
		if (i->isInstanceOf(
		        "com.shatteredpixel.shatteredpixeldungeon.items.food."
		        "FrozenCarpaccio")) {
			carpaccio = true;
		}
	}
	check(carpaccio, "freeze: MysteryMeat becomes FrozenCarpaccio");
}

void testHeapExplodePotion() {
	makeWorld();
	items::Heap heap;
	heap.pos = 3;
	heap.drop(spd::makeRef<items::potions::PotionOfHealing>());

	heap.explode();

	checkEq(heap.size(), 0, "explode shatters the potion and empties the heap");
	resetWorld();
}

void testHeapTitleForSale() {
	resetWorld();
	items::Heap heap;
	heap.type = items::Heap::Type::FOR_SALE;
	heap.drop(spd::makeRef<items::weapon::melee::Dagger>());

	const std::string title = heap.title().str();
	check(title.find("dagger") != std::string::npos,
	      "a FOR_SALE title names the item");
}

void testHeapInfoCrystalChest() {
	resetWorld();
	items::Heap ringChest;
	ringChest.type = items::Heap::Type::CRYSTAL_CHEST;
	ringChest.drop(spd::makeRef<items::rings::RingOfForce>());
	const std::string ringInfo = ringChest.info().str();
	check(ringInfo.find("ring") != std::string::npos,
	      "a ring crystal chest says ring");

	items::Heap wandChest;
	wandChest.type = items::Heap::Type::CRYSTAL_CHEST;
	wandChest.drop(spd::makeRef<items::wands::WandOfMagicMissile>());
	const std::string wandInfo = wandChest.info().str();
	check(wandInfo.find("wand") != std::string::npos,
	      "a wand crystal chest says wand");
}

void testHeapRestoreGuidebookPruning() {
	resetWorld();

	items::Heap source;
	source.drop(spd::makeRef<items::journal::Guidebook>());
	spd::Bundle saved;
	source.storeInBundle(saved);

	// Page 0 unread: the guidebook survives the restore.
	spdn::journal::Document::unreadPage(
		spdn::journal::Document::ADVENTURERS_GUIDE, 0);
	items::Heap kept;
	kept.restoreFromBundle(saved);
	checkEq(kept.size(), 1, "an unread guidebook is restored");

	// Page 0 read: Java prunes the guidebook from the heap.
	spdn::journal::Document::readPage(
		spdn::journal::Document::ADVENTURERS_GUIDE, 0);
	items::Heap pruned;
	pruned.restoreFromBundle(saved);
	checkEq(pruned.size(), 0, "a read guidebook is pruned on restore");
	spdn::journal::Document::unreadPage(
		spdn::journal::Document::ADVENTURERS_GUIDE, 0);
}

// ---------------------------------------------------------------------------
// Rings
// ---------------------------------------------------------------------------

void testBrawlersStanceIcon() {
	items::rings::RingOfForce::BrawlersStance stance;
	stance.active = true;
	checkEq(stance.icon(), spdn::ui::BuffIndicator::DUEL_BRAWL,
	        "an active BrawlersStance shows the DUEL_BRAWL icon");
	stance.active = false;
	checkEq(stance.icon(), spdn::ui::BuffIndicator::NONE,
	        "an inactive BrawlersStance has no icon");
}

// ---------------------------------------------------------------------------
// Missiles
// ---------------------------------------------------------------------------

void testMissileMinMaxWithHero() {
	makeWorld();

	const spd::Ref<items::weapon::missiles::ThrowingStone> stone =
		spd::makeRef<items::weapon::missiles::ThrowingStone>();
	// RingOfSharpshooting is ported; with no ring equipped its bonus is 0,
	// so Java's 2*tier / 5*tier formulas are exact.
	checkEq(stone->min(), 2 * stone->tier, "missile min with a hero");
	checkEq(stone->max(), 5 * stone->tier, "missile max with a hero");

	resetWorld();
}

void testDartCrossbowBranches() {
	resetWorld();

	// No bow: the plain dart formulas.
	TestDart::setBow(nullptr);
	darts::Dart dart;
	checkEq(dart.min(0), 1, "dart min without a crossbow");
	checkEq(dart.max(0), 2, "dart max without a crossbow");

	// A Crossbow in hand: dartMin = 4+lvl, dartMax = 12+3*lvl. A TippedDart
	// short-circuits the ChargedShot hero lookup, so no hero is needed.
	const spd::Ref<spdn::items::weapon::melee::Crossbow> bow =
		spd::makeRef<spdn::items::weapon::melee::Crossbow>();
	TestDart::setBow(bow);
	darts::TippedDart tipped;
	checkEq(tipped.min(0), 4, "tipped dart min uses Crossbow::dartMin");
	checkEq(tipped.max(0), 12, "tipped dart max uses Crossbow::dartMax");
	checkEq(tipped.min(2), 6, "tipped dart min scales with level");
	checkEq(tipped.max(2), 16, "tipped dart max scales with level");

	TestDart::setBow(nullptr);
}

void testSpiritBowStatsWithHero() {
	makeWorld();

	spd::Ref<spdn::items::weapon::SpiritBow> bow =
		spd::makeRef<spdn::items::weapon::SpiritBow>();
	// RingOfSharpshooting contributes 0 (no ring); the hero level terms are
	// the port's real Hero state.
	const int expectedMin =
		spd::Math::max(0, 1 + g_hero->lvl / 5);
	const int expectedMax =
		spd::Math::max(0, 6 + static_cast<int>(
			static_cast<float>(g_hero->lvl) / 2.5f));
	checkEq(bow->min(0), expectedMin, "SpiritBow min with a hero");
	checkEq(bow->max(0), expectedMax, "SpiritBow max with a hero");

	resetWorld();
}

}  // namespace

int main() {
	testHeapLostDartsRedrop();
	testHeapBurnContent();
	testHeapFreezeContent();
	testHeapExplodePotion();
	testHeapTitleForSale();
	testHeapInfoCrystalChest();
	testHeapRestoreGuidebookPruning();
	testBrawlersStanceIcon();
	testMissileMinMaxWithHero();
	testDartCrossbowBranches();
	testSpiritBowStatsWithHero();

	if (g_failures == 0) {
		std::printf("test_wave73_item_refusals: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr,
	             "test_wave73_item_refusals: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
