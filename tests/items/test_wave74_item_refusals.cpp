// Wave 74 lane B: the item refusals closed in this wave, pinned.
//
// WHAT THIS PINS
//   * Tomahawk::minBleed()/maxBleed() with a hero (RingOfSharpshooting's real
//     bonus lookup; no ring equipped -> the plain 3/6 values).
//   * Shuriken$ShurikenInstantTracker::tintIcon() hardlighting the icon.
//   * Food::satisfy() attaching Hunger, MeatPie's WellFed on top,
//     PhantomMeat's Invisibility + heal, SupplyRation's direct heal.
//   * BrokenSeal::affixToArmor()'s real attach path (no glyph on either side):
//     the armor ends up carrying the seal.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/WellFed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/MeatPie.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/PhantomMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/SupplyRation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Shuriken.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Tomahawk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/noosa/Image.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace food = spdn::items::food;
namespace missiles = spdn::items::weapon::missiles;

const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
const char* const kWellFed =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.WellFed";
const char* const kInvisibility =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility";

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
	const float diff = got > want ? got - want : want - got;
	if (diff > 0.0005f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// The smallest concrete Level: a w x h open floor (the shape every suite
// duplicates, since check_includes forbids `../` includes).
class Wave74TestLevel final : public spdn::levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave74TestLevel";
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

spd::Ref<Wave74TestLevel> g_level;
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
	g_level = spd::makeRef<Wave74TestLevel>();
	g_level->open(13, 9);
	spdn::Dungeon::level = g_level;
	g_hero = spd::makeRef<spdn::actors::hero::Hero>();
	g_hero->pos = 1 + 1 * 13;
	spdn::Dungeon::hero = g_hero;
}

// ---------------------------------------------------------------------------
// Missiles
// ---------------------------------------------------------------------------

void testTomahawkBleedWithHero() {
	makeWorld();

	missiles::Tomahawk tomahawk;
	// tier 4, level 0, no ring: 3 + 0/2 and 6 + 0.
	checkNear(tomahawk.minBleed(), 3.0f, "Tomahawk minBleed with a hero");
	checkNear(tomahawk.maxBleed(), 6.0f, "Tomahawk maxBleed with a hero");

	// The level-taking overloads are the plain formulas.
	checkNear(tomahawk.minBleed(4), 5.0f, "Tomahawk minBleed(4)");
	checkNear(tomahawk.maxBleed(4), 10.0f, "Tomahawk maxBleed(4)");

	resetWorld();
}

void testShurikenTintIcon() {
	spd::game::com::watabou::noosa::Image icon;
	const spd::Ref<missiles::Shuriken::ShurikenInstantTracker>
		tracker = spd::makeRef<missiles::Shuriken::ShurikenInstantTracker>();
	tracker->tintIcon(icon);
	checkNear(icon.rm, 0.6f, "tintIcon hardlights red");
	checkNear(icon.gm, 0.6f, "tintIcon hardlights green");
	checkNear(icon.bm, 0.6f, "tintIcon hardlights blue");
}

// ---------------------------------------------------------------------------
// Food
// ---------------------------------------------------------------------------

void testFoodSatisfyAttachesHunger() {
	makeWorld();

	const spd::Ref<food::Food> ration = spd::makeRef<food::Food>();
	ration->satisfy(g_hero.get());
	check(g_hero->buff(kHunger) != nullptr,
	      "Food::satisfy attaches Hunger");

	resetWorld();
}

void testMeatPieWellFed() {
	makeWorld();

	const spd::Ref<food::MeatPie> pie = spd::makeRef<food::MeatPie>();
	pie->satisfy(g_hero.get());
	check(g_hero->buff(kHunger) != nullptr, "MeatPie feeds Hunger");
	check(g_hero->buff(kWellFed) != nullptr, "MeatPie attaches WellFed");

	resetWorld();
}

void testPhantomMeat() {
	makeWorld();
	g_hero->HP = 5;

	const spd::Ref<food::PhantomMeat> meat =
		spd::makeRef<food::PhantomMeat>();
	meat->effect(g_hero.get());
	check(g_hero->buff(kInvisibility) != nullptr,
	      "PhantomMeat attaches Invisibility");
	checkEq(g_hero->HP, 10, "PhantomMeat heals a quarter of max HP");

	resetWorld();
}

void testSupplyRationHeal() {
	makeWorld();
	g_hero->HP = 5;

	const spd::Ref<food::SupplyRation> ration =
		spd::makeRef<food::SupplyRation>();
	ration->satisfy(g_hero.get());
	checkEq(g_hero->HP, 10, "SupplyRation heals 5");

	resetWorld();
}

// ---------------------------------------------------------------------------
// BrokenSeal
// ---------------------------------------------------------------------------

void testBrokenSealAffix() {
	makeWorld();

	const spd::Ref<items::BrokenSeal> seal =
		spd::makeRef<items::BrokenSeal>();
	const spd::Ref<items::armor::ClothArmor> armor =
		spd::makeRef<items::armor::ClothArmor>();
	armor->cursedKnown = true;

	seal->affixToArmor(armor.get(), armor.get());
	check(armor->seal == seal, "affixToArmor puts the seal on the armor");

	resetWorld();
}

}  // namespace

int main() {
	testTomahawkBleedWithHero();
	testShurikenTintIcon();
	testFoodSatisfyAttachesHunger();
	testMeatPieWellFed();
	testPhantomMeat();
	testSupplyRationHeal();
	testBrokenSealAffix();

	if (g_failures == 0) {
		std::printf("test_wave74_item_refusals: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr,
	             "test_wave74_item_refusals: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
