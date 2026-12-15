// Behaviour tests for the Wave 28A survival/magic buff batch: Hunger,
// Regeneration, WellFed, MindVision, MagicalSight, Drowsy, MagicImmune,
// ScrollEmpower and TimeStasis.
//
// WHAT THIS PINS
//   1. Registry identity: all nine dotted names resolve through
//      spd::newInstance and round-trip through javaClassName().
//   2. BuffIndicator's new readers keep BuffIndicator.java's ids:
//      HUNGER 5, STARVATION 6, COMBO 17, DROWSY 29 (plus the already-ported
//      MIND_VISION 0, MAGIC_SLEEP 30, WELL_FED 43, WAND 72).
//   3. Hunger: NEUTRAL, the empty meter, the HUNGRY/STARVING thresholds, the
//      STARVING clamp spilling excess into damage, the "level"/
//      "partialDamage" save round-trip, the WellFed hand-off of negative
//      energy, the one-point-per-turn act() on a Hero with its WellFed and
//      locked-floor pauses, and the diactivate on a non-Hero target.
//   4. Regeneration: HERO_PRIO - 1, regencap == HT, one tenth accrued per
//      turn ("partial_regen" round-trips), the healing bound over 30 turns,
//      LockedFloor turning regenOn() off and on, a starving hero not
//      regenerating, and the cap clearing `resting`.
//   5. WellFed: POSITIVE + announced, reset() to Hunger.STARVING and a third
//      under On Diet, the every-18-turns heal, extend()'s int narrowing, the
//      "left" round-trip, expiry (detach + Hero.resting cleared).
//   6. MindVision: POSITIVE, DURATION 20, distance 2, MIND_VISION icon, the
//      fade, the observe-on-detach through Dungeon's test hook, save fields.
//   7. MagicalSight: DURATION 50 / DISTANCE 12, the Blindness immunity and
//      the Blindness detach on attach (observing once), the green tint, the
//      observe on its own detach.
//   8. Drowsy: NEUTRAL + announced, DURATION 5, DROWSY icon, the fade, act()
//      applying MagicalSleep and then expiring, and the Sleep-immunity gate.
//   9. MagicImmune: POSITIVE + announced, DURATION 20, COMBO icon, the six
//      ported AntiMagic.RESISTS immunities, attach detaching an immunized buff
//      but not an unrelated one and refreshing a Hero's HT, detach refreshing
//      it again.
//  10. ScrollEmpower: POSITIVE, WAND icon, reset() keeping the maximum,
//      use() counting down and detaching at zero, the fade and icon text, the
//      "left" round-trip, the tint.
//  11. TimeStasis: POSITIVE, BUFF_PRIO - 3, attach counting invisible+
//      paralysed and observing, the spend() hunger top-up through
//      Buff::affect<T>, detach releasing both counters and observing.
//
// All actors stand on interior cells of a 10x10 map (x,y in [1..8]).
// Plain checks and a nonzero exit, like every suite here: no gtest.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "BuffTestFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Drowsy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicImmune.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicalSight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicalSleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MindVision.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ScrollEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/TimeStasis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/WellFed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero_ns = actors::hero;
namespace levels = game::levels;
namespace ui = game::ui;
namespace noosa = spd::game::com::watabou::noosa;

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

// Every dotted name this suite touches.
constexpr const char* kHungerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
constexpr const char* kRegenerationName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Regeneration";
constexpr const char* kWellFedName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.WellFed";
constexpr const char* kMindVisionName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MindVision";
constexpr const char* kMagicalSightName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSight";
constexpr const char* kDrowsyName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Drowsy";
constexpr const char* kMagicImmuneName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
constexpr const char* kScrollEmpowerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ScrollEmpower";
constexpr const char* kTimeStasisName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.TimeStasis";
constexpr const char* kMagicalSleepName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSleep";
constexpr const char* kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
constexpr const char* kSleepName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep";
constexpr const char* kCharmName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";

// The one live hero pointer the provider returns (HeroCharProvider is a plain
// function pointer, so it cannot capture).
actors::Char* g_heroStandIn = nullptr;

actors::Char* heroStandIn() {
	return g_heroStandIn;
}

// The Dungeon::observe() seam (observe() itself is a loud stub in this build).
int g_observeCalls = 0;

void countObserve() {
	++g_observeCalls;
}

struct ObserveScope {
	ObserveScope() { Dungeon::setObserveHookForTest(&countObserve); }
	~ObserveScope() { Dungeon::setObserveHookForTest(nullptr); }
};

void resetWorld() {
	actors::Actor::clear();
	Dungeon::level = nullptr;
	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::setObserveHookForTest(nullptr);
	Dungeon::depth = 0;
	Dungeon::challenges = 0;
	g_heroStandIn = nullptr;
	g_observeCalls = 0;
}

// A 10x10 open floor with the flag maps built: interior cells are x,y in
// [1..8].
std::shared_ptr<levels::BuffTestLevel> makeOpenLevel() {
	const auto level = spd::makeRef<levels::BuffTestLevel>();
	level->setSize(10, 10);
	for (size_t i = 0; i < level->map.size(); ++i) {
		level->map[i] = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	return level;
}

int cell10(int x, int y) {
	return y * 10 + x;
}

std::shared_ptr<actors::BuffTestChar> makeChar(int x, int y, int32_t hp,
                                               int32_t ht) {
	const auto ch = std::make_shared<actors::BuffTestChar>();
	ch->HP = hp;
	ch->HT = ht;
	ch->pos = cell10(x, y);
	return ch;
}

std::shared_ptr<hero_ns::Hero> makeHero(int x, int y) {
	const auto hero = spd::makeRef<hero_ns::Hero>();
	hero->pos = cell10(x, y);
	return hero;
}

// -- the buffs ---------------------------------------------------------------

void testRegistry() {
	resetWorld();
	const char* const names[] = {
		kHungerName,        kRegenerationName, kWellFedName,
		kMindVisionName,    kMagicalSightName, kDrowsyName,
		kMagicImmuneName,   kScrollEmpowerName, kTimeStasisName,
	};
	for (const char* name : names) {
		spd::Bundlable* const b = spd::newInstance(name);
		check(b != nullptr, "registry constructs the Wave 28A buff");
		if (b != nullptr) {
			check(std::strcmp(b->javaClassName(), name) == 0,
			      "registry class name round-trips");
			delete b;
		}
	}
}

void testIndicatorConstants() {
	checkInt(ui::BuffIndicator::MIND_VISION, 0,
	         "MIND_VISION keeps BuffIndicator.java's id 0");
	checkInt(ui::BuffIndicator::HUNGER, 5,
	         "HUNGER keeps BuffIndicator.java's id 5");
	checkInt(ui::BuffIndicator::STARVATION, 6,
	         "STARVATION keeps BuffIndicator.java's id 6");
	checkInt(ui::BuffIndicator::COMBO, 17,
	         "COMBO keeps BuffIndicator.java's id 17");
	checkInt(ui::BuffIndicator::DROWSY, 29,
	         "DROWSY keeps BuffIndicator.java's id 29");
	checkInt(ui::BuffIndicator::MAGIC_SLEEP, 30,
	         "MAGIC_SLEEP keeps BuffIndicator.java's id 30");
	checkInt(ui::BuffIndicator::WELL_FED, 43,
	         "WELL_FED keeps BuffIndicator.java's id 43");
	checkInt(ui::BuffIndicator::WAND, 72,
	         "WAND keeps BuffIndicator.java's id 72");
}

void testHunger() {
	resetWorld();
	Dungeon::level = makeOpenLevel();

	const auto ch = makeChar(5, 5, 500, 500);
	const auto hunger = std::make_shared<buffs::Hunger>();
	check(hunger->attachTo(*ch), "Hunger attaches");
	check(hunger->type == buffs::Buff::buffType::NEUTRAL,
	      "Hunger has no initializer, so NEUTRAL");
	checkInt(hunger->icon(), ui::BuffIndicator::NONE,
	         "a fresh Hunger draws no icon");
	checkInt(hunger->hunger(), 0, "a fresh Hunger is at level 0");
	check(!hunger->isStarving(), "a fresh Hunger is not starving");
	checkNear(buffs::Hunger::HUNGRY, 300.0f, "Hunger.HUNGRY is 300f");
	checkNear(buffs::Hunger::STARVING, 450.0f, "Hunger.STARVING is 450f");

	hunger->affectHunger(-100.0f);
	checkInt(hunger->hunger(), 100, "negative energy raises the level");
	checkInt(hunger->icon(), ui::BuffIndicator::NONE, "no icon below HUNGRY");
	checkStr(hunger->name(), "hungry", "below STARVING the name is hungry");
	check(!hunger->desc().isEmpty(), "desc has text");

	hunger->satisfy(30.0f);
	checkInt(hunger->hunger(), 70, "satisfy lowers the level");

	hunger->affectHunger(-300.0f);
	checkInt(hunger->icon(), ui::BuffIndicator::HUNGER,
	         "HUNGRY draws the hunger icon");
	checkStr(hunger->name(), "hungry", "still hungry, not starving");

	// The STARVING clamp spills the excess into partial damage.
	const auto ch2 = makeChar(4, 4, 500, 500);
	const auto h2 = std::make_shared<buffs::Hunger>();
	check(h2->attachTo(*ch2), "the second Hunger attaches");
	h2->affectHunger(-600.0f);
	check(h2->isStarving(), "crossing STARVING starves");
	checkInt(h2->hunger(), 450, "the level is clamped to STARVING");
	checkInt(h2->icon(), ui::BuffIndicator::STARVATION,
	         "the STARVATION icon while starving");
	checkStr(h2->name(), "starving", "the starving name");
	// 150 excess * 500/1000 = 75 damage; crossing HUNGRY and STARVING at
	// once takes Java's "onhungry" branch only, so no extra point.
	checkInt(ch2->HP, 425, "the excess energy became starvation damage");

	// Both private fields round-trip through the bundle.
	spd::Bundle saved;
	saved.putFloat("level", 450.0f);
	saved.putFloat("partialDamage", 0.5f);
	const auto h3 = std::make_shared<buffs::Hunger>();
	h3->restoreFromBundle(saved);
	check(h3->isStarving(), "the restored level is starving");
	checkInt(h3->hunger(), 450, "the restored level");
	spd::Bundle saved2;
	h3->storeInBundle(saved2);
	checkNear(saved2.getFloat("level"), 450.0f, "level round-trips");
	checkNear(saved2.getFloat("partialDamage"), 0.5f,
	          "partialDamage round-trips");

	// WellFed absorbs negative energy instead of the meter.
	const auto ch3 = makeChar(3, 3, 100, 100);
	const auto h4 = std::make_shared<buffs::Hunger>();
	check(h4->attachTo(*ch3), "the third Hunger attaches");
	const auto fed = std::make_shared<buffs::WellFed>();
	fed->left = 100;
	check(fed->attachTo(*ch3), "WellFed attaches next to it");
	h4->affectHunger(-30.0f);
	checkInt(fed->left, 70, "negative energy feeds WellFed first");
	checkInt(h4->hunger(), 0, "the Hunger meter is unchanged meanwhile");

	// act(): one point per turn on a Hero, paused by WellFed and a locked
	// floor.
	const auto hero = makeHero(2, 2);
	const auto h5 = std::make_shared<buffs::Hunger>();
	check(h5->attachTo(*hero), "Hunger attaches to a Hero");
	check(h5->act(), "Hunger acts");
	checkInt(h5->hunger(), 1, "one turn of hunger");
	const auto fed2 = std::make_shared<buffs::WellFed>();
	fed2->left = 10;
	check(fed2->attachTo(*hero), "WellFed attaches to the Hero");
	check(h5->act(), "Hunger still acts while well fed");
	checkInt(h5->hunger(), 1, "WellFed pauses the meter");
	fed2->detach();
	Dungeon::level->locked = true;
	check(h5->act(), "Hunger acts on a locked floor");
	checkInt(h5->hunger(), 1, "a locked floor pauses the meter");
	Dungeon::level->locked = false;

	// A non-Hero target parks the buff.
	const auto ch4 = makeChar(1, 1, 10, 10);
	const auto h6 = std::make_shared<buffs::Hunger>();
	check(h6->attachTo(*ch4), "Hunger attaches to a plain char");
	check(h6->act(), "Hunger acts on a plain char");
	check(h6->cooldown() > 1.0e30f, "a non-Hero target diactivates the buff");
}

void testRegeneration() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	const auto hero = makeHero(5, 5);
	hero->HP = 10;
	hero->HT = 20;
	Dungeon::hero = hero;
	g_heroStandIn = hero.get();
	Dungeon::setHeroCharProvider(&heroStandIn);

	const auto regen = std::make_shared<buffs::Regeneration>();
	check(regen->attachTo(*hero), "Regeneration attaches");
	checkInt(regen->actPriority(), actors::Actor::HERO_PRIO - 1,
	         "regen acts just before the hero");
	checkInt(regen->regencap(), 20, "regencap is HT");
	check(buffs::Regeneration::regenOn(), "regen is on without a LockedFloor");

	check(regen->act(), "Regeneration acts");
	spd::Bundle saved;
	regen->storeInBundle(saved);
	checkNear(saved.getFloat("partial_regen"), 0.1f,
	          "one turn accrues a tenth");

	// Enough turns heal; the exact crossing depends on float accumulation,
	// so the count is bounded.
	for (int i = 0; i < 30; ++i) {
		regen->act();
	}
	check(hero->HP >= 12, "30 more turns heal at least twice");
	check(hero->HP <= 13, "and at most three times");

	// LockedFloor.regenOn() is left >= 1, and Regeneration.regenOn() only
	// turns regen off once the lock's time has run out (Regeneration.java:
	// 115-121).
	const auto lock = std::make_shared<buffs::LockedFloor>();
	check(lock->attachTo(*hero), "LockedFloor attaches");
	check(buffs::Regeneration::regenOn(),
	      "a LockedFloor with time left keeps regen on");
	lock->removeTime(100.0f);
	check(!buffs::Regeneration::regenOn(),
	      "an expired LockedFloor turns regen off");
	lock->detach();

	// A starving hero does not regenerate.
	const auto hunger = std::make_shared<buffs::Hunger>();
	spd::Bundle starving;
	starving.putFloat("level", buffs::Hunger::STARVING);
	starving.putFloat("partialDamage", 0.0f);
	hunger->restoreFromBundle(starving);
	check(hunger->attachTo(*hero), "a starving Hunger attaches");
	hero->HP = 5;
	for (int i = 0; i < 30; ++i) {
		regen->act();
	}
	checkInt(hero->HP, 5, "a starving hero does not regenerate");
	hunger->detach();

	// At the cap the hero stops resting.
	hero->HP = 19;
	hero->resting = true;
	for (int i = 0; i < 30; ++i) {
		regen->act();
	}
	checkInt(hero->HP, 20, "the HP is capped at regencap");
	check(!hero->resting, "reaching the cap clears resting");
}

void testWellFed() {
	resetWorld();
	Dungeon::level = makeOpenLevel();

	const auto ch = makeChar(5, 5, 5, 10);
	const auto fed = std::make_shared<buffs::WellFed>();
	check(fed->attachTo(*ch), "WellFed attaches");
	check(fed->type == buffs::Buff::buffType::POSITIVE, "WellFed is POSITIVE");
	check(fed->announced, "WellFed is announced");
	checkInt(fed->icon(), ui::BuffIndicator::WELL_FED, "WellFed icon");

	fed->reset();
	checkInt(fed->left, 450, "reset() fills to Hunger.STARVING");
	checkNear(fed->iconFadePercent(), 0.0f, "a full WellFed does not fade");
	checkStr(fed->iconTextDisplay(), "451", "the icon text is left+1");
	check(!fed->desc().isEmpty(), "desc has text");

	Dungeon::challenges = game::Challenges::NO_FOOD;
	fed->reset();
	checkInt(fed->left, 150, "On Diet keeps a third");
	Dungeon::challenges = 0;

	// left-- happens first, then the every-18-turns heal.
	fed->left = 19;
	check(fed->act(), "WellFed acts");
	checkInt(fed->left, 18, "left decrements");
	checkInt(ch->HP, 6, "every 18 turns heals one HP");

	// No heal at full HP.
	ch->HP = ch->HT;
	fed->left = 19;
	check(fed->act(), "WellFed acts at full HP");
	checkInt(ch->HP, 10, "no heal at full HP");

	// extend() narrows like Java's int += float.
	fed->left = 18;
	fed->extend(10.5f);
	checkInt(fed->left, 28, "extend truncates int += float");

	// The key round-trips.
	spd::Bundle saved;
	fed->storeInBundle(saved);
	check(saved.contains("left"), "WellFed saves left");
	const auto fed2 = std::make_shared<buffs::WellFed>();
	fed2->restoreFromBundle(saved);
	checkInt(fed2->left, 28, "WellFed restores left");

	// Expiry: left goes to -1 and the buff detaches.
	fed->left = 0;
	check(fed->act(), "the expiring act");
	check(ch->buff(kWellFedName) == nullptr, "WellFed detaches at -1");

	// A Hero's resting flag clears on expiry.
	const auto hero = makeHero(2, 2);
	const auto fed3 = std::make_shared<buffs::WellFed>();
	check(fed3->attachTo(*hero), "WellFed attaches to a Hero");
	hero->resting = true;
	fed3->left = 0;
	check(fed3->act(), "the expiring act on a Hero");
	check(!hero->resting, "expiry clears resting");
}

void testMindVision() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	const auto ch = makeChar(5, 5, 10, 10);
	g_heroStandIn = ch.get();
	Dungeon::setHeroCharProvider(&heroStandIn);

	const auto mv = std::make_shared<buffs::MindVision>();
	check(mv->attachTo(*ch), "MindVision attaches");
	check(mv->type == buffs::Buff::buffType::POSITIVE,
	      "MindVision is POSITIVE");
	checkNear(buffs::MindVision::DURATION, 20.0f,
	          "MindVision.DURATION is 20f");
	checkInt(mv->distance, 2, "distance defaults to 2");
	checkInt(mv->icon(), ui::BuffIndicator::MIND_VISION, "MindVision icon");
	checkNear(mv->iconFadePercent(), 19.0f / 20.0f,
	          "the fade is the remaining fraction");

	{
		ObserveScope scope;
		mv->detach();
	}
	checkInt(g_observeCalls, 1, "detach observes once");
	check(ch->buff(kMindVisionName) == nullptr, "MindVision detaches");

	const auto mv2 = std::make_shared<buffs::MindVision>();
	mv2->mnemonicExtended = true;
	spd::Bundle saved;
	mv2->storeInBundle(saved);
	const auto mv3 = std::make_shared<buffs::MindVision>();
	mv3->restoreFromBundle(saved);
	check(mv3->mnemonicExtended, "the inherited save field round-trips");
}

void testMagicalSight() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	const auto ch = makeChar(5, 5, 10, 10);
	g_heroStandIn = ch.get();
	Dungeon::setHeroCharProvider(&heroStandIn);

	const auto blind = std::make_shared<buffs::Blindness>();
	check(blind->attachTo(*ch), "Blindness attaches");
	check(ch->buff(kBlindnessName) != nullptr, "Blindness is on the char");

	const auto ms = std::make_shared<buffs::MagicalSight>();
	ObserveScope scope;
	check(ms->attachTo(*ch), "MagicalSight attaches");
	check(ch->buff(kBlindnessName) == nullptr,
	      "attach detaches Blindness");
	checkInt(g_observeCalls, 1, "Blindness::detach observes once");

	check(ms->type == buffs::Buff::buffType::POSITIVE,
	      "MagicalSight is POSITIVE");
	checkNear(buffs::MagicalSight::DURATION, 50.0f,
	          "MagicalSight.DURATION is 50f");
	checkInt(buffs::MagicalSight::DISTANCE, 12, "DISTANCE is 12");
	checkInt(ms->icon(), ui::BuffIndicator::MIND_VISION,
	         "MagicalSight icon");
	check(ms->immunities().contains(spd::String(kBlindnessName)),
	      "immunities name Blindness");

	noosa::Image icon;
	ms->tintIcon(icon);

	ms->detach();
	checkInt(g_observeCalls, 2, "MagicalSight::detach observes once more");
}

void testDrowsy() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	const auto hero = makeHero(5, 5);
	hero->HP = 10;
	hero->HT = 20;

	const auto drowsy = std::make_shared<buffs::Drowsy>();
	check(drowsy->attachTo(*hero), "Drowsy attaches");
	check(drowsy->type == buffs::Buff::buffType::NEUTRAL,
	      "Drowsy is NEUTRAL");
	check(drowsy->announced, "Drowsy is announced");
	checkNear(buffs::Drowsy::DURATION, 5.0f, "Drowsy.DURATION is 5f");
	checkInt(drowsy->icon(), ui::BuffIndicator::DROWSY, "Drowsy icon");
	checkNear(drowsy->iconFadePercent(), 4.0f / 5.0f, "the fade");

	check(drowsy->act(), "Drowsy acts");
	check(hero->buff(kMagicalSleepName) != nullptr,
	      "act applies MagicalSleep");
	check(hero->buff(kDrowsyName) == nullptr,
	      "FlavourBuff::act then expires Drowsy");
	checkInt(hero->paralysed, 1, "MagicalSleep paralyses the hero");

	// A target immune to Sleep refuses the attach.
	const auto ch = makeChar(2, 2, 10, 10);
	ch->addImmunity(kSleepName);
	const auto drowsy2 = std::make_shared<buffs::Drowsy>();
	check(!drowsy2->attachTo(*ch), "an immune target refuses Drowsy");
}

void testMagicImmune() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	const auto hero = makeHero(5, 5);
	hero->HP = 10;
	hero->HT = 20;

	const auto sleep = std::make_shared<buffs::MagicalSleep>();
	check(sleep->attachTo(*hero), "MagicalSleep attaches first");
	check(hero->buff(kMagicalSleepName) != nullptr,
	      "MagicalSleep is on the hero");

	const auto hungry = std::make_shared<buffs::Hunger>();
	check(hungry->attachTo(*hero), "an unrelated buff attaches");

	const auto mi = std::make_shared<buffs::MagicImmune>();
	hero->HT = 999;  // so updateHT(false) is observable
	check(mi->attachTo(*hero), "MagicImmune attaches");
	check(hero->buff(kMagicalSleepName) == nullptr,
	      "attach detaches an immunized buff");
	check(hero->buff(kHungerName) != nullptr,
	      "attach keeps a non-immunized buff");
	checkInt(hero->HT, 20, "attach refreshes the Hero's HT");

	check(mi->type == buffs::Buff::buffType::POSITIVE,
	      "MagicImmune is POSITIVE");
	check(mi->announced, "MagicImmune is announced");
	checkNear(buffs::MagicImmune::DURATION, 20.0f,
	          "MagicImmune.DURATION is 20f");
	checkInt(mi->icon(), ui::BuffIndicator::COMBO, "MagicImmune icon");
	checkNear(mi->iconFadePercent(), 19.0f / 20.0f, "the fade");

	const spd::ArrayList<spd::String> imm = mi->immunities();
	checkInt(imm.size(), 6, "the six ported RESISTS members");
	check(imm.contains(spd::String(kMagicalSleepName)),
	      "immunities name MagicalSleep");
	check(imm.contains(spd::String(kCharmName)), "immunities name Charm");

	noosa::Image icon;
	mi->tintIcon(icon);

	mi->detach();
	checkInt(hero->HT, 20, "detach refreshes the Hero's HT again");
}

void testScrollEmpower() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	const auto ch = makeChar(5, 5, 10, 10);

	const auto se = std::make_shared<buffs::ScrollEmpower>();
	check(se->attachTo(*ch), "ScrollEmpower attaches");
	check(se->type == buffs::Buff::buffType::POSITIVE,
	      "ScrollEmpower is POSITIVE");
	checkInt(se->icon(), ui::BuffIndicator::WAND, "ScrollEmpower icon");
	checkNear(se->iconFadePercent(), 1.0f,
	          "an empty counter is fully faded");
	checkStr(se->iconTextDisplay(), "0", "the icon text is the count");

	se->reset(3);
	checkStr(se->iconTextDisplay(), "3", "reset sets the count");
	checkNear(se->iconFadePercent(), 0.0f, "three left does not fade");
	se->reset(1);
	checkStr(se->iconTextDisplay(), "3", "reset keeps the larger count");
	se->reset(5);
	checkStr(se->iconTextDisplay(), "5", "reset raises the count");
	check(!se->desc().isEmpty(), "desc has text");

	se->use();
	se->use();
	se->use();
	se->use();
	check(ch->buff(kScrollEmpowerName) != nullptr,
	      "still attached with one left");
	se->use();
	check(ch->buff(kScrollEmpowerName) == nullptr,
	      "use() detaches at zero");

	// The "left" key round-trips.
	const auto se2 = std::make_shared<buffs::ScrollEmpower>();
	se2->reset(2);
	spd::Bundle saved;
	se2->storeInBundle(saved);
	check(saved.contains("left"), "ScrollEmpower saves left");
	const auto se3 = std::make_shared<buffs::ScrollEmpower>();
	se3->restoreFromBundle(saved);
	checkStr(se3->iconTextDisplay(), "2", "ScrollEmpower restores left");

	noosa::Image icon;
	se3->tintIcon(icon);
}

void testTimeStasis() {
	resetWorld();
	Dungeon::level = makeOpenLevel();
	const auto hero = makeHero(5, 5);
	hero->HP = 20;
	hero->HT = 20;
	Dungeon::hero = hero;
	// Char::isImmune asks glyphLevel(), which goes through Dungeon::heroChar();
	// with Dungeon.hero set, the provider must be installed too.
	g_heroStandIn = hero.get();
	Dungeon::setHeroCharProvider(&heroStandIn);

	const auto ts = std::make_shared<buffs::TimeStasis>();
	ObserveScope scope;
	check(ts->attachTo(*hero), "TimeStasis attaches");
	check(ts->type == buffs::Buff::buffType::POSITIVE,
	      "TimeStasis is POSITIVE");
	checkInt(ts->actPriority(), actors::Actor::BUFF_PRIO - 3,
	         "it acts after every other buff");
	checkInt(hero->invisible, 1, "attach makes the target invisible");
	checkInt(hero->paralysed, 1, "attach paralyses the target");
	checkInt(g_observeCalls, 1, "attach observes when a hero exists");
	ts->fx(false);  // both counters positive: Java removes nothing

	// spend(): the hunger top-up. The buff is driven through the factory --
	// the Java call site that dispatches to the concrete spend().
	const auto hunger = std::make_shared<buffs::Hunger>();
	check(hunger->attachTo(*hero), "Hunger attaches");
	hunger->affectHunger(-100.0f);
	checkInt(hunger->hunger(), 100, "the meter starts at 100");
	const spd::Ref<buffs::TimeStasis> reused =
		buffs::Buff::affect<buffs::TimeStasis>(hero->shared_from_this(),
		                                       kTimeStasisName, 5.0f);
	check(reused.get() == ts.get(), "affect reuses the attached instance");
	checkInt(hunger->hunger(), 95,
	         "spend() fed 5 points of cooldown to Hunger");

	ts->detach();
	checkInt(hero->invisible, 0, "detach releases invisibility");
	checkInt(hero->paralysed, 0, "detach releases paralysis");
	checkInt(g_observeCalls, 2, "detach observes");
}

}  // namespace

int main() {
	testRegistry();
	testIndicatorConstants();
	testHunger();
	testRegeneration();
	testWellFed();
	testMindVision();
	testMagicalSight();
	testDrowsy();
	testMagicImmune();
	testScrollEmpower();
	testTimeStasis();

	std::printf("wave 28A buff tests: %d checks, %d failures\n", g_checks,
	            g_failures);
	return g_failures == 0 ? 0 : 1;
}
