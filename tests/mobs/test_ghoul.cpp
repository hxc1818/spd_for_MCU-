// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul
// and its nested Ghoul$GhoulLifeLink (Ghoul.java v4.0.3, 377 lines).
//
// WHAT THIS PINS
//  1. The instance initializer: HP = HT = 45, defenseSkill 20, EXP 5, maxLvl
//     20, Gold loot at 0.2f, GhoulSprite, UNDEAD, ENEMY, SLEEPING, and the
//     partner/downed fields at their Java defaults.
//  2. damageRoll() = NormalIntRange(16,22), attackSkill() = 24, drRoll()'s
//     draw order (Char::drRoll first, then NormalIntRange(0,4)) and
//     spawningWeight() = 0.5f.
//  3. act()'s child spawn on a controlled level: the child joins
//     Dungeon.level.mobs, lands on Random.element(pos+1,pos-1,pos+width,
//     pos-width) (the only RNG draw), and both partnerIDs are set. A parent
//     that already has a partner spawns nothing.
//  4. The Ghoul.Sleeping partner wake: a non-sleeping partner flips the
//     sleeper to WANDERING with the partner's cell as target and spends no
//     time; a sleeping partner falls through to Mob.Sleeping (TICK).
//  5. The Ghoul.Wandering partner chase: a wandering partner whose target is
//     more than one cell away (or a non-wandering partner) is walked toward,
//     spending 1/speed; otherwise Mob.Wandering runs.
//  6. die()'s life-link branch: the dying ghoul leaves Actor and level.mobs,
//     stays "alive" but inactive, and the partner gets Ghoul$GhoulLifeLink
//     with turnsToRevive = timesDowned*5. The link's countdown, revival
//     (HP = round(HT/10), Actor + level re-entry, link detached), the pit
//     death path, and relinking to another eligible host on detach.
//  7. The partner_id/times_downed save keys, the link's ghoul/left keys, and
//     the registry round-trip of both the Ghoul and its "$" binary name.
//  8. act()'s Pushing tail and GhoulLifeLink::fx with real sprites: a linked
//     GhoulSprite makes act() schedule one Pushing for the child, and a live
//     GameScene lets fx(true) link and crumple the downed ghoul's sprite.
//
// FATAL PATHS (re-exec'd child only, never in-process):
//  * GhoulLifeLink::fx(true) without a live GameScene throws Java's NPE
//    (GameScene.addSprite dereferences scene).
//  * GhoulLifeLink::restoreFromBundle() with no "ghoul" member refuses (NPE).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/SacrificialFire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Ghoul.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GhoulSprite.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/utils/Random.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace sprites = actors::sprites;
namespace scenes = game::scenes;
namespace noosa = spd::game::com::watabou::noosa;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestLevel;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul";
const char* const kLifeLinkName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul$GhoulLifeLink";
const char* const kPushingName =
	"com.shatteredpixel.shatteredpixeldungeon.effects.Pushing";
const char* const kDKGhoulName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKGhoul";
const char* const kSacrificialFireMarked =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	"SacrificialFire$Marked";
const char* const kDuelParticipant =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"duelist.Challenge$DuelParticipant";
const char* const kSpectatorFreeze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"duelist.Challenge$SpectatorFreeze";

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

int32_t bits(float f) {
	int32_t b;
	std::memcpy(&b, &f, sizeof(b));
	return b;
}

void checkBits(float got, int32_t wantBits, const char* what) {
	++g_checks;
	if (bits(got) != wantBits) {
		std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
		             static_cast<unsigned>(bits(got)),
		             static_cast<unsigned>(wantBits));
		++g_failures;
	}
}

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, no limited drops, the default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	watabou::Random::resetGenerators();
}

// A fully open 9x9 floor, installed as Dungeon.level.
spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

// A Ghoul on an interior cell, in level.mobs and (optionally) the scheduler.
spd::Ref<mobs::Ghoul> addGhoul(const spd::Ref<TestLevel>& level, int32_t pos,
                              bool toActor = true) {
	const auto g = spd::makeRef<mobs::Ghoul>();
	g->pos = pos;
	level->mobs.add(g);
	if (toActor) actors::Actor::add(g);
	return g;
}

// Replays n draws of f from one seed, restoring the previous generator.
template <class F>
std::vector<int32_t> replay(int64_t seed, int n, F f) {
	std::vector<int32_t> out;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < n; i++) out.push_back(f());
	watabou::Random::popGenerator();
	return out;
}

mobs::Mob* findMobExcept(const spd::Ref<TestLevel>& level,
                         const spd::Ref<mobs::Mob>& parent) {
	for (const spd::Ref<mobs::Mob>& m : level->mobs) {
		if (m.get() != parent.get()) return m.get();
	}
	return nullptr;
}

spd::Ref<mobs::Ghoul::GhoulLifeLink> lifeLinkOf(actors::Char& c) {
	for (const spd::Ref<buffs::Buff>& b : c.buffs(kLifeLinkName)) {
		return std::static_pointer_cast<mobs::Ghoul::GhoulLifeLink>(b);
	}
	return nullptr;
}

// Attaches a test buff whose -fno-rtti identity is exactly `name`.
void attachNamed(actors::Char& target, const char* name) {
	const spd::Ref<testmobs::bufftest::NamedBuff> b =
		spd::makeRef<testmobs::bufftest::NamedBuff>(name);
	b->attachTo(target);
}

// Test subclass exposing the protected onRemove hook.
class TestGhoul : public mobs::Ghoul {
public:
	void runOnRemove() { onRemove(); }
};

// Test subclass that claims the unported DwarfKing$DKGhoul identity, so the
// exact-name stand-in for `instanceof Ghoul` can be exercised.
class TestDKGhoul : public mobs::Ghoul {
public:
	const char* javaClassName() const override { return kDKGhoulName; }
};

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto ghoul = spd::makeRef<mobs::Ghoul>();

	checkEq(ghoul->HP, 45, "Ghoul HP");
	checkEq(ghoul->HT, 45, "Ghoul HT");
	checkEq(ghoul->defenseSkill_, 20, "Ghoul defenseSkill field");
	checkEq(ghoul->EXP, 5, "Ghoul EXP");
	checkEq(ghoul->maxLvl, 20, "Ghoul maxLvl");
	check(ghoul->loot != nullptr &&
	          std::strcmp(ghoul->loot,
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "Gold") == 0,
	      "Ghoul loot Class slot is Gold");
	check(!ghoul->lootCategory.has_value(),
	      "Ghoul has no Generator.Category loot");
	checkBits(ghoul->lootChance_, bits(0.2f), "Ghoul lootChance 0.2f");
	check(ghoul->spriteClass != nullptr &&
	          std::strcmp(ghoul->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "GhoulSprite") == 0,
	      "Ghoul spriteClass is GhoulSprite");
	check(ghoul->alignment == actors::Char::Alignment::ENEMY,
	      "Ghoul alignment ENEMY (Mob's constructor)");
	check(ghoul->properties().contains(actors::Char::Property::UNDEAD),
	      "Ghoul has the UNDEAD property");
	check(ghoul->state == ghoul->SLEEPING, "Ghoul starts SLEEPING");
	checkEq(ghoul->partnerID, -1, "partnerID starts -1");
	checkEq(ghoul->timesDowned, 0, "timesDowned starts 0");
	check(!ghoul->beingLifeLinked, "beingLifeLinked starts false");
	check(std::strcmp(ghoul->javaClassName(), kName) == 0,
	      "Ghoul javaClassName");
}

// ---------------------------------------------------------------------------
// 2. Combat numbers
// ---------------------------------------------------------------------------

void testCombatNumbers() {
	resetWorld();
	const auto ghoul = spd::makeRef<mobs::Ghoul>();
	const int64_t seed = 0x600d1234;
	constexpr int kDraws = 200;

	const std::vector<int32_t> damage = replay(
		seed, kDraws, [&] { return ghoul->damageRoll(); });
	const std::vector<int32_t> damageExpected = replay(
		seed, kDraws, [] { return watabou::Random::NormalIntRange(16, 22); });
	check(damage == damageExpected,
	      "damageRoll is exactly NormalIntRange(16,22)");

	checkEq(ghoul->attackSkill(nullptr), 24, "attackSkill(null) = 24");

	// Java: super.drRoll() (Char draws NormalIntRange(0,0)) THEN (0,4).
	const std::vector<int32_t> dr =
		replay(seed, kDraws, [&] { return ghoul->drRoll(); });
	const std::vector<int32_t> drExpected = replay(seed, kDraws, [] {
		// Java evaluates the operands left to right; C++ does not.
		const int32_t charRoll = watabou::Random::NormalIntRange(0, 0);
		const int32_t ghoulRoll = watabou::Random::NormalIntRange(0, 4);
		return charRoll + ghoulRoll;
	});
	check(dr == drExpected, "drRoll draws Char::drRoll then (0,4)");

	checkBits(ghoul->spawningWeight(), bits(0.5f),
	          "spawningWeight is 0.5f");
}

// ---------------------------------------------------------------------------
// 3. act() child spawn
// ---------------------------------------------------------------------------

void testActSpawnsChild() {
	resetWorld();
	const auto level = openLevel();
	const auto parent = addGhoul(level, 40);

	const int64_t seed = 0x9a771234;
	watabou::Random::pushGenerator(seed);
	const int32_t expectedIdx = watabou::Random::Int(4);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const bool acted = parent->act();
	watabou::Random::popGenerator();

	check(acted, "Ghoul::act returns Mob::act's result");
	checkEq(static_cast<long long>(level->mobs.size()), 2,
	        "act registered a child on the level");

	// act() spawns the child with spd::makeRef<Ghoul>(), so the found Mob is a
	// Ghoul: keep the Ghoul type to read partnerID (a Ghoul member, not Mob's).
	mobs::Ghoul* const child =
		static_cast<mobs::Ghoul*>(findMobExcept(level, parent));
	check(child != nullptr, "the child is on the level");
	if (child != nullptr) {
		// Java's neighbours order: pos+1, pos-1, pos+width, pos-width.
		const int32_t candidates[4] = {41, 39, 49, 31};
		checkEq(child->pos, candidates[expectedIdx],
		        "child.pos is Random.element(neighbours)");
		checkEq(parent->partnerID, child->id(), "parent.partnerID = child.id");
		checkEq(child->partnerID, parent->id(), "child.partnerID = parent.id");
		check(child->state == child->SLEEPING,
		      "a sleeping parent's child starts SLEEPING");
		checkEq(child->HP, 45, "the child starts at full HP");
	}

	// A parent that already has a partner creates nothing.
	const auto parent2 = addGhoul(level, 60);
	parent2->partnerID = 123;
	const std::size_t before = level->mobs.size();
	(void)parent2->act();
	checkEq(static_cast<long long>(level->mobs.size()),
	        static_cast<long long>(before),
	        "a partnered parent spawns no child");
}

void testActChildStateFollowsParent() {
	resetWorld();
	const auto level = openLevel();
	const auto parent = addGhoul(level, 40);
	// A wandering parent gives its child WANDERING (Java :124-126).
	parent->state = parent->WANDERING;

	watabou::Random::pushGenerator(0x5151);
	(void)parent->act();
	watabou::Random::popGenerator();

	mobs::Mob* const child = findMobExcept(level, parent);
	check(child != nullptr, "the wandering parent spawned a child");
	if (child != nullptr) {
		check(child->state == child->WANDERING,
		      "a non-sleeping parent's child starts WANDERING");
	}
}

// act()'s Pushing tail (Java :133-135): with a visible sprite the child spawn
// also schedules one Pushing. Wave 66 replaced the old bogus
// (CharSprite*)1 fatal case -- which only "passed" by crashing -- with this
// real GhoulSprite.
void testActSpriteSchedulesPushing() {
	resetWorld();
	const auto level = openLevel();
	const auto parent = addGhoul(level, 40);

	const auto sprite = spd::makeRef<sprites::GhoulSprite>();
	sprite->link(*parent);
	sprite->visible = true;

	watabou::Random::pushGenerator(0xA11CE);
	const bool acted = parent->act();
	watabou::Random::popGenerator();
	check(acted, "act() with a linked sprite returns Mob::act's result");

	mobs::Mob* const child = findMobExcept(level, parent);
	check(child != nullptr, "the sprited parent spawned a child");

	int pushing = 0;
	for (const spd::Ref<actors::Actor>& a : actors::Actor::all()) {
		if (a != nullptr && a->javaClassName() != nullptr &&
		    std::strcmp(a->javaClassName(), kPushingName) == 0) {
			++pushing;
		}
	}
	checkEq(pushing, 1, "a visible GhoulSprite schedules one Pushing");

	// The sprite is owned here; drop the raw back-reference before it dies.
	static_cast<actors::Char&>(*parent).sprite = nullptr;
}

// ---------------------------------------------------------------------------
// 4. Ghoul.Sleeping partner wake
// ---------------------------------------------------------------------------

void testSleepingPartnerWake() {
	resetWorld();
	const auto level = openLevel();
	const auto sleeper = addGhoul(level, 40);
	const auto partner = addGhoul(level, 42);

	sleeper->partnerID = partner->id();
	partner->state = partner->HUNTING;
	sleeper->state = sleeper->SLEEPING;

	const float before = sleeper->cooldown();
	const bool acted = sleeper->SLEEPING->act(false, false);

	check(acted, "the partner-aware Sleeping::act returns true");
	check(sleeper->state == sleeper->WANDERING,
	      "a non-sleeping partner wakes the sleeper to WANDERING");
	checkEq(sleeper->target, partner->pos,
	        "the awakened sleeper targets the partner");
	checkBits(sleeper->cooldown(), bits(before),
	          "the partner branch spends no time");

	// A sleeping partner falls through to Mob.Sleeping: TICK is spent.
	sleeper->state = sleeper->SLEEPING;
	partner->state = partner->SLEEPING;
	const float beforeFallback = sleeper->cooldown();
	const bool fellThrough = sleeper->SLEEPING->act(false, false);
	check(fellThrough, "the fallback Sleeping::act returns true");
	check(sleeper->state == sleeper->SLEEPING,
	      "a sleeping partner leaves the sleeper asleep");
	checkBits(sleeper->cooldown() - beforeFallback, bits(1.0f),
	          "the fallback spends TICK");
}

// ---------------------------------------------------------------------------
// 5. Ghoul.Wandering partner chase
// ---------------------------------------------------------------------------

void testWanderingPartnerChase() {
	resetWorld();
	const auto level = openLevel();
	const auto walker = addGhoul(level, 40);
	const auto partner = addGhoul(level, 34);
	walker->fieldOfView.assign(static_cast<std::size_t>(level->length()), 0);
	partner->fieldOfView.assign(static_cast<std::size_t>(level->length()), 0);

	// addGhoul() does not link partners the way Ghoul::act() does, so the
	// chase branch's Actor.findById(partnerID) needs the id set explicitly.
	walker->partnerID = partner->id();
	walker->state = walker->WANDERING;
	partner->state = partner->WANDERING;
	partner->target = 38;  // two cells from the walker

	const int oldPos = walker->pos;
	const bool acted = walker->WANDERING->act(false, false);

	check(acted, "the partner-chasing Wandering::act returns true");
	check(walker->target == partner->pos,
	      "the walker targets its partner's cell");
	check(walker->pos != oldPos, "the walker stepped toward the partner");
	checkBits(walker->cooldown(), bits(1.0f),
	          "the chase spends 1/speed");

	// A partner that is not wandering triggers the chase too, even when its
	// target is adjacent.
	resetWorld();
	const auto level2 = openLevel();
	const auto walker2 = addGhoul(level2, 40);
	const auto partner2 = addGhoul(level2, 34);
	walker2->fieldOfView.assign(static_cast<std::size_t>(level2->length()), 0);
	partner2->fieldOfView.assign(static_cast<std::size_t>(level2->length()), 0);
	walker2->partnerID = partner2->id();
	walker2->state = walker2->WANDERING;
	partner2->state = partner2->HUNTING;
	partner2->target = 41;

	const bool chased = walker2->WANDERING->act(false, false);
	check(chased, "a non-wandering partner is chased");
	check(walker2->target == partner2->pos,
	      "the non-wandering partner's cell is the target");

	// Otherwise Mob.Wandering runs: an adjacent target is stepped into.
	resetWorld();
	const auto level3 = openLevel();
	const auto walker3 = addGhoul(level3, 40);
	const auto partner3 = addGhoul(level3, 30);
	walker3->fieldOfView.assign(static_cast<std::size_t>(level3->length()), 0);
	partner3->fieldOfView.assign(static_cast<std::size_t>(level3->length()), 0);
	walker3->partnerID = partner3->id();
	walker3->state = walker3->WANDERING;
	walker3->target = 41;
	partner3->state = partner3->WANDERING;
	partner3->target = 41;  // exactly one cell from the walker

	const bool superActed = walker3->WANDERING->act(false, false);
	check(superActed, "the fallthrough Wandering::act returns true");
	checkEq(walker3->pos, 41, "the fallthrough steps into the adjacent target");
}

// ---------------------------------------------------------------------------
// 6. die() life-link, countdown, revival, pit, relink
// ---------------------------------------------------------------------------

void testDieLifeLinks() {
	resetWorld();
	const auto level = openLevel();
	const auto host = addGhoul(level, 40);
	const auto downed = addGhoul(level, 41);
	// Model the real trigger: die() is called at 0 HP, and beingLifeLinked is
	// what keeps isAlive() true afterwards.
	downed->HP = 0;

	downed->die();

	check(downed->beingLifeLinked, "die() life-links instead of dying");
	checkEq(downed->timesDowned, 1, "timesDowned increments");
	check(!level->mobs.contains(downed),
	      "the downed ghoul leaves Dungeon.level.mobs");
	check(actors::Actor::findById(downed->id()) == nullptr,
	      "the downed ghoul leaves the scheduler");

	const auto link = lifeLinkOf(*host);
	check(link != nullptr, "the host carries Ghoul$GhoulLifeLink");
	if (link == nullptr) return;

	checkEq(link->turnsToRevive, 5, "the link starts at timesDowned*5");
	check(link->ghoul.get() == downed.get(),
	      "the link points at the downed ghoul");
	check(downed->isAlive(), "a downed ghoul is still alive");
	check(!downed->isActive(), "a downed ghoul is not active");
	check(std::strcmp(downed->javaClassName(), kName) == 0,
	      "a downed ghoul is still a Ghoul");

	// A normal turn counts down and spends TICK.
	const float before = link->cooldown();
	check(link->act(), "the link's act returns true");
	checkEq(link->turnsToRevive, 4, "the link counts down");
	checkBits(link->cooldown() - before, bits(1.0f),
	          "the link spends TICK");

	// DuelParticipant freezes the countdown.
	attachNamed(*host, kDuelParticipant);
	const int frozen = link->turnsToRevive;
	check(link->act(), "the frozen link's act returns true");
	checkEq(link->turnsToRevive, frozen,
	        "a duel-frozen host does not count down");
	// Mob::remove overrides Char::remove and takes the Buff Ref, hiding the
	// const char* overload: pass the attached buff itself.
	host->remove(host->buff(kDuelParticipant));

	// One turn left: the ghoul revives at HT/10.
	link->set(1, downed);
	check(link->act(), "the reviving act returns true");
	check(!downed->beingLifeLinked, "revival clears beingLifeLinked");
	checkEq(downed->HP, 5, "revival restores round(HT/10)");
	check(level->mobs.contains(downed), "the revived ghoul re-enters the level");
	check(actors::Actor::findById(downed->id()) != nullptr &&
	          actors::Actor::findById(downed->id())->asChar() == downed.get(),
	      "the revived ghoul re-enters the scheduler");
	check(lifeLinkOf(*host) == nullptr, "the link detaches on revival");
}

void testPitKillsDownedGhoul() {
	resetWorld();
	const auto level = openLevel();
	const auto host = addGhoul(level, 40);
	const auto downed = addGhoul(level, 41);
	host->alignment = actors::Char::Alignment::ALLY;
	downed->alignment = actors::Char::Alignment::ALLY;

	const auto link = buffs::Buff::affect<mobs::Ghoul::GhoulLifeLink>(
		host, kLifeLinkName);
	link->set(3, downed);
	level->pit[41] = 1;

	check(link->act(), "the pit act returns true");
	check(lifeLinkOf(*host) == nullptr, "the pit detaches the link");
	check(!downed->beingLifeLinked, "the pit clears beingLifeLinked");
	checkEq(downed->HP, 0, "the pit ghoul dies (HP 0)");
	check(!level->mobs.contains(downed), "the pit ghoul is gone from the level");
}

void testDetachRelinks() {
	resetWorld();
	const auto level = openLevel();
	const auto host1 = addGhoul(level, 40);
	const auto host2 = addGhoul(level, 44);
	const auto downed = addGhoul(level, 42);

	const auto link = buffs::Buff::affect<mobs::Ghoul::GhoulLifeLink>(
		host1, kLifeLinkName);
	link->set(4, downed);
	downed->beingLifeLinked = true;

	// Make the old host ineligible so searchForHost picks the other one.
	host1->alignment = actors::Char::Alignment::ALLY;
	downed->alignment = actors::Char::Alignment::ENEMY;
	host2->alignment = actors::Char::Alignment::ENEMY;

	link->detach();

	check(lifeLinkOf(*host1) == nullptr, "the old host lost the link");
	const auto moved = lifeLinkOf(*host2);
	check(moved != nullptr, "the link moved to the other host");
	if (moved != nullptr) {
		check(moved.get() == link.get(), "it is the same link object");
		check(moved->target == static_cast<actors::Char*>(host2.get()),
		      "the link's target is the new host");
	}
	check(downed->beingLifeLinked,
	      "relinking keeps the downed ghoul life-linked");
}

void testSearchHostFilters() {
	resetWorld();
	const auto level = openLevel();
	const auto frozen = addGhoul(level, 40);
	const auto wrongAlignment = addGhoul(level, 42);
	const auto good = addGhoul(level, 38);
	attachNamed(*frozen, kSpectatorFreeze);
	wrongAlignment->alignment = actors::Char::Alignment::ALLY;

	const auto dying = spd::makeRef<mobs::Ghoul>();
	dying->pos = 40;

	const auto found = mobs::Ghoul::GhoulLifeLink::searchForHost(*dying);
	check(found != nullptr, "searchForHost finds an eligible host");
	if (found != nullptr) {
		check(found.get() == good.get(),
		      "frozen and differently-aligned ghouls are skipped");
	}
}

// GhoulLifeLink::fx(true) with a live scene (Java :319-325): GameScene adds
// the missing sprite and the tail crumples it. The downed ghoul has left the
// level, so it is deliberately not in level.mobs.
void testFxAddsCrumpledSprite() {
	resetWorld();
	const auto level = openLevel();
	const auto scene = spd::makeRef<scenes::GameScene>();
	scene->mobs = spd::makeRef<noosa::Group>();
	scenes::GameScene::scene = scene.get();

	const auto downed = spd::makeRef<mobs::Ghoul>();
	downed->pos = 40;

	const auto link = spd::makeRef<mobs::Ghoul::GhoulLifeLink>();
	link->set(1, downed);
	link->fx(true);

	sprites::CharSprite* const sprite =
		static_cast<actors::Char&>(*downed).sprite;
	check(sprite != nullptr, "fx(true) links the downed ghoul's sprite");
	check(scene->charSprite(downed.get()) == sprite,
	      "the new sprite is tracked by the scene");
	check(scene->mobSpriteCount() == 1, "exactly one mob sprite is tracked");
	check(sprite != nullptr && !sprite->looping(),
	      "fx's tail plays the non-looping crumple animation");

	// Calling it again with a sprite present is Java's no-op.
	sprites::CharSprite* const before =
		static_cast<actors::Char&>(*downed).sprite;
	link->fx(true);
	check(static_cast<actors::Char&>(*downed).sprite == before,
	      "fx(true) with a sprite is a no-op");

	// fx(false) is a no-op too.
	link->fx(false);
	check(static_cast<actors::Char&>(*downed).sprite == before,
	      "fx(false) is a no-op");

	scenes::GameScene::scene = nullptr;
	static_cast<actors::Char&>(*downed).sprite = nullptr;
}

// ---------------------------------------------------------------------------
// 7. Save round-trips and registry
// ---------------------------------------------------------------------------

void testGhoulSave() {
	resetWorld();
	const auto ghoul = spd::makeRef<mobs::Ghoul>();
	ghoul->partnerID = 7;
	ghoul->timesDowned = 3;

	spd::Bundle bundle;
	ghoul->storeInBundle(bundle);
	check(bundle.contains("partner_id"), "Ghoul writes partner_id");
	check(bundle.contains("times_downed"), "Ghoul writes times_downed");
	checkEq(bundle.getInt("partner_id"), 7, "partner_id value");
	checkEq(bundle.getInt("times_downed"), 3, "times_downed value");

	const auto restored = spd::makeRef<mobs::Ghoul>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->partnerID, 7, "partner_id round-trips");
	checkEq(restored->timesDowned, 3, "times_downed round-trips");
}

void testLifeLinkSave() {
	resetWorld();
	const auto downed = spd::makeRef<mobs::Ghoul>();
	downed->partnerID = 9;

	const auto link = spd::makeRef<mobs::Ghoul::GhoulLifeLink>();
	link->set(6, downed);

	spd::Bundle bundle;
	link->storeInBundle(bundle);
	check(bundle.contains("ghoul"), "the link writes ghoul");
	check(bundle.contains("left"), "the link writes left");
	checkEq(bundle.getInt("left"), 6, "left value");

	const auto restored = spd::makeRef<mobs::Ghoul::GhoulLifeLink>();
	restored->restoreFromBundle(bundle);
	check(restored->ghoul != nullptr, "ghoul restores");
	if (restored->ghoul != nullptr) {
		check(restored->ghoul->beingLifeLinked,
		      "restore marks the ghoul beingLifeLinked");
		checkEq(restored->ghoul->partnerID, 9,
		        "the nested ghoul's partner_id round-trips");
	}
	checkEq(restored->turnsToRevive, 6, "left round-trips");
}

void testHostSaveRestoresLink() {
	resetWorld();
	const auto host = spd::makeRef<mobs::Ghoul>();
	host->pos = 40;
	const auto downed = spd::makeRef<mobs::Ghoul>();
	downed->partnerID = 11;

	const auto link = buffs::Buff::affect<mobs::Ghoul::GhoulLifeLink>(
		host, kLifeLinkName);
	link->set(2, downed);

	spd::Bundle bundle;
	host->storeInBundle(bundle);

	const auto restoredHost = spd::makeRef<mobs::Ghoul>();
	restoredHost->restoreFromBundle(bundle);

	const auto restored = lifeLinkOf(*restoredHost);
	check(restored != nullptr, "the host's save restores the link");
	if (restored != nullptr) {
		checkEq(restored->turnsToRevive, 2, "the restored link's turns");
		check(restored->ghoul != nullptr, "the restored link has a ghoul");
		if (restored->ghoul != nullptr) {
			check(restored->ghoul->beingLifeLinked,
			      "the restored ghoul is beingLifeLinked");
			checkEq(restored->ghoul->partnerID, 11,
			        "the restored ghoul's partner_id");
		}
	}
}

void testRegistry() {
	resetWorld();
	// Force the Ghoul TU into this link: its static registrations live there.
	const auto probe = spd::makeRef<mobs::Ghoul>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kName);
	check(raw != nullptr, "Ghoul is registered");
	if (raw != nullptr) {
		check(std::strcmp(raw->javaClassName(), kName) == 0,
		      "the registry built a Ghoul");
	}

	spd::Bundlable* const rawLink = spd::newInstance(kLifeLinkName);
	check(rawLink != nullptr, "Ghoul$GhoulLifeLink is registered");
	if (rawLink != nullptr) {
		check(std::strcmp(rawLink->javaClassName(), kLifeLinkName) == 0,
		      "the registry built a GhoulLifeLink");
		auto* const link =
			static_cast<mobs::Ghoul::GhoulLifeLink*>(rawLink);
		link->set(8, spd::makeRef<mobs::Ghoul>());

		spd::Bundle parent;
		parent.putBundlable("buff", link);
		spd::Bundlable* const raw2 = parent.get("buff");
		check(raw2 != nullptr, "the link registry name resolves");
		if (raw2 != nullptr) {
			spd::Bundle inner = parent.getBundle("buff");
			raw2->restoreFromBundle(inner);
			auto* const restored =
				static_cast<mobs::Ghoul::GhoulLifeLink*>(raw2);
			checkEq(restored->turnsToRevive, 8,
			        "the registry link's left round-trips");
		}
	}
}

// ---------------------------------------------------------------------------
// 8. onRemove of a life-linked ghoul carrying SacrificialFire.Marked
// ---------------------------------------------------------------------------

void testMarkedOnRemove() {
	resetWorld();
	const auto ghoul = spd::makeRef<TestGhoul>();
	ghoul->beingLifeLinked = true;
	ghoul->timesDowned = 2;

	// Java's Marked is a real FlavourBuff; attach it directly (no registry).
	const spd::Ref<game::actors::blobs::SacrificialFire::Marked> marked =
		spd::makeRef<game::actors::blobs::SacrificialFire::Marked>();
	marked->attachTo(*ghoul);
	const float before = marked->cooldown();

	ghoul->runOnRemove();

	check(ghoul->buff(kSacrificialFireMarked) != nullptr,
	      "onRemove keeps the Marked attached");
	const float delta = marked->cooldown() - before;
	check(delta > 9.99f && delta < 10.01f,
	      "onRemove prolongs the Marked by timesDowned*5 = 10 turns");
}

// ---------------------------------------------------------------------------
// 9. Fatal paths -- re-exec'd children only
// ---------------------------------------------------------------------------

void caseFxSprite() {
	resetWorld();
	const auto downed = spd::makeRef<mobs::Ghoul>();
	const auto link = spd::makeRef<mobs::Ghoul::GhoulLifeLink>();
	link->set(1, downed);
	link->fx(true);  // no live GameScene: addSprite throws Java's NPE
}

void caseRestoreMissingGhoul() {
	resetWorld();
	const auto link = spd::makeRef<mobs::Ghoul::GhoulLifeLink>();
	spd::Bundle bundle;
	link->restoreFromBundle(bundle);  // null "ghoul" -> NPE
}

void testDKGhoulHost() {
	resetWorld();
	const auto level = openLevel();
	const auto dk = spd::makeRef<TestDKGhoul>();
	dk->pos = 40;
	level->mobs.add(dk);
	actors::Actor::add(dk);

	const auto dying = spd::makeRef<mobs::Ghoul>();
	dying->pos = 41;
	const auto found = mobs::Ghoul::GhoulLifeLink::searchForHost(*dying);
	check(found != nullptr, "searchForHost accepts a DKGhoul host");
	check(found == dk, "the found host is the DKGhoul");
}

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
	if (std::string(name) == "fxSprite") {
		std::fprintf(stderr, "fatal-case fxSprite: entering\n");
		caseFxSprite();
		std::fprintf(stderr, "fatal-case fxSprite: SURVIVED, expected abort\n");
		return kSurvived;
	}
	if (std::string(name) == "restoreMissingGhoul") {
		std::fprintf(stderr, "fatal-case restoreMissingGhoul: entering\n");
		caseRestoreMissingGhoul();
		std::fprintf(stderr,
		             "fatal-case restoreMissingGhoul: SURVIVED, expected "
		             "abort\n");
		return kSurvived;
	}
	std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
	return kBadCase;
}

std::string selfExePath() {
#if defined(_WIN32)
	char buf[MAX_PATH];
	DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
	if (n == 0 || n >= MAX_PATH) return std::string();
	return std::string(buf, n);
#else
	char buf[4096];
	ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
	if (n <= 0) return std::string();
	buf[n] = '\0';
	return std::string(buf, static_cast<std::size_t>(n));
#endif
}

void runFatalCase(const char* name, const char* what) {
	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		++g_failures;
		return;
	}
	const std::string cmd = "\"" + exe + "\" " + name;
	const int rc = std::system(cmd.c_str());
	const bool died = rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
	std::printf("  %-20s -> child exit %d (%s)\n", name, rc,
	            died ? "aborted as expected" : "DID NOT ABORT");
	check(died, what);
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testDefaults();
	testCombatNumbers();
	testActSpawnsChild();
	testActChildStateFollowsParent();
	testSleepingPartnerWake();
	testWanderingPartnerChase();
	testActSpriteSchedulesPushing();
	testDieLifeLinks();
	testPitKillsDownedGhoul();
	testDetachRelinks();
	testSearchHostFilters();
	testFxAddsCrumpledSprite();
	testGhoulSave();
	testLifeLinkSave();
	testHostSaveRestoresLink();
	testDKGhoulHost();
	testRegistry();
	testMarkedOnRemove();

	runFatalCase("fxSprite",
	             "GhoulLifeLink::fx throws Java's NPE without a GameScene");
	runFatalCase("restoreMissingGhoul",
	             "GhoulLifeLink::restoreFromBundle refuses on a missing ghoul");

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
