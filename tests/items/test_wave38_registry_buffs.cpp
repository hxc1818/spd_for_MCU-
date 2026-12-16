// SPD-MCU -- Wave 38: the two nested Buff trackers that used to be aborting
// registry stubs.
//
// WHAT THIS PINS, and why each section would fail if the port drifted:
//
//  1. Registry identity: both JVM binary names resolve through spd::findClass/
//     spd::newInstance and round-trip through javaClassName() -- i.e. the
//     generated save registry no longer needs its unportedClass() stub.
//  2. Sai$ComboStrikeTracker: POSITIVE, the fresh fade (initialTime 5, hits 0),
//     addHit's 5-turn refresh and its 15-turn refresh on a dead enemy, the
//     icon (DUEL_COMBO only for Sai/Gloves/Gauntlet in either hand), act()'s
//     one-turn tick and detach at zero, and the save pair (Java's getInt-on-
//     float truncation included).
//  3. MissileWeapon$UpgradedSetTracker: revivePersists, levelThresholds
//     bookkeeping through pickupValid(), appliedEnchants cleansing through
//     filterEnchantOnPickup(), and the save pair (parallel arrays, insertion
//     order, and the pre-v4.0.0 save without enchant data).
//
// Headless and deterministic: no network, no RNG, no game loop. Plain checks
// and a nonzero exit, like every suite here: no gtest.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Chilling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sai.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero_ns = actors::hero;
namespace items = game::items;
namespace levels = game::levels;
namespace melee = items::weapon::melee;
namespace missiles = items::weapon::missiles;
namespace enchantments = items::weapon::enchantments;
namespace ui = game::ui;

using game::Dungeon;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkInt(int32_t got, int32_t want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

void checkStr(const spd::String& got, const char* want, const char* what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

constexpr const char* kSaiTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sai$ComboStrikeTracker";
constexpr const char* kMissileTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon$UpgradedSetTracker";
constexpr const char* kBlazingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blazing";
constexpr const char* kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";
constexpr const char* kTestMissileName = "com.spdtest.Wave38Missile";

// A concrete Char: only the abstract act()/javaClassName() filled.
class TestChar : public actors::Char {
public:
	bool act() override { return false; }
	const char* javaClassName() const override { return "com.spdtest.Wave38Char"; }
};

// The smallest concrete Level, a 10x10 open floor.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.Wave38Level";
	}

protected:
	bool build() override {
		setSize(10, 10);
		return true;
	}
	void createMobs() override {}
	void createItems() override {}
};

// A concrete missile for the tracker statics (the base class is abstract in
// Java and deliberately unregistered; this fixture stays unregistered too).
class TestMissile : public missiles::MissileWeapon {
public:
	const char* javaClassName() const override { return kTestMissileName; }
	bool isInstanceOf(const char* javaClassName) const override {
		return std::strcmp(javaClassName, kTestMissileName) == 0 ||
		       missiles::MissileWeapon::isInstanceOf(javaClassName);
	}
};

// The one live hero pointer the provider returns (HeroCharProvider is a plain
// function pointer, so it cannot capture).
actors::Char* g_heroStandIn = nullptr;

actors::Char* heroStandIn() {
	return g_heroStandIn;
}

void resetWorld() {
	actors::Actor::clear();
	Dungeon::level = nullptr;
	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::depth = 0;
	Dungeon::challenges = 0;
	g_heroStandIn = nullptr;
}

std::shared_ptr<TestLevel> makeLevel() {
	const auto level = spd::makeRef<TestLevel>();
	level->setSize(10, 10);
	for (size_t i = 0; i < level->map.size(); ++i) {
		level->map[i] = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	return level;
}

std::shared_ptr<hero_ns::Hero> makeHero(int x, int y) {
	const auto hero = spd::makeRef<hero_ns::Hero>();
	hero->pos = y * 10 + x;
	hero->HP = 100;
	hero->HT = 100;
	Dungeon::hero = hero;
	g_heroStandIn = hero.get();
	Dungeon::setHeroCharProvider(&heroStandIn);
	return hero;
}

std::shared_ptr<TestChar> makeChar(int x, int y) {
	const auto ch = std::make_shared<TestChar>();
	ch->pos = y * 10 + x;
	ch->HP = 10;
	ch->HT = 10;
	return ch;
}

// ---------------------------------------------------------------------------
// 1. Registry identity
// ---------------------------------------------------------------------------
void testRegistryNames() {
	resetWorld();
	const char* const names[] = {kSaiTrackerName, kMissileTrackerName};
	for (const char* name : names) {
		check(spd::findClass(name) != nullptr,
		      "the tracker name resolves in the save registry");
		spd::Bundlable* const b = spd::newInstance(name);
		check(b != nullptr, "the registry constructs the tracker");
		if (b != nullptr) {
			check(std::strcmp(b->javaClassName(), name) == 0,
			      "the tracker's javaClassName round-trips");
			// Both registered trackers are Buffs (the factories above).
			check(static_cast<buffs::Buff*>(b)->isInstanceOf(kBuffName),
			      "the tracker is a Buff");
			delete b;
		}
	}
}

// ---------------------------------------------------------------------------
// 2. Sai$ComboStrikeTracker
// ---------------------------------------------------------------------------
void testSaiTrackerHits() {
	resetWorld();
	Dungeon::level = makeLevel();
	const auto hero = makeHero(5, 5);
	const auto enemy = makeChar(6, 5);

	const auto tracker = spd::makeRef<melee::Sai::ComboStrikeTracker>();
	check(tracker->attachTo(*hero), "ComboStrikeTracker attaches");
	check(tracker->type == buffs::Buff::buffType::POSITIVE,
	      "ComboStrikeTracker is POSITIVE");
	checkInt(tracker->hits, 0, "a fresh tracker has no hits");
	checkInt(tracker->icon(), ui::BuffIndicator::NONE,
	         "no duel weapon equipped, no icon");
	checkNear(tracker->iconFadePercent(), 1.0f,
	          "a fresh tracker is fully faded");
	checkStr(tracker->iconTextDisplay(), "0", "the fresh icon text");

	tracker->addHit(*enemy);
	checkInt(tracker->hits, 1, "addHit counts the hit");
	checkNear(tracker->iconFadePercent(), 0.0f,
	          "addHit refills the 5-turn timer");
	checkStr(tracker->iconTextDisplay(), "5", "the timer shows 5");

	check(tracker->act(), "the tracker acts");
	checkStr(tracker->iconTextDisplay(), "4", "act() ticks one turn");
	checkNear(tracker->iconFadePercent(), 0.2f, "one fifth of the timer gone");

	// A kill (or a full-HP Corruption target) stretches the timer to 15.
	enemy->HP = 0;
	tracker->addHit(*enemy);
	checkInt(tracker->hits, 2, "the second hit");
	checkStr(tracker->iconTextDisplay(), "15", "a dead enemy grants 15 turns");
	checkNear(tracker->iconFadePercent(), 0.0f, "the long timer is full");

	// The icon recognises both hands (Sai.java:146-151).
	hero->belongings.weapon_ = spd::makeRef<melee::Sai>();
	checkInt(tracker->icon(), ui::BuffIndicator::DUEL_COMBO,
	         "an equipped Sai shows DUEL_COMBO");
	hero->belongings.weapon_ = nullptr;
	hero->belongings.secondWep_ = spd::makeRef<melee::Sai>();
	checkInt(tracker->icon(), ui::BuffIndicator::DUEL_COMBO,
	         "a second-hand Sai shows DUEL_COMBO");
	hero->belongings.secondWep_ = nullptr;

	// The hits >= 2 GLog line runs with a duel weapon equipped (the message
	// chain Combo -> Buff -> Actor -> Object resolves "combo").
	hero->belongings.weapon_ = spd::makeRef<melee::Sai>();
	tracker->addHit(*enemy);
	hero->belongings.weapon_ = nullptr;
	checkInt(tracker->hits, 3, "the third hit");

	// act() detaches when the timer runs out.
	for (int i = 0; i < 15; ++i) {
		tracker->act();
	}
	check(hero->buff(kSaiTrackerName) == nullptr,
	      "the tracker detaches at zero");
}

void testSaiTrackerBundle() {
	resetWorld();
	Dungeon::level = makeLevel();
	const auto hero = makeHero(5, 5);
	const auto enemy = makeChar(6, 5);

	const auto tracker = spd::makeRef<melee::Sai::ComboStrikeTracker>();
	check(tracker->attachTo(*hero), "ComboStrikeTracker attaches for saving");
	tracker->addHit(*enemy);
	tracker->act();  // comboTime 4, initialTime 5

	spd::Bundle saved;
	tracker->storeInBundle(saved);
	const std::vector<std::string> keys = saved.getKeys();
	check(keys.size() >= 3 &&
	          keys[keys.size() - 3] == "combo_time" &&
	          keys[keys.size() - 2] == "initial_time" &&
	          keys[keys.size() - 1] == "recent_hits",
	      "the tracker's save keys, in Java's order");
	checkNear(saved.getFloat("combo_time"), 4.0f, "combo_time saved");
	checkNear(saved.getFloat("initial_time"), 5.0f, "initial_time saved");
	checkInt(saved.getInt("recent_hits"), 1, "recent_hits saved");

	// Round trip through the registry.
	saved.putString("__className", kSaiTrackerName);
	spd::Bundle holder;
	holder.putBundle("b", saved);
	spd::Bundlable* const raw = holder.get("b");
	check(raw != nullptr, "the tracker restores through the registry");
	if (raw != nullptr) {
		const spd::Ref<melee::Sai::ComboStrikeTracker> restored(
			static_cast<melee::Sai::ComboStrikeTracker*>(raw));
		checkInt(restored->hits, 1, "hits round-trip");
		checkStr(restored->iconTextDisplay(), "4", "combo time round-trips");
		checkNear(restored->iconFadePercent(), 0.2f,
		          "the restored fade");
		// Java reads the float keys with getInt: 4.75 truncates to 4.
		spd::Bundle truncated;
		truncated.putFloat("combo_time", 4.75f);
		truncated.putFloat("initial_time", 15.0f);
		truncated.putInt("recent_hits", 2);
		const auto t2 = spd::makeRef<melee::Sai::ComboStrikeTracker>();
		t2->restoreFromBundle(truncated);
		checkStr(t2->iconTextDisplay(), "4",
		         "Java's getInt-on-float truncation is preserved");
	}
}

// ---------------------------------------------------------------------------
// 3. MissileWeapon$UpgradedSetTracker
// ---------------------------------------------------------------------------
void testMissileTrackerThresholds() {
	resetWorld();
	Dungeon::level = makeLevel();
	const auto hero = makeHero(5, 5);

	const auto tracker =
		spd::makeRef<missiles::MissileWeapon::UpgradedSetTracker>();
	check(tracker->revivePersists,
	      "UpgradedSetTracker survives an ankh revive");
	check(tracker->attachTo(*hero), "UpgradedSetTracker attaches");

	const auto w = spd::makeRef<TestMissile>();
	w->setID = 42;
	w->level(2);

	check(missiles::MissileWeapon::UpgradedSetTracker::pickupValid(*hero, *w),
	      "an untracked set is always pickup-valid");

	tracker->levelThresholds.put(42, 3);
	check(!missiles::MissileWeapon::UpgradedSetTracker::pickupValid(*hero,
	                                                               *w),
	      "below the threshold the pickup is refused");
	w->level(3);
	check(missiles::MissileWeapon::UpgradedSetTracker::pickupValid(*hero, *w),
	      "at the threshold the pickup is valid");
	w->level(4);
	check(missiles::MissileWeapon::UpgradedSetTracker::pickupValid(*hero, *w),
	      "above the threshold the pickup is valid");

	const auto other = spd::makeRef<TestMissile>();
	other->setID = 43;
	check(missiles::MissileWeapon::UpgradedSetTracker::pickupValid(*hero,
	                                                               *other),
	      "a different set id has no threshold");

	tracker->detach();
	check(missiles::MissileWeapon::UpgradedSetTracker::pickupValid(*hero, *w),
	      "without a tracker the pickup is valid");
}

void testMissileTrackerEnchants() {
	resetWorld();
	Dungeon::level = makeLevel();
	const auto hero = makeHero(5, 5);

	const auto tracker =
		spd::makeRef<missiles::MissileWeapon::UpgradedSetTracker>();
	check(tracker->attachTo(*hero), "UpgradedSetTracker attaches for enchants");

	const auto w = spd::makeRef<TestMissile>();
	w->setID = 42;

	// No recorded enchant: nothing is cleansed.
	w->enchantment = spd::makeRef<enchantments::Blazing>();
	w->curseInfusionBonus = true;
	missiles::MissileWeapon::UpgradedSetTracker::filterEnchantOnPickup(*hero,
	                                                                   *w);
	check(w->enchantment != nullptr, "an unrecorded set keeps its enchant");
	check(w->curseInfusionBonus, "and its infusion flag");

	// The matching enchant survives.
	tracker->appliedEnchants.put(42, spd::findClass(kBlazingName));
	missiles::MissileWeapon::UpgradedSetTracker::filterEnchantOnPickup(*hero,
	                                                                   *w);
	check(w->enchantment != nullptr,
	      "a matching enchant is kept on pickup");
	check(w->curseInfusionBonus, "and its infusion flag stays");

	// A mismatched enchant is cleansed.
	w->enchantment = spd::makeRef<enchantments::Chilling>();
	missiles::MissileWeapon::UpgradedSetTracker::filterEnchantOnPickup(*hero,
	                                                                   *w);
	check(w->enchantment == nullptr,
	      "a mismatched enchant is cleansed on pickup");
	check(!w->curseInfusionBonus,
	      "the infusion flag clears with the enchant");

	// Without a tracker, nothing is cleansed.
	tracker->detach();
	w->enchantment = spd::makeRef<enchantments::Chilling>();
	w->curseInfusionBonus = true;
	missiles::MissileWeapon::UpgradedSetTracker::filterEnchantOnPickup(*hero,
	                                                                   *w);
	check(w->enchantment != nullptr,
	      "without a tracker the enchant is kept");
}

void testMissileTrackerBundle() {
	resetWorld();

	const auto tracker =
		spd::makeRef<missiles::MissileWeapon::UpgradedSetTracker>();
	tracker->levelThresholds.put(7, 3);
	tracker->levelThresholds.put(9, 5);
	tracker->appliedEnchants.put(7, spd::findClass(kBlazingName));

	spd::Bundle saved;
	tracker->storeInBundle(saved);
	const std::vector<std::string> keys = saved.getKeys();
	check(keys.size() >= 4 &&
	          keys[keys.size() - 4] == "set_ids" &&
	          keys[keys.size() - 3] == "set_levels" &&
	          keys[keys.size() - 2] == "set_ids_enchants" &&
	          keys[keys.size() - 1] == "set_enchants",
	      "the tracker's save keys, in Java's order");
	const std::vector<int64_t> ids = saved.getLongArray("set_ids");
	const std::vector<int> levels = saved.getIntArray("set_levels");
	check(ids.size() == 2 && ids[0] == 7 && ids[1] == 9,
	      "set ids save in insertion order");
	check(levels.size() == 2 && levels[0] == 3 && levels[1] == 5,
	      "set levels save in parallel");

	// Round trip through the registry.
	saved.putString("__className", kMissileTrackerName);
	spd::Bundle holder;
	holder.putBundle("b", saved);
	spd::Bundlable* const raw = holder.get("b");
	check(raw != nullptr, "the tracker restores through the registry");
	if (raw != nullptr) {
		const spd::Ref<missiles::MissileWeapon::UpgradedSetTracker> restored(
			static_cast<missiles::MissileWeapon::UpgradedSetTracker*>(raw));
		check(restored->levelThresholds.containsKey(7) &&
		          restored->levelThresholds.get(7) == 3,
		      "thresholds round-trip (7 -> 3)");
		check(restored->levelThresholds.containsKey(9) &&
		          restored->levelThresholds.get(9) == 5,
		      "thresholds round-trip (9 -> 5)");
		check(restored->appliedEnchants.get(7) == spd::findClass(kBlazingName),
		      "applied enchants round-trip");
	}

	// pre-v4.0.0 saves have no enchant arrays: the map is cleared.
	spd::Bundle old = saved;
	old.remove("set_ids_enchants");
	old.remove("set_enchants");
	const auto restoredOld =
		spd::makeRef<missiles::MissileWeapon::UpgradedSetTracker>();
	restoredOld->appliedEnchants.put(1, spd::findClass(kBlazingName));
	restoredOld->restoreFromBundle(old);
	check(restoredOld->appliedEnchants.size() == 0,
	      "a pre-4.0.0 save clears applied enchants");
	check(restoredOld->levelThresholds.get(7) == 3,
	      "but keeps the level thresholds");

	// Empty maps round-trip.
	const auto empty =
		spd::makeRef<missiles::MissileWeapon::UpgradedSetTracker>();
	spd::Bundle emptyBundle;
	empty->storeInBundle(emptyBundle);
	const auto emptyRestored =
		spd::makeRef<missiles::MissileWeapon::UpgradedSetTracker>();
	emptyRestored->restoreFromBundle(emptyBundle);
	check(emptyRestored->levelThresholds.size() == 0 &&
	          emptyRestored->appliedEnchants.size() == 0,
	      "empty tracker maps round-trip");
}

}  // namespace

int main() {
	testRegistryNames();
	testSaiTrackerHits();
	testSaiTrackerBundle();
	testMissileTrackerThresholds();
	testMissileTrackerEnchants();
	testMissileTrackerBundle();

	std::printf("wave 38 registry buff tests: %d checks, %d failures\n",
	            g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
