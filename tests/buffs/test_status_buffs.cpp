// Behaviour tests for the status buff batch: Charm, Dread and MagicalSleep.
//
// WHAT THIS PINS
//   1. Registry identity: all three dotted names resolve through
//      spd::newInstance and round-trip through javaClassName().
//   2. Charm: HEART icon, remaining-time fade, recover()'s ignore-next-hit /
//      5-turn spend / allied-source gate, the buffObject() seam, and both
//      save keys ("object", "ignore_allies").
//   3. Dread: TERROR icon, Terror override on attach, Terror immunity, the
//      timer/icon text/extend (Java's int += float truncation)/recover, act()
//      ticking inside the hero's FOV and near the hero, destroying a distant
//      unfocused Mob (half EXP), the red icon tint, and both save keys.
//   4. MagicalSleep: MAGIC_SLEEP icon, the paralysis count and Mob SLEEPING
//      state on attach, the wake-up detach, the full-HP ally release, ally
//      healing, Hero resting/healing, and the Sleep immunity gate.
//
// All actors stand on interior cells of a 10x10 map (x,y in [1..8]).
// Plain checks and a nonzero exit, like every suite here: no gtest.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "BuffTestFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Dread.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicalSleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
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

// The three production names the buffs answer to.
constexpr const char* kCharmName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
constexpr const char* kDreadName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";
constexpr const char* kMagicalSleepName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSleep";
constexpr const char* kTerrorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
constexpr const char* kSleepName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep";

// A concrete Mob: Mob itself stays abstract because Char keeps
// javaClassName() pure (Char.h:413).
class StatusTestMob : public actors::mobs::Mob {
public:
	const char* javaClassName() const override {
		return "com.spdtest.StatusTestMob";
	}
};

// The one live hero pointer the provider returns (HeroCharProvider is a
// plain function pointer, so it cannot capture).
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
	g_heroStandIn = nullptr;
}

std::shared_ptr<levels::BuffTestLevel> makeLevel() {
	const auto level = spd::makeRef<levels::BuffTestLevel>();
	level->setSize(10, 10);
	return level;
}

// Interior cell of the 10x10 map: x,y in [1..8].
int cell10(int x, int y) {
	return y * 10 + x;
}

// -- normal paths ------------------------------------------------------------

void testRegistry() {
	resetWorld();
	const char* const names[] = {kCharmName, kDreadName, kMagicalSleepName};
	for (const char* name : names) {
		spd::Bundlable* const b = spd::newInstance(name);
		check(b != nullptr, "registry constructs the status buff");
		if (b != nullptr) {
			check(std::strcmp(b->javaClassName(), name) == 0,
			      "registry class name round-trips");
			delete b;
		}
	}
}

void testCharm() {
	resetWorld();
	const auto ch = std::make_shared<actors::BuffTestChar>();
	ch->HP = 100;
	ch->HT = 100;
	ch->pos = 11;  // interior of the 5x5 fixture map

	const auto charm = std::make_shared<buffs::Charm>();
	check(charm->attachTo(*ch), "Charm attaches");
	check(charm->type == buffs::Buff::buffType::NEGATIVE,
	      "Charm is NEGATIVE");
	check(charm->announced, "Charm is announced");
	checkInt(charm->icon(), ui::BuffIndicator::HEART,
	         "Charm icon is BuffIndicator.HEART");
	checkInt(ui::BuffIndicator::HEART, 21,
	         "HEART keeps BuffIndicator.java's id 21");
	check(charm->iconFadePercent() > 0.0f, "a fresh Charm fades in");

	charm->object = ch->id();
	check(ch->isCharmedBy(*ch), "Charm.object feeds Char::isCharmedBy");
	checkInt(charm->buffObject(), charm->object,
	         "Charm answers the buffObject() seam");

	// The first hit after ignoreNextHit is swallowed...
	charm->ignoreNextHit = true;
	charm->recover(actors::Char::DamageSource(*ch));
	check(ch->buff(kCharmName) != nullptr, "the ignored hit keeps Charm");
	check(!charm->ignoreNextHit, "the ignored hit clears the flag");
	// ...the next one spends 5 turns and detaches from a fresh cooldown.
	charm->recover(actors::Char::DamageSource(*ch));
	check(ch->buff(kCharmName) == nullptr, "the next hit detaches Charm");

	// An allied source that is not the hero is ignored while the flag is set.
	const auto charm2 = std::make_shared<buffs::Charm>();
	check(charm2->attachTo(*ch), "a second Charm attaches");
	charm2->ignoreHeroAllies = true;
	const auto ally = std::make_shared<actors::BuffTestChar>();
	ally->alignment = actors::Char::Alignment::ALLY;
	ally->pos = 12;
	charm2->recover(actors::Char::DamageSource(*ally));
	check(ch->buff(kCharmName) == charm2,
	      "an allied non-hero source is ignored");

	// The hero itself is not ignored (src == Dungeon.hero skips the gate).
	g_heroStandIn = ally.get();
	Dungeon::setHeroCharProvider(&heroStandIn);
	charm2->recover(actors::Char::DamageSource(*ally));
	check(ch->buff(kCharmName) == nullptr, "the hero source is not ignored");

	// Both save keys round-trip.
	const auto charm3 = std::make_shared<buffs::Charm>();
	charm3->object = 7;
	charm3->ignoreHeroAllies = true;
	spd::Bundle saved;
	charm3->storeInBundle(saved);
	check(saved.contains("object") && saved.contains("ignore_allies"),
	      "Charm saves object and ignore_allies");
	const auto charm4 = std::make_shared<buffs::Charm>();
	charm4->restoreFromBundle(saved);
	checkInt(charm4->object, 7, "Charm restores object");
	check(charm4->ignoreHeroAllies, "Charm restores ignoreHeroAllies");
}

void testDread() {
	resetWorld();
	const auto level = makeLevel();
	Dungeon::level = level;

	const auto heroChar = spd::makeRef<actors::hero::Hero>();
	heroChar->pos = cell10(8, 8);
	g_heroStandIn = heroChar.get();
	Dungeon::setHeroCharProvider(&heroStandIn);

	const auto mob = spd::makeRef<StatusTestMob>();
	mob->pos = cell10(1, 1);
	level->mobs.add(mob);

	const auto terror = std::make_shared<buffs::Terror>();
	check(terror->attachTo(*mob), "Terror attaches before Dread");

	const auto dread = std::make_shared<buffs::Dread>();
	check(dread->attachTo(*mob), "Dread attaches");
	check(mob->buff(kTerrorName) == nullptr,
	      "Dread removes Terror on attach");
	check(mob->buff(kDreadName) == dread, "Dread is attached by name");
	check(dread->type == buffs::Buff::buffType::NEGATIVE,
	      "Dread is NEGATIVE");
	check(dread->announced, "Dread is announced");
	checkInt(dread->icon(), ui::BuffIndicator::TERROR,
	         "Dread icon is BuffIndicator.TERROR");
	checkInt(ui::BuffIndicator::TERROR, 10,
	         "TERROR keeps BuffIndicator.java's id 10");
	check(dread->immunities().contains(spd::String(kTerrorName)),
	      "Dread makes Terror an immunity");
	const auto terror2 = std::make_shared<buffs::Terror>();
	check(!terror2->attachTo(*mob),
	      "Terror is refused while Dread is attached");
	check(dread->iconTextDisplay().equals("20"),
	      "a fresh Dread shows 20 turns");
	check(dread->iconFadePercent() == 0.0f, "a fresh Dread is not faded");

	dread->extend(5.0f);
	check(dread->iconTextDisplay().equals("25"), "extend adds whole turns");
	dread->extend(-2.5f);
	check(dread->iconTextDisplay().equals("22"),
	      "extend truncates like Java's int += float");

	// In the hero's FOV only the timer ticks.
	level->heroFOV[static_cast<size_t>(mob->pos)] = 1;
	check(dread->act(), "Dread act returns true in FOV");
	check(dread->iconTextDisplay().equals("21"),
	      "a visible turn only ticks the timer");
	check(mob->buff(kDreadName) == dread,
	      "Dread stays attached while visible");

	// Out of FOV but closer than 6: still only the timer.
	heroChar->pos = cell10(2, 2);
	level->heroFOV[static_cast<size_t>(mob->pos)] = 0;
	dread->act();
	check(dread->iconTextDisplay().equals("20"),
	      "a near, unfocused turn ticks the timer");

	// Out of FOV and >= 6 away: the Mob is destroyed, half EXP.
	heroChar->pos = cell10(8, 8);
	mob->EXP = 10;
	// Keep Mob::destroy's hero tail quiet: only an ENEMY mob refuses there.
	mob->alignment = actors::Char::Alignment::ALLY;
	dread->act();
	checkInt(mob->EXP, 5, "the distant unfocused Mob loses half its EXP");
	checkInt(mob->HP, 0, "the distant unfocused Mob is destroyed");
	check(!level->mobs.contains(mob),
	      "destroy removed the Mob from Level.mobs");
	check(mob->buff(kDreadName) == nullptr,
	      "destroy detached the Dread");

	// recover(): 5 turns per hit, detach at zero.
	const auto mob2 = spd::makeRef<StatusTestMob>();
	mob2->pos = cell10(3, 3);
	const auto dread2 = std::make_shared<buffs::Dread>();
	check(dread2->attachTo(*mob2), "a second Dread attaches");
	for (int i = 0; i < 3; ++i) {
		dread2->recover();
	}
	check(dread2->iconTextDisplay().equals("5"),
	      "recover removes 5 turns each");
	dread2->recover();
	check(mob2->buff(kDreadName) == nullptr, "recover detaches at zero");

	// Save keys and the red icon tint.
	const auto dread3 = std::make_shared<buffs::Dread>();
	dread3->object = 9;
	dread3->extend(3.0f);
	spd::Bundle saved;
	dread3->storeInBundle(saved);
	check(saved.contains("left") && saved.contains("object"),
	      "Dread saves left and object");
	const auto dread4 = std::make_shared<buffs::Dread>();
	dread4->restoreFromBundle(saved);
	check(dread4->iconTextDisplay().equals("23"), "Dread restores left");
	checkInt(dread4->buffObject(), 9, "Dread restores object");

	noosa::Image icon;
	dread3->tintIcon(icon);
	check(icon.rm == 1.0f && icon.gm == 0.0f && icon.bm == 0.0f,
	      "Dread hardlights the icon red");
}

void testMagicalSleep() {
	resetWorld();
	const auto level = makeLevel();
	Dungeon::level = level;

	const auto mob = spd::makeRef<StatusTestMob>();
	mob->pos = cell10(2, 2);
	mob->HP = 5;
	mob->HT = 10;
	// Prove attach's own state write: Mob::add does not know MagicalSleep.
	mob->state = mob->WANDERING;

	const auto sleep = std::make_shared<buffs::MagicalSleep>();
	check(sleep->attachTo(*mob), "MagicalSleep attaches to a Mob");
	checkInt(mob->paralysed, 1, "attach counts Char.paralysed up");
	check(mob->state == mob->SLEEPING, "attach puts the Mob to SLEEPING");
	checkInt(sleep->icon(), ui::BuffIndicator::MAGIC_SLEEP,
	         "MagicalSleep icon is MAGIC_SLEEP");
	checkInt(ui::BuffIndicator::MAGIC_SLEEP, 30,
	         "MAGIC_SLEEP keeps BuffIndicator.java's id 30");

	// An enemy Mob is not healed, and SLEEPING keeps it asleep.
	check(sleep->act(), "act returns true");
	checkInt(mob->HP, 5, "a non-ally Mob is not healed");
	check(mob->buff(kMagicalSleepName) == sleep,
	      "the sleeping Mob keeps the buff");

	// Leaving SLEEPING wakes it up.
	mob->state = mob->WANDERING;
	check(sleep->act(), "the wake-up act returns true");
	check(mob->buff(kMagicalSleepName) == nullptr,
	      "leaving SLEEPING detaches");
	checkInt(mob->paralysed, 0, "detach releases the paralysis count");

	// A full-HP ally is released immediately (but attach reports true).
	const auto ally = spd::makeRef<StatusTestMob>();
	ally->pos = cell10(3, 3);
	ally->alignment = actors::Char::Alignment::ALLY;
	ally->HP = ally->HT = 10;
	const auto sleep2 = std::make_shared<buffs::MagicalSleep>();
	check(sleep2->attachTo(*ally), "attach reports true for a full-HP ally");
	check(ally->buff(kMagicalSleepName) == nullptr,
	      "a full-HP ally is released at once");
	checkInt(ally->paralysed, 0, "the immediate detach releases the count");
	check(ally->state == ally->WANDERING,
	      "the immediate detach clears SLEEPING");

	// A hurt ally heals the last point and wakes.
	ally->HP = ally->HT - 1;
	const auto sleep3 = std::make_shared<buffs::MagicalSleep>();
	check(sleep3->attachTo(*ally), "attach on a hurt ally");
	check(ally->state == ally->SLEEPING, "a hurt ally sleeps");
	sleep3->act();
	checkInt(ally->HP, ally->HT, "the ally heals one point");
	check(ally->buff(kMagicalSleepName) == nullptr,
	      "full HP wakes the ally");
	check(ally->state == ally->WANDERING, "waking restores WANDERING");

	// Hero: resting, one HP per turn, release at full.
	const auto heroChar = spd::makeRef<actors::hero::Hero>();
	heroChar->pos = cell10(4, 4);
	heroChar->HP = 5;
	heroChar->HT = 10;
	const auto sleep4 = std::make_shared<buffs::MagicalSleep>();
	check(sleep4->attachTo(*heroChar), "MagicalSleep attaches to the Hero");
	checkInt(heroChar->paralysed, 1, "the Hero is paralysed");
	for (int i = 0; i < 5; ++i) {
		sleep4->act();
	}
	checkInt(heroChar->HP, 10, "the Hero heals to full");
	check(heroChar->buff(kMagicalSleepName) == nullptr,
	      "the Hero wakes at full HP");
	check(!heroChar->resting, "waking clears Hero.resting");
	checkInt(heroChar->paralysed, 0,
	         "the Hero's paralysis count is released");

	// A full-HP Hero: attach true, released at once.
	heroChar->HP = heroChar->HT;
	const auto sleep5 = std::make_shared<buffs::MagicalSleep>();
	check(sleep5->attachTo(*heroChar),
	      "a full-HP Hero attach reports true");
	check(heroChar->buff(kMagicalSleepName) == nullptr,
	      "a full-HP Hero is released at once");
	checkInt(heroChar->paralysed, 0, "no paralysis is left behind");

	// Sleep immunity refuses the attach before any state changes.
	const auto immune = std::make_shared<actors::BuffTestChar>();
	immune->pos = 13;
	immune->addImmunity(kSleepName);
	const auto sleep6 = std::make_shared<buffs::MagicalSleep>();
	check(!sleep6->attachTo(*immune),
	      "a Sleep-immune char refuses MagicalSleep");
	checkInt(immune->paralysed, 0, "the refused attach changes nothing");

	// fx(false) with the headless null sprite is a no-op.
	sleep6->fx(false);
}

}  // namespace

int main() {
	testRegistry();
	testCharm();
	testDread();
	testMagicalSleep();

	std::printf("status buff tests: %d checks, %d failures\n", g_checks,
	            g_failures);
	return g_failures == 0 ? 0 : 1;
}
