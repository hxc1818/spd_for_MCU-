// Wave 56 lane A tests: potion and scroll use tails.
//
// WHAT THIS PINS (each case runs in a fixed-seed world)
//  1. Potion::drink end-to-end through Item::execute(DRINK): the potion is
//     detached from the hero's backpack, TIME_TO_DRINK is spent, the hero is
//     busy, apply() runs (PotionOfHaste attaches Haste), the DRINK sample
//     plays and the Catalog/talent tail runs.
//  2. Potion::shatter: splash() runs first (the seeded Fire is cleared), and on
//     a hero-FOV cell the "shatter" message is logged and the SHATTER sample
//     plays.
//  3. Potion::splash: Fire at the cell is cleared and Burning/Ooze are
//     detached from an allied char; splashColor() is the anonymous blue.
//  4. Scroll use end-to-end through Scroll::execute(READ):
//     ScrollOfMagicMapping::doRead detaches the scroll, maps every
//     discoverable cell, identifies the class and readAnimation() spends
//     TIME_TO_READ, marks the hero busy and runs the Catalog/talent tail.
//
// SEAMS (not exercised here): the WndOptions/WndUseItem confirmation
// branches need a live window and a selector click, and the text/particle
// tails are rendering-only.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Signal.h"
#include "hal_stub.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace potions = items::potions;
namespace scrolls = items::scrolls;
namespace scenes = spdn::scenes;
namespace utils = spd::game::com::watabou::utils;

const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste";

// One fixed seed for every case: the drink and read tails each draw
// Random.Float() for the talent chance, so the world seed makes the run
// reproducible.
constexpr int64_t kSeed = 0x5756A1;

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
	const float diff = got - want;
	if ((diff < 0 ? -diff : diff) > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: a w x h open floor with explicit boolean maps.
class Wave56TestLevel final : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave56TestLevel";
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

// Exposes the protected splash()/splashColor() (Java's protected members; the
// Java-test idiom is a subclass) and resets Item's statics.
class SplashProbe : public potions::Potion {
public:
	using Potion::splash;
	using Potion::splashColor;

	static void clearCurrent() {
		curUser = nullptr;
		curItem = nullptr;
	}
};

// Records GLog lines so the shatter/read messages can be pinned.
class LogCapture
    : public utils::Signal<spd::String>::Listener {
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
		SplashProbe::clearCurrent();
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
		SplashProbe::clearCurrent();
		utils::Random::resetGenerators();
	}
};

spd::Ref<Wave56TestLevel> installLevel(int w = 9, int h = 9) {
	const spd::Ref<Wave56TestLevel> level = spd::makeRef<Wave56TestLevel>();
	level->open(w, h);
	spdn::Dungeon::level = level;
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

// Puts a real Fire blob at the cell, directly (the registry lookup would be
// the same entry the splash tail uses).
spd::Ref<actors::blobs::Fire> seedFire(levels::Level& level, int32_t cell,
                                      int32_t amount) {
	const spd::Ref<actors::blobs::Fire> fire =
		spd::makeRef<actors::blobs::Fire>();
	fire->seed(level, cell, amount);
	const spd::Class* const fireClass = spd::findClass(kFire);
	check(fireClass != nullptr, "Fire is registered");
	if (fireClass != nullptr) {
		level.blobs.put(fireClass, fire);
	}
	return fire;
}

// ---------------------------------------------------------------------------
// 1. Potion drink
// ---------------------------------------------------------------------------

void testPotionDrink() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = installHero(4 + 4 * 9);

	const spd::Ref<potions::PotionOfHaste> potion =
		spd::makeRef<potions::PotionOfHaste>();
	hero->belongings.backpack.items.add(potion);
	potion->setCurrent(hero.get());

	const int samplesBefore = hal_stub_sample_count();
	const float cooldownBefore = hero->cooldown();

	potion->execute(hero.get(), potions::Potion::AC_DRINK);

	check(!hero->belongings.backpack.contains(potion.get()),
	      "drink detaches the potion from the backpack");
	check(hero->buff(kHaste) != nullptr,
	      "drink runs apply(): Haste is attached");
	checkNear(hero->cooldown(), cooldownBefore + 1.0f,
	          "drink spends TIME_TO_DRINK");
	check(!hero->ready_, "drink leaves the hero busy");
	checkEq(hal_stub_sample_count() - samplesBefore, 1,
	        "drink plays the DRINK sample");
}

// ---------------------------------------------------------------------------
// 2. Potion shatter
// ---------------------------------------------------------------------------

void testPotionShatter() {
	WorldScope world;
	const spd::Ref<Wave56TestLevel> level = installLevel();
	installHero(40);

	constexpr int32_t cell = 41;
	level->heroFOV[static_cast<size_t>(cell)] = 1;

	const spd::Ref<actors::blobs::Fire> fire = seedFire(*level, cell, 10);
	checkEq(fire->cur[static_cast<size_t>(cell)], 10,
	        "Fire is seeded at the cell before the shatter");

	const spd::Ref<potions::Potion> potion = spd::makeRef<potions::Potion>();
	potion->anonymize();

	const spd::Ref<LogCapture> log = spd::makeRef<LogCapture>();
	spdn::utils::GLog::update.add(log);
	const int samplesBefore = hal_stub_sample_count();

	potion->shatter(cell);

	checkEq(fire->cur[static_cast<size_t>(cell)], 0,
	        "shatter runs splash(): Fire is cleared");
	checkEq(hal_stub_sample_count() - samplesBefore, 1,
	        "shatter plays the SHATTER sample on a FOV cell");
	check(log->contains(spdn::messages::Messages::get(
	          potion->messageClass(), "shatter")
	          .str()),
	      "shatter logs the shatter message");
	spdn::utils::GLog::update.remove(log);

	// Outside the hero's FOV neither the sound nor the message runs, but
	// splash still clears the blob.
	level->heroFOV[static_cast<size_t>(cell)] = 0;
	const spd::Ref<actors::blobs::Fire> fire2 = seedFire(*level, cell, 10);
	const int samplesQuiet = hal_stub_sample_count();
	potion->shatter(cell);
	checkEq(fire2->cur[static_cast<size_t>(cell)], 0,
	        "shatter still splashes outside FOV");
	checkEq(hal_stub_sample_count() - samplesQuiet, 0,
	        "no SHATTER sample outside FOV");
}

// ---------------------------------------------------------------------------
// 3. Potion splash
// ---------------------------------------------------------------------------

void testPotionSplash() {
	WorldScope world;
	const spd::Ref<Wave56TestLevel> level = installLevel();
	const spd::Ref<heroes::Hero> hero = installHero(40);

	const spd::Ref<SplashProbe> probe = spd::makeRef<SplashProbe>();
	probe->anonymize();
	checkEq(probe->splashColor(), 0x00AAFF,
	        "anonymous splashColor is the placeholder blue");

	const spd::Ref<actors::blobs::Fire> fire = seedFire(*level, hero->pos, 10);
	checkEq(fire->cur[static_cast<size_t>(hero->pos)], 10,
	        "Fire is seeded at the hero before the splash");

	const spd::Ref<actors::Char> heroChar = hero;
	// Keep the buff translation units (and their registry entries) in the
	// link: Buff::affect resolves the class by name at runtime.
	const spd::Ref<buffs::Ooze> oozeAnchor = spd::makeRef<buffs::Ooze>();
	const spd::Ref<buffs::Burning> burningAnchor =
		spd::makeRef<buffs::Burning>();
	(void)oozeAnchor;
	(void)burningAnchor;
	buffs::Buff::affect<buffs::Ooze>(heroChar, kOoze);
	buffs::Buff::affect<buffs::Burning>(heroChar, kBurning);
	check(hero->buff(kOoze) != nullptr, "Ooze is attached before the splash");
	check(hero->buff(kBurning) != nullptr,
	      "Burning is attached before the splash");

	probe->splash(hero->pos);

	checkEq(fire->cur[static_cast<size_t>(hero->pos)], 0,
	        "splash clears Fire at the cell");
	check(hero->buff(kOoze) == nullptr,
	      "splash detaches Ooze from an allied char");
	check(hero->buff(kBurning) == nullptr,
	      "splash detaches Burning from an allied char");
}

// ---------------------------------------------------------------------------
// 4. Scroll use
// ---------------------------------------------------------------------------

void testScrollUse() {
	WorldScope world;
	const spd::Ref<Wave56TestLevel> level = installLevel();
	const spd::Ref<heroes::Hero> hero = installHero(40);

	// Every cell is discoverable: doRead() flips each mapped flag.
	level->discoverable.assign(level->map.size(), 1);

	const spd::Ref<scrolls::ScrollOfMagicMapping> scroll =
		spd::makeRef<scrolls::ScrollOfMagicMapping>();
	hero->belongings.backpack.items.add(scroll);
	scroll->setCurrent(hero.get());
	check(!scroll->isKnown(), "the scroll starts unknown");

	const spd::Ref<LogCapture> log = spd::makeRef<LogCapture>();
	spdn::utils::GLog::update.add(log);
	const float cooldownBefore = hero->cooldown();

	scroll->execute(hero.get(), scrolls::Scroll::AC_READ);

	check(!hero->belongings.backpack.contains(scroll.get()),
	      "reading detaches the scroll from the backpack");
	bool allMapped = true;
	for (const uint8_t cell : level->mapped) {
		if (cell == 0) allMapped = false;
	}
	check(allMapped, "doRead maps every discoverable cell");
	check(scroll->isKnown(), "doRead identifies the scroll");
	checkNear(hero->cooldown(), cooldownBefore + 1.0f,
	          "readAnimation spends TIME_TO_READ");
	check(!hero->ready_, "readAnimation leaves the hero busy");
	check(log->contains(
	          spdn::messages::Messages::get(scroll->messageClass(), "layout")
	              .str()),
	      "doRead logs the layout message");
	spdn::utils::GLog::update.remove(log);
}

}  // namespace

int main() {
	testPotionDrink();
	testPotionShatter();
	testPotionSplash();
	testScrollUse();

	if (g_failures == 0) {
		std::printf("test_wave56_consumables: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr,
	             "test_wave56_consumables: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
