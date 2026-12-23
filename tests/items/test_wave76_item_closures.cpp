// Wave 76 lane B: item refusals closed in this wave, pinned.
//
// WHAT THIS PINS
//   * ArcaneResin's WndBag selector logic: a Wand is selectable, a plain Item
//     is not, and onSelect() on a level-3 wand takes Java's "level_too_high"
//     early return without touching the resin stack.
//   * LiquidMetal's selector logic: a MissileWeapon is selectable, a Dart is
//     not, and onSelect( null ) is Java's cancelled selection (a no-op).
//   * Stylus::canInscribe()'s three gates (unknown, cursed, clean) and its
//     selector classification (Armor yes, anything else no).
//   * Viscosity::proc() attaching its ViscosityTracker and returning the
//     damage unchanged (no random draw in proc).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/ArcaneResin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/LiquidMetal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Stylus.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Viscosity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingStone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/Dart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace armor = spdn::items::armor;
namespace glyphs = spdn::items::armor::glyphs;
namespace missiles = spdn::items::weapon::missiles;
namespace wands = spdn::items::wands;

const char* const kViscosityTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity$"
	"ViscosityTracker";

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

// The smallest concrete Level: a w x h open floor (the shape every suite
// duplicates, since check_includes forbids `../` includes).
class Wave76TestLevel final : public spdn::levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave76TestLevel";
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

spd::Ref<Wave76TestLevel> g_level;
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
	g_level = spd::makeRef<Wave76TestLevel>();
	g_level->open(13, 9);
	spdn::Dungeon::level = g_level;
	g_hero = spd::makeRef<spdn::actors::hero::Hero>();
	g_hero->pos = 1 + 1 * 13;
	spdn::Dungeon::hero = g_hero;
}

// ---------------------------------------------------------------------------
// ArcaneResin
// ---------------------------------------------------------------------------

void testArcaneResinSelector() {
	const spd::Ref<items::ArcaneResin> resin =
		spd::makeRef<items::ArcaneResin>();
	const spd::Ref<wands::WandOfMagicMissile> wand =
		spd::makeRef<wands::WandOfMagicMissile>();
	wand->levelKnown = true;
	wand->cursedKnown = true;
	wand->curChargeKnown = true;

	check(resin->itemSelectable(*wand), "ArcaneResin selects a Wand");
	const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();
	check(!resin->itemSelectable(*plain),
	      "ArcaneResin does not select a plain Item");

	// A level-3 wand is over the cap: onSelect returns before curUser use.
	wand->level(3);
	const int before = resin->quantity();
	resin->onSelect(wand.get());
	checkEq(resin->quantity(), before,
	        "ArcaneResin keeps its stack for a level-3 wand");

	// Java's cancelled selection (WndBag passes null).
	resin->onSelect(nullptr);
}

// ---------------------------------------------------------------------------
// LiquidMetal
// ---------------------------------------------------------------------------

void testLiquidMetalSelector() {
	const spd::Ref<items::LiquidMetal> metal =
		spd::makeRef<items::LiquidMetal>();
	const spd::Ref<missiles::ThrowingStone> stone =
		spd::makeRef<missiles::ThrowingStone>();
	const spd::Ref<missiles::darts::Dart> dart =
		spd::makeRef<missiles::darts::Dart>();

	check(metal->itemSelectable(*stone),
	      "LiquidMetal selects a MissileWeapon");
	check(!metal->itemSelectable(*dart), "LiquidMetal skips a Dart");

	// Java's cancelled selection (WndBag passes null).
	metal->onSelect(nullptr);
}

// ---------------------------------------------------------------------------
// Stylus
// ---------------------------------------------------------------------------

void testStylusGatesAndSelector() {
	const spd::Ref<items::Stylus> stylus = spd::makeRef<items::Stylus>();
	const spd::Ref<armor::ClothArmor> cloth = spd::makeRef<armor::ClothArmor>();

	check(!stylus->canInscribe(*cloth),
	      "Stylus refuses an armor whose curse is unknown");
	cloth->cursedKnown = true;
	check(stylus->canInscribe(*cloth), "Stylus accepts a known clean armor");
	cloth->cursed = true;
	check(!stylus->canInscribe(*cloth), "Stylus refuses a cursed armor");
	cloth->cursed = false;

	check(stylus->itemSelectable(*cloth), "Stylus selects an Armor");
	const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();
	check(!stylus->itemSelectable(*plain),
	      "Stylus does not select a plain Item");

	// Java's cancelled selection (WndBag passes null).
	stylus->onSelect(nullptr);
}

// ---------------------------------------------------------------------------
// Viscosity
// ---------------------------------------------------------------------------

void testViscosityProcAttachesTracker() {
	makeWorld();

	const spd::Ref<armor::ClothArmor> cloth = spd::makeRef<armor::ClothArmor>();
	const spd::Ref<glyphs::Viscosity> glyph = spd::makeRef<glyphs::Viscosity>();

	const int out = glyph->proc(*cloth, *g_hero, *g_hero, 7);
	checkEq(out, 7, "Viscosity::proc returns the damage unchanged");
	check(g_hero->buff(kViscosityTracker) != nullptr,
	      "Viscosity::proc attaches ViscosityTracker");

	resetWorld();
}

}  // namespace

int main() {
	testArcaneResinSelector();
	testLiquidMetalSelector();
	testStylusGatesAndSelector();
	testViscosityProcAttachesTracker();

	if (g_failures == 0) {
		std::printf("test_wave76_item_closures: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr,
	             "test_wave76_item_closures: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
