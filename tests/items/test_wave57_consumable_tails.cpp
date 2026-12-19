// Wave 57 lane B tests: consumable tails.
//
// WHAT THIS PINS (each case runs in a fixed-seed world)
//  1. BlobImmunity::immunities() exposes Java's full list, now that every blob
//     it names has a C++ class (EternalFire, FireBlob and VaultFlameTraps
//     included).
//  2. PotionOfPurity::shatter's blob sweep: the PathFinder flood over
//     not(solid) with DISTANCE clears every affected blob inside the radius
//     (two blobs: Fire and ToxicGas), keeps a blob outside the radius, and
//     leaves a non-affected blob (WellWater) alone.
//  3. PotionOfMastery's selector flow: the itemSelectable() predicate and the
//     onSelect(Item) callback (the potion is detached, the weapon is flagged).
//  4. ScrollOfRemoveCurse's Degrade tail: onItemSelected() uncurses the item
//     and detaches an attached Degrade buff.
//
// SEAMS (not exercised here): the window/selector UI itself (WndBag,
// CellSelector) needs a live scene; the callback bodies above are the real
// logic behind it.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Foliage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/BlobImmunity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Degrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfPurity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfMastery.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"
#include "hal_stub.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace blobs = actors::blobs;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace potions = items::potions;
namespace exoticPotions = potions::exotic;
namespace scrolls = items::scrolls;
namespace scenes = spdn::scenes;
namespace utils = spd::game::com::watabou::utils;

const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kFoliage =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Foliage";
const char* const kEternalFire =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"MagicalFireRoom$EternalFire";
const char* const kFireBlob =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$FireAbility$"
	"FireBlob";
const char* const kVaultFlameTraps =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.VaultFlameTraps";
const char* const kDegrade =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Degrade";

// One fixed seed for every case (the potion tails draw Random.Float()).
constexpr int64_t kSeed = 0x5757B;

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

// The smallest concrete Level: a w x h open floor with explicit boolean maps.
class Wave57TestLevel final : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave57TestLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}

	void open(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) {
			tile = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
		const size_t n = map.size();
		heroFOV.assign(n, 0);
		mapped.assign(n, 0);
		discoverable.assign(n, 0);
	}
};

actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// Clears Item's static curUser/curItem borrows between cases.
class ItemStaticsProbe : public items::Item {
public:
	static void clear() {
		curUser = nullptr;
		curItem = nullptr;
	}
};

// A blank world around each case: fresh scheduler, level, hero and statics,
// with a fixed-seed Random generator on top of the stack.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<heroes::Hero> oldHero;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level), oldHero(spdn::Dungeon::hero) {
		actors::Actor::clear();
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::quickslot.reset();
		scenes::GameScene::scene = nullptr;
		ItemStaticsProbe::clear();
		utils::Random::resetGenerators();
		utils::Random::pushGenerator(kSeed);
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::quickslot.reset();
		scenes::GameScene::scene = nullptr;
		ItemStaticsProbe::clear();
		utils::Random::resetGenerators();
	}
};

spd::Ref<Wave57TestLevel> installLevel(int w = 9, int h = 9) {
	const spd::Ref<Wave57TestLevel> level = spd::makeRef<Wave57TestLevel>();
	level->open(w, h);
	spdn::Dungeon::level = level;
	utils::PathFinder::setMapSize(w, h);
	return level;
}

spd::Ref<heroes::Hero> installHero(int32_t cell) {
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->pos = cell;
	hero->HP = hero->HT;
	spdn::Dungeon::hero = hero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	actors::Actor::add(hero);
	return hero;
}

// Puts a real blob in the level's map, keyed by its registry entry.
template <class T>
spd::Ref<T> seedBlob(levels::Level& level, const char* javaName, int32_t cell,
                     int32_t amount) {
	const spd::Class* const cls = spd::findClass(javaName);
	check(cls != nullptr, "blob class is registered");
	spd::Ref<T> blob;
	if (cls != nullptr) {
		blob = std::static_pointer_cast<T>(level.blobs.get(cls));
	}
	if (blob == nullptr) {
		blob = spd::makeRef<T>();
	}
	blob->seed(level, cell, amount);
	if (cls != nullptr) {
		level.blobs.put(cls, blob);
	}
	return blob;
}

// Exposes Item's protected statics for the selector callback.
class MasteryProbe : public exoticPotions::PotionOfMastery {
public:
	static void setCurItem(spd::Ref<items::Item> item) {
		curItem = std::move(item);
	}
	static spd::Ref<items::Item> curItemRef() { return curItem; }
};

// ---------------------------------------------------------------------------
// 1. BlobImmunity's list
// ---------------------------------------------------------------------------

void testBlobImmunityList() {
	buffs::BlobImmunity immunity;
	const spd::ArrayList<spd::String> list = immunity.immunities();
	check(list.size() > 0, "immunities() is not empty");
	check(list.contains(spd::String(kFire)), "lists Fire");
	check(list.contains(spd::String(kToxicGas)), "lists ToxicGas");
	check(list.contains(spd::String(kEternalFire)), "lists EternalFire");
	check(list.contains(spd::String(kFireBlob)), "lists Tengu's FireBlob");
	check(list.contains(spd::String(kVaultFlameTraps)),
	      "lists VaultFlameTraps");
	check(!list.contains(spd::String(kFoliage)),
	      "does not list the harmless Foliage");

	// A fresh copy every call, like Java's new HashSet<>(immunities).
	const spd::ArrayList<spd::String> again = immunity.immunities();
	checkEq(again.size(), list.size(), "immunities() returns the whole list");
}

// ---------------------------------------------------------------------------
// 2. The purity blob sweep
// ---------------------------------------------------------------------------

void testPuritySweep() {
	WorldScope world;
	const spd::Ref<Wave57TestLevel> level = installLevel();

	constexpr int32_t centre = 40;  // (4,4)
	constexpr int32_t near1 = 41;   // (5,4) distance 1
	constexpr int32_t near2 = 30;   // (3,3) distance 2
	constexpr int32_t far = 45;     // (0,5) distance 5 > DISTANCE
	constexpr int32_t untouched = 39;  // (4,3) adjacent

	const spd::Ref<blobs::Fire> fire =
		seedBlob<blobs::Fire>(*level, kFire, near1, 5);
	fire->seed(*level, far, 7);
	const spd::Ref<blobs::ToxicGas> gas =
		seedBlob<blobs::ToxicGas>(*level, kToxicGas, near2, 5);
	const spd::Ref<blobs::Foliage> foliage =
		seedBlob<blobs::Foliage>(*level, kFoliage, untouched, 5);

	const spd::Ref<potions::PotionOfPurity> potion =
		spd::makeRef<potions::PotionOfPurity>();
	potion->shatter(centre);

	checkEq(fire->cur[static_cast<size_t>(near1)], 0,
	        "sweep clears Fire inside DISTANCE");
	checkEq(gas->cur[static_cast<size_t>(near2)], 0,
	        "sweep clears ToxicGas inside DISTANCE");
	checkEq(fire->cur[static_cast<size_t>(far)], 7,
	        "sweep keeps Fire outside DISTANCE");
	checkEq(foliage->cur[static_cast<size_t>(untouched)], 5,
	        "sweep leaves a non-affected blob alone");
}

// ---------------------------------------------------------------------------
// 3. PotionOfMastery's selector flow
// ---------------------------------------------------------------------------

void testMasterySelector() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = installHero(40);

	const spd::Ref<exoticPotions::PotionOfMastery> potion =
		spd::makeRef<exoticPotions::PotionOfMastery>();
	const spd::Ref<items::weapon::melee::Dagger> dagger =
		spd::makeRef<items::weapon::melee::Dagger>();

	check(potion->itemSelectable(*dagger), "selector offers a plain weapon");
	dagger->masteryPotionBonus = true;
	check(!potion->itemSelectable(*dagger),
	      "selector skips an already-boosted weapon");
	dagger->masteryPotionBonus = false;

	MasteryProbe::setCurItem(spd::makeRef<exoticPotions::PotionOfMastery>());
	MasteryProbe::curItemRef()->quantity(2);

	potion->onSelect(*hero, dagger.get());

	check(dagger->masteryPotionBonus,
	      "selector callback sets Weapon.masteryPotionBonus");
	checkEq(MasteryProbe::curItemRef()->quantity(), 1,
	        "selector callback detaches one potion");
	MasteryProbe::setCurItem(nullptr);
}

// ---------------------------------------------------------------------------
// 4. ScrollOfRemoveCurse's Degrade tail
// ---------------------------------------------------------------------------

void testRemoveCurseDegrade() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = installHero(40);

	buffs::Buff::affect<buffs::Degrade>(hero, kDegrade);
	check(hero->buff(kDegrade) != nullptr, "Degrade is attached before use");

	const spd::Ref<items::weapon::melee::Dagger> dagger =
		spd::makeRef<items::weapon::melee::Dagger>();
	dagger->cursed = true;
	dagger->cursedKnown = true;
	dagger->levelKnown = true;

	const spd::Ref<scrolls::ScrollOfRemoveCurse> scroll =
		spd::makeRef<scrolls::ScrollOfRemoveCurse>();
	scroll->setCurrent(hero.get());
	scroll->onItemSelected(*dagger);
	scroll->setCurrent(nullptr);

	check(!dagger->cursed, "onItemSelected uncurses the item");
	check(hero->buff(kDegrade) == nullptr,
	      "onItemSelected detaches the Degrade buff");
}

}  // namespace

int main() {
	testBlobImmunityList();
	testPuritySweep();
	testMasterySelector();
	testRemoveCurseDegrade();

	if (g_failures == 0) {
		std::printf("test_wave57_consumable_tails: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr,
	             "test_wave57_consumable_tails: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
