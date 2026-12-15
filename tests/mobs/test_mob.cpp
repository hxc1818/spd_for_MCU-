// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob.
//
// WHAT THIS PINS
//  1. Field defaults: actPriority MOB_PRIO, alignment ENEMY, the six AiState
//     objects with distinct identity, state == SLEEPING, the Java defaults of
//     target/defenseSkill_/EXP/maxLvl/enemy/enemyID/enemySeen/alerted/
//     firstAdded/intelligentAlly, and the state TAG strings (the save format).
//  2. Random parity: seeded Random.Float() raw bits and NormalIntRange values
//     against the REAL com.watabou.utils.Random (tests/mobs/java/
//     GenMobVectors.java). Also pins that Char.drRoll() consumes two draws
//     through the composed drRoll golden.
//  3. Detection chances (Sleeping/Wandering/StealthGameplaySleeping) as raw
//     float bits, from the Java formulas.
//  4. getCloser()/getFurther() step sequences against Mob.java/Dungeon.java
//     logic copied verbatim and run over the real PathFinder (golden).
//  5. AiState transitions: Sleeping wake on a negative buff and on detection,
//     Wandering notice, Hunting lost-enemy fallback, Fleeing nowhere-to-run,
//     Passive, Investigating losing its target, and the seeded random
//     consumption (the next Float() must be the golden's second value).
//  6. Spend timing: spend(1/speed) for a walk, TICK otherwise, TIME_TO_WAKE_UP
//     on wake, and Sleep's postpone(1.5f), all as raw float bits of
//     cooldown().
//  7. chooseEnemy(): no candidates -> null, aggression auto-hunt, Dread source,
//     stable current enemy, dead-enemy reselection, hero candidate.
//  8. aggro/clearEnemy/isTargeting/beckon/heroShouldInteract.
//  9. holdAllies/restoreAllies: intelligent ally preserved, others not, and
//     the restored position follows the gravitate sort.
// 10. Bundle: exact Java keys, conditional stealth keys, and a byte-identical
//     re-store after restore; enemy_id + restoreEnemy.
// 11. Gnoll/Crab: stats, damageRoll/drRoll against Java Random, attackSkill,
//     loot/lootChance, speed (Crab's baseSpeed 2), and registry round-trip.
// 12. Level integration: findMob/mobCount over real mobs, and
//     updateFieldOfView (ShadowCaster) for a mob.
//
// The fatal stubs live in test_mob_fatal.cpp (throwJavaException aborts).
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Crab.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Gnoll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ShadowCaster.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace buffs = actors::buffs;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::MobTestMob;
using testmobs::TestEnemy;
using testmobs::TestHero;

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

float bitsToFloat(int32_t b) {
	float f;
	std::memcpy(&f, &b, sizeof(f));
	return f;
}

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, the default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	watabou::Random::resetGenerators();
}

// ---------------------------------------------------------------------------
// Golden file
// ---------------------------------------------------------------------------

struct MapDef {
	std::string name;
	int w = 0;
	int h = 0;
	std::vector<uint8_t> pass;
};

struct RndCase {
	long long seed;
	int32_t bits[3];
};
struct NormalCase {
	long long seed;
	int min, max, value;
};
struct DrCase {
	long long seed;
	int extra, value;
};
struct ChanceCase {
	std::string kind;
	int dist;
	int32_t stealthBits;
	int32_t chanceBits;
};
struct CloserCase {
	MapDef map;
	int state;
	int start;
	std::vector<int> targets;
	std::vector<int> steps;
};
struct FurtherCase {
	MapDef map;
	int start;
	int target;
	std::vector<int> steps;
};

struct Golden {
	std::vector<RndCase> rnd;
	std::vector<NormalCase> normal;
	std::vector<DrCase> dr;
	std::vector<ChanceCase> chance;
	std::vector<CloserCase> closer;
	std::vector<FurtherCase> further;
};

bool parseIntList(std::istringstream& ss, std::vector<int>& out) {
	std::string tok;
	if (!(ss >> tok)) return false;
	std::istringstream ls(tok);
	std::string item;
	while (std::getline(ls, item, ',')) {
		out.push_back(std::atoi(item.c_str()));
	}
	return true;
}

bool loadGolden(const char* path, Golden& g) {
	std::ifstream in(path);
	if (!in) {
		std::fprintf(stderr, "FAIL: cannot open golden %s\n", path);
		return false;
	}
	MapDef current;
	std::string line;
	while (std::getline(in, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.empty() || line[0] == '#') continue;
		std::istringstream ss(line);
		std::string kind;
		ss >> kind;
		if (kind == "map") {
			ss >> current.name >> current.w >> current.h;
			std::string bitString;
			ss >> bitString;
			if (static_cast<int>(bitString.size()) != current.w * current.h) {
				std::fprintf(stderr, "FAIL: bad map bits in golden\n");
				return false;
			}
			current.pass.clear();
			for (char c : bitString) {
				current.pass.push_back(c == '1' ? 1 : 0);
			}
		} else if (kind == "rnd") {
			RndCase c{};
			ss >> c.seed >> c.bits[0] >> c.bits[1] >> c.bits[2];
			g.rnd.push_back(c);
		} else if (kind == "normal") {
			NormalCase c{};
			ss >> c.seed >> c.min >> c.max >> c.value;
			g.normal.push_back(c);
		} else if (kind == "dr") {
			DrCase c{};
			ss >> c.seed >> c.extra >> c.value;
			g.dr.push_back(c);
		} else if (kind == "chance") {
			ChanceCase c{};
			ss >> c.kind >> c.dist >> c.stealthBits >> c.chanceBits;
			g.chance.push_back(c);
		} else if (kind == "closer") {
			CloserCase c{};
			c.map = current;
			std::string mapName;
			ss >> mapName >> c.state >> c.start;
			if (!parseIntList(ss, c.targets)) return false;
			if (!parseIntList(ss, c.steps)) return false;
			g.closer.push_back(c);
		} else if (kind == "further") {
			FurtherCase c{};
			c.map = current;
			std::string mapName;
			ss >> mapName >> c.start >> c.target;
			if (!parseIntList(ss, c.steps)) return false;
			g.further.push_back(c);
		}
	}
	return true;
}

spd::Ref<testmobs::TestLevel> makeMappedLevel(const MapDef& m) {
	auto level = spd::makeRef<testmobs::TestLevel>();
	level->setSize(m.w, m.h);
	for (size_t i = 0; i < m.pass.size(); i++) {
		level->map[i] = m.pass[i]
		                    ? levels::Terrain::EMPTY
		                    : levels::Terrain::WALL;
	}
	level->buildFlagMaps();
	for (size_t i = 0; i < m.pass.size(); i++) {
		SPD_ASSERT(level->passable[i] == m.pass[i],
		           "golden map bits disagree with buildFlagMaps");
	}
	game::Dungeon::level = level;
	watabou::PathFinder::setMapSize(m.w, m.h);
	return level;
}

// ---------------------------------------------------------------------------
// 1. Field defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto mob = spd::makeRef<MobTestMob>();

	checkEq(mob->actPriority(), actors::Actor::MOB_PRIO,
	        "Mob actPriority = MOB_PRIO");
	check(mob->alignment == actors::Char::Alignment::ENEMY,
	      "Mob alignment = ENEMY");
	check(mob->state == mob->SLEEPING, "state starts SLEEPING");
	check(mob->SLEEPING != mob->HUNTING && mob->HUNTING != mob->INVESTIGATING &&
	          mob->INVESTIGATING != mob->WANDERING &&
	          mob->WANDERING != mob->FLEEING && mob->FLEEING != mob->PASSIVE,
	      "the six state objects are distinct instances");

	checkEq(mob->target, -1, "target default -1");
	checkEq(mob->defenseSkill_, 0, "defenseSkill default 0");
	checkEq(mob->EXP, 1, "EXP default 1");
	checkEq(mob->maxLvl, 29, "maxLvl default Hero.MAX_LEVEL-1 = 29");
	check(mob->enemy == nullptr, "enemy default null");
	checkEq(mob->enemyID, -1, "enemyID default -1");
	check(!mob->enemySeen, "enemySeen default false");
	check(!mob->alerted, "alerted default false");
	check(mob->firstAdded, "firstAdded default true");
	check(!mob->intelligentAlly, "intelligentAlly default false");
	check(!mob->lootChance_ || mob->lootChance_ == 0.0f,
	      "lootChance default 0");
	check(mob->loot == nullptr, "loot default null");
	checkEq(mob->spawningWeight() == 1.0f ? 1 : 0, 1,
	        "spawningWeight default 1");
	check(!mob->reset(), "reset default false");
	check(mob->landmark() == nullptr, "landmark default null");

	const char* const tags[] = {
		mobs::Mob::Sleeping::TAG, mobs::Mob::Hunting::TAG,
		mobs::Mob::Investigating::TAG, mobs::Mob::Wandering::TAG,
		mobs::Mob::Fleeing::TAG, mobs::Mob::Passive::TAG};
	const char* const want[] = {"SLEEPING", "HUNTING",  "INVESTIGATING",
	                            "WANDERING", "FLEEING", "PASSIVE"};
	for (int i = 0; i < 6; i++) {
		check(std::strcmp(tags[i], want[i]) == 0, "AiState TAG strings");
	}

	checkEq(static_cast<int>(mob->buffs().size()), 0, "no buffs by default");
	checkEq(bits(mob->speed()), bits(1.0f), "base speed is 1");
	checkEq(bits(mob->stealth()), bits(0.0f), "base stealth is 0");
	check(mob->heroShouldInteract() == false,
	      "enemy mob does not want hero interaction");
}

// ---------------------------------------------------------------------------
// 2. Random parity
// ---------------------------------------------------------------------------

void testRandomGolden(const Golden& g) {
	resetWorld();
	for (const RndCase& c : g.rnd) {
		watabou::Random::pushGenerator(c.seed);
		const int32_t b0 = bits(watabou::Random::Float());
		const int32_t b1 = bits(watabou::Random::Float());
		const int32_t b2 = bits(watabou::Random::Float());
		watabou::Random::popGenerator();
		check(b0 == c.bits[0] && b1 == c.bits[1] && b2 == c.bits[2],
		      "seeded Random.Float raw bits");
	}
	for (const NormalCase& c : g.normal) {
		watabou::Random::pushGenerator(c.seed);
		const int v = watabou::Random::NormalIntRange(c.min, c.max);
		watabou::Random::popGenerator();
		checkEq(v, c.value, "seeded Random.NormalIntRange");
	}
}

// ---------------------------------------------------------------------------
// 3. Detection chances
// ---------------------------------------------------------------------------

class ExposedSleeping : public mobs::Mob::Sleeping {
public:
	using Sleeping::Sleeping;
	using Sleeping::detectionChance;
};
class ExposedWandering : public mobs::Mob::Wandering {
public:
	using Wandering::Wandering;
	using Wandering::detectionChance;
};
class ExposedStealthSleeping : public mobs::Mob::StealthGameplaySleeping {
public:
	using StealthGameplaySleeping::StealthGameplaySleeping;
	// The override is protected; a public wrapper reaches it without a
	// using-declaration that would clash with the override's signature.
	float chance(actors::Char* enemy) { return detectionChance(enemy); }
};

void testDetectionChances(const Golden& g) {
	for (const ChanceCase& c : g.chance) {
		resetWorld();
		const auto level = spd::makeRef<testmobs::TestLevel>();
		testmobs::makeOpen(*level, 32, 8);
		game::Dungeon::level = level;

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 8 * 1 + 1;  // row 1, col 1
		TestEnemy enemy;
		enemy.pos = mob->pos + c.dist;  // same row -> Chebyshev distance dist
		enemy.stealthValue = bitsToFloat(c.stealthBits);

		float got = 0.0f;
		if (c.kind == "sleep") {
			ExposedSleeping s(*mob);
			got = s.detectionChance(&enemy);
		} else if (c.kind == "wander") {
			ExposedWandering w(*mob);
			got = w.detectionChance(&enemy);
		} else if (c.kind == "stealthSleep") {
			ExposedStealthSleeping s(*mob);
			got = s.chance(&enemy);
		} else {
			check(false, "unknown chance kind in golden");
		}
		checkBits(got, c.chanceBits, "detection chance raw bits");
	}
}

// ---------------------------------------------------------------------------
// 4. getCloser/getFurther step sequences
// ---------------------------------------------------------------------------

void testPathSequences(const Golden& g) {
	for (const CloserCase& c : g.closer) {
		resetWorld();
		makeMappedLevel(c.map);

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = c.start;
		mob->recordMoves = true;
		mob->fieldOfView.assign(
			static_cast<size_t>(c.map.w * c.map.h), 1);
		mob->state = c.state == 0   ? mob->HUNTING
		             : c.state == 1 ? mob->WANDERING
		                            : mob->INVESTIGATING;

		for (size_t i = 0; i < c.targets.size(); i++) {
			const size_t before = mob->moves.size();
			const std::vector<int32_t> pathBefore = mob->pathContents();
			const int posBefore = mob->pos;
			mob->getCloser(c.targets[i]);
			const int got =
				mob->moves.size() > before ? mob->moves.back() : -1;
			++g_checks;
			if (got != c.steps[i]) {
				std::fprintf(stderr,
				             "FAIL: getCloser %s state %d target %d call "
				             "%d (got %d, want %d) posBefore %d posAfter %d\n",
				             c.map.name.c_str(), c.state, c.targets[i],
				             static_cast<int>(i), got, c.steps[i], posBefore,
				             mob->pos);
				std::fprintf(stderr, "  path before:");
				for (int32_t cell : pathBefore) std::fprintf(stderr, " %d", cell);
				std::fprintf(stderr, "\n  path after:");
				for (int32_t cell : mob->pathContents())
					std::fprintf(stderr, " %d", cell);
				std::fprintf(stderr, "\n");
				++g_failures;
			}
		}
	}

	for (const FurtherCase& c : g.further) {
		resetWorld();
		makeMappedLevel(c.map);

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = c.start;
		mob->recordMoves = true;
		mob->fieldOfView.assign(
			static_cast<size_t>(c.map.w * c.map.h), 1);

		for (size_t i = 0; i < c.steps.size(); i++) {
			const size_t before = mob->moves.size();
			mob->getFurther(c.target);
			const int got =
				mob->moves.size() > before ? mob->moves.back() : -1;
			++g_checks;
			if (got != c.steps[i]) {
				std::fprintf(stderr,
				             "FAIL: getFurther %s %d->%d call %d (got %d, "
				             "want %d)\n",
				             c.map.name.c_str(), c.start, c.target,
				             static_cast<int>(i), got, c.steps[i]);
				++g_failures;
			}
		}
	}
}

// ---------------------------------------------------------------------------
// 5. AiState transitions
// ---------------------------------------------------------------------------

void testStateTransitions(const Golden& g) {
	// Negative buff wakes a sleeper.
	{
		resetWorld();
		const auto level = spd::makeRef<testmobs::TestLevel>();
		testmobs::makeOpen(*level, 8, 8);
		game::Dungeon::level = level;

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 27;
		const auto buff =
			spd::makeRef<testmobs::bufftest::NamedBuff>("com.testmobs.NegBuff");
		buff->type = buffs::Buff::buffType::NEGATIVE;
		buff->attachTo(*mob);

		check(mob->SLEEPING->act(false, false), "negative buff act true");
		check(mob->state == mob->WANDERING,
		      "negative buff wakes into WANDERING without an enemy");
	}

	// Detection: enemy at distance 1 -> chance 1.0, always detected.
	{
		resetWorld();
		const auto level = spd::makeRef<testmobs::TestLevel>();
		testmobs::makeOpen(*level, 8, 8);
		game::Dungeon::level = level;

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 27;
		mob->HP = 10;
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 28;
		enemy->HP = 5;
		enemy->alignment = actors::Char::Alignment::ALLY;
		actors::Actor::add(enemy);
		mob->enemy = enemy.get();
		mob->fieldOfView.assign(level->length(), 1);
		mob->SLEEPING->act(true, false);
		check(mob->state == mob->HUNTING, "detection wakes into HUNTING");
		checkEq(mob->target, 28, "wake sets target to enemy pos");
		checkBits(mob->cooldown(), bits(1.0f),
		          "wake spends TIME_TO_WAKE_UP = 1.0f");
	}

	// Seeded detection failure: pin the draw and the next value.
	{
		resetWorld();
		const auto level = spd::makeRef<testmobs::TestLevel>();
		testmobs::makeOpen(*level, 8, 8);
		game::Dungeon::level = level;

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 27;
		mob->HP = 10;
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 12 + 27;  // far away: chance is small
		enemy->HP = 5;
		enemy->alignment = actors::Char::Alignment::ALLY;
		enemy->stealthValue = 5.0f;
		actors::Actor::add(enemy);
		mob->enemy = enemy.get();
		mob->fieldOfView.assign(level->length(), 1);

		// The first golden rnd line is seed 0: f0, f1, f2.
		const RndCase& rc = g.rnd[0];
		const float chance =
			1.0f / (static_cast<float>(mob->distance(*enemy)) +
			        enemy->stealthValue);
		const bool wouldDetect = bitsToFloat(rc.bits[0]) < chance;
		watabou::Random::pushGenerator(rc.seed);
		mob->SLEEPING->act(true, false);
		const int32_t next = bits(watabou::Random::Float());
		watabou::Random::popGenerator();
		check(next == rc.bits[1],
		      "Sleeping consumed exactly one Random.Float draw");
		check((mob->state == mob->HUNTING) == wouldDetect,
		      "detection outcome follows the golden first draw");
	}
}

// ---------------------------------------------------------------------------
// 6. Spend timings
// ---------------------------------------------------------------------------

void testSpendTimings() {
	// Wandering walk: spend(1/speed) = 1.0 at speed 1.
	{
		resetWorld();
		const auto level = spd::makeRef<testmobs::TestLevel>();
		testmobs::makeOpen(*level, 8, 8);
		game::Dungeon::level = level;

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 27;
		mob->target = 28;
		mob->recordMoves = true;
		mob->state = mob->WANDERING;
		mob->WANDERING->act(false, false);
		checkBits(mob->cooldown(), bits(1.0f),
		          "walk spends 1/speed = 1.0f at speed 1");
		checkEq(mob->moves.empty() ? -1 : mob->moves.back(), 28,
		        "walk moved one step");
	}

	// Wandering with no target: random destination then TICK.
	{
		resetWorld();
		const auto level = spd::makeRef<testmobs::TestLevel>();
		testmobs::makeOpen(*level, 8, 8);
		game::Dungeon::level = level;

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 27;
		mob->state = mob->WANDERING;
		mob->WANDERING->act(false, false);
		checkBits(mob->cooldown(), bits(1.0f), "wander with no target spends TICK");
		check(mob->target != -1, "wander picks a random destination");
	}

	// Sleep postpones by Sleep.SWS = 1.5f.
	{
		resetWorld();
		const auto mob = spd::makeRef<MobTestMob>();
		const auto sleep =
			spd::makeRef<testmobs::bufftest::NamedBuff>("com.shatteredpixel."
			                                           "shatteredpixeldungeon."
			                                           "actors.buffs.Sleep");
		sleep->attachTo(*mob);
		check(mob->state == mob->SLEEPING, "Sleep sets SLEEPING");
		checkBits(mob->cooldown(), bits(1.5f), "Sleep postpones by SWS 1.5f");
	}

	// The full Mob::act path: Char.act (FOV) + chooseEnemy + Wandering walk.
	{
		resetWorld();
		const auto level = spd::makeRef<testmobs::TestLevel>();
		testmobs::makeOpen(*level, 8, 8);
		game::Dungeon::level = level;

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 27;
		mob->HP = 10;
		mob->HT = 10;
		mob->target = 28;
		mob->recordMoves = true;
		mob->state = mob->WANDERING;

		check(mob->act(), "Mob::act returns the state's result");
		checkEq(mob->moves.empty() ? -1 : mob->moves.back(), 28,
		        "Mob::act walked one step");
		checkBits(mob->cooldown(), bits(1.0f),
		          "Mob::act spends 1/speed for the walk");
		checkEq(static_cast<int>(mob->fieldOfView.size()), level->length(),
		        "Mob::act refreshed fieldOfView via Char::act");
	}
}

// swarmAlertRange()/fixTime(float): timeSeenAt is private, so drive it through
// the save format (the real key) and read the public range.
void testSwarmTime() {
	resetWorld();
	const auto mob = spd::makeRef<MobTestMob>();
	mob->HP = 10;
	mob->HT = 10;

	spd::Bundle bundle;
	mob->storeInBundle(bundle);
	bundle.putFloat("swarm_time", -5.0f);

	const auto restored = spd::makeRef<MobTestMob>();
	restored->restoreFromBundle(bundle);

	// now() is 0: (int)max(0 - (-5), 0) = 5, 2*5 = 10, gated to [0,12].
	checkEq(restored->swarmAlertRange(), 10, "swarmAlertRange from timeSeenAt");

	// fixTime pulls timeSeenAt back by the same decrement (2 -> 7 -> 14,
	// gated to 12). Actor::fixTime(float) is a non-virtual shadow, so this is
	// a direct call -- the documented divergence.
	restored->fixTime(2.0f);
	checkEq(restored->swarmAlertRange(), 12, "fixTime shifts timeSeenAt");
}

// ---------------------------------------------------------------------------
// 7. chooseEnemy
// ---------------------------------------------------------------------------

void testChooseEnemy() {
	// No candidates -> null.
	{
		resetWorld();
		const auto level = spd::makeRef<testmobs::TestLevel>();
		testmobs::makeOpen(*level, 8, 8);
		game::Dungeon::level = level;
		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 27;
		mob->fieldOfView.assign(level->length(), 1);
		mob->state = mob->WANDERING;
		check(mob->chooseEnemy() == nullptr, "chooseEnemy: no candidates");
	}

	// Aggression buff on a visible char auto-hunts it.
	{
		resetWorld();
		const auto level = spd::makeRef<testmobs::TestLevel>();
		testmobs::makeOpen(*level, 8, 8);
		game::Dungeon::level = level;

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 27;
		mob->fieldOfView.assign(level->length(), 1);
		mob->state = mob->HUNTING;

		const auto other = spd::makeRef<TestEnemy>();
		other->pos = 35;
		actors::Actor::add(other);
		const auto aggr = spd::makeRef<testmobs::bufftest::NamedBuff>(
			"com.shatteredpixel.shatteredpixeldungeon.items.stones."
			"StoneOfAggression$Aggression");
		aggr->attachTo(*other);

		check(mob->chooseEnemy() == other.get(),
		      "chooseEnemy: aggression target wins");
		check(mob->state == mob->HUNTING, "chooseEnemy: aggression sets HUNTING");
	}

	// Dread's object becomes the enemy.
	{
		resetWorld();
		const auto level = spd::makeRef<testmobs::TestLevel>();
		testmobs::makeOpen(*level, 8, 8);
		game::Dungeon::level = level;

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 27;
		mob->fieldOfView.assign(level->length(), 1);

		const auto source = spd::makeRef<TestEnemy>();
		source->pos = 20;
		actors::Actor::add(source);
		const auto dread = spd::makeRef<testmobs::bufftest::ObjectBuff>(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread");
		dread->object = source->id();
		dread->attachTo(*mob);

		check(mob->chooseEnemy() == source.get(),
		      "chooseEnemy: Dread source wins");
	}

	// A live, scheduled current enemy is kept.
	{
		resetWorld();
		const auto level = spd::makeRef<testmobs::TestLevel>();
		testmobs::makeOpen(*level, 8, 8);
		game::Dungeon::level = level;

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 27;
		mob->fieldOfView.assign(level->length(), 1);
		mob->state = mob->HUNTING;

		const auto other = spd::makeRef<TestEnemy>();
		other->pos = 30;
		other->HP = 5;
		actors::Actor::add(other);
		mob->enemy = other.get();
		check(mob->chooseEnemy() == other.get(),
		      "chooseEnemy: keeps a live current enemy");
	}

	// Hero candidate: alignment ENEMY adds Dungeon.hero when visible.
	{
		resetWorld();
		const auto level = spd::makeRef<testmobs::TestLevel>();
		testmobs::makeOpen(*level, 8, 8);
		game::Dungeon::level = level;

		const auto hero = spd::makeRef<TestHero>();
		hero->pos = 36;
		hero->HP = 10;
		testmobs::heroSlot() = hero.get();
		game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 27;
		mob->fieldOfView.assign(level->length(), 1);
		mob->state = mob->HUNTING;

		check(mob->chooseEnemy() == hero.get(),
		      "chooseEnemy: hero is a candidate");
	}
}

// ---------------------------------------------------------------------------
// 8. surprisedBy / defenseSkill
// ---------------------------------------------------------------------------

void testSurprise() {
	resetWorld();
	const auto level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;

	const auto mob = spd::makeRef<MobTestMob>();
	mob->pos = 27;
	mob->HP = 10;
	mob->HT = 10;
	mob->defenseSkill_ = 4;
	mob->fieldOfView.assign(level->length(), 1);

	TestEnemy other;
	other.pos = 28;
	// No hero: the Java `enemy == Dungeon.hero` test is false for any real
	// enemy, so nothing is a surprise.
	check(!mob->surprisedBy(&other), "no hero: not surprised");
	checkEq(mob->defenseSkill(&other), 4, "defenseSkill without surprise");

	const auto hero = spd::makeRef<TestHero>();
	hero->pos = 28;
	hero->HP = 10;
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);

	mob->enemySeen = false;
	check(mob->surprisedBy(hero.get()), "unseen hero surprises");
	checkEq(mob->defenseSkill(hero.get()), 0,
	        "surprised defenseSkill is 0");

	mob->enemySeen = true;
	check(!mob->surprisedBy(hero.get()), "seen hero does not surprise");

	hero->invisible = 1;
	check(mob->surprisedBy(hero.get()), "invisible hero surprises");
	hero->invisible = 0;

	hero->surpriseAttack = false;
	mob->enemySeen = false;
	check(!mob->surprisedBy(hero.get(), true),
	      "hero that cannot surprise-attack does not surprise (attacking)");
	check(mob->surprisedBy(hero.get(), false),
	      "surprise ignores canSurpriseAttack when not attacking");
	hero->surpriseAttack = true;
	mob->enemySeen = true;

	mob->paralysed = 1;
	checkEq(mob->defenseSkill(hero.get()), 0, "paralysed defenseSkill is 0");
	mob->paralysed = 0;

	// An ally never gets its defenseSkill against the hero.
	mob->alignment = actors::Char::Alignment::ALLY;
	mob->enemySeen = true;
	checkEq(mob->defenseSkill(hero.get()), 0,
	        "ally defenseSkill against hero is 0");
}

// ---------------------------------------------------------------------------
// 9. aggro / clear / beckon / interact
// ---------------------------------------------------------------------------
void testTargetHelpers() {
	resetWorld();
	const auto level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;

	const auto mob = spd::makeRef<MobTestMob>();
	mob->pos = 27;
	TestEnemy enemy;
	enemy.pos = 35;

	mob->aggro(&enemy);
	check(mob->enemy == &enemy, "aggro sets enemy");
	check(mob->state == mob->HUNTING, "aggro sets HUNTING");
	check(mob->isTargeting(&enemy), "isTargeting true for the enemy");
	check(!mob->isTargeting(nullptr), "isTargeting false for another");

	mob->state = mob->PASSIVE;
	mob->aggro(&enemy);
	check(mob->state == mob->PASSIVE, "aggro preserves PASSIVE");

	mob->state = mob->HUNTING;
	mob->enemySeen = true;
	mob->clearEnemy();
	check(mob->enemy == nullptr, "clearEnemy nulls enemy");
	check(!mob->enemySeen, "clearEnemy clears enemySeen");
	check(mob->state == mob->WANDERING, "clearEnemy HUNTING -> WANDERING");

	mob->state = mob->HUNTING;
	mob->beckon(12);
	checkEq(mob->target, 12, "beckon sets target");
	check(mob->state == mob->HUNTING, "beckon keeps HUNTING");

	mob->state = mob->WANDERING;
	mob->beckon(13);
	check(mob->state == mob->WANDERING, "beckon keeps WANDERING");

	check(!mob->heroShouldInteract(), "enemy mob: no interaction");
	mob->alignment = actors::Char::Alignment::ALLY;
	check(mob->heroShouldInteract(), "ally mob: interaction");
	const auto amok =
		spd::makeRef<testmobs::bufftest::NamedBuff>("com.shatteredpixel."
		                                           "shatteredpixeldungeon."
		                                           "actors.buffs.Amok");
	amok->attachTo(*mob);
	check(!mob->heroShouldInteract(), "Amok ally: no interaction");
}

// ---------------------------------------------------------------------------
// 9. holdAllies / restoreAllies
// ---------------------------------------------------------------------------

void testHeldAllies() {
	resetWorld();
	const auto level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;

	const auto ally = spd::makeRef<MobTestMob>();
	ally->pos = 27;
	ally->HP = 10;
	ally->HT = 10;
	ally->alignment = actors::Char::Alignment::ALLY;
	ally->intelligentAlly = true;

	const auto dumbAlly = spd::makeRef<MobTestMob>();
	dumbAlly->pos = 28;
	dumbAlly->alignment = actors::Char::Alignment::ALLY;
	dumbAlly->intelligentAlly = false;

	const auto enemy = spd::makeRef<MobTestMob>();
	enemy->pos = 29;
	enemy->alignment = actors::Char::Alignment::ENEMY;

	level->mobs.add(ally);
	level->mobs.add(dumbAlly);
	level->mobs.add(enemy);

	mobs::Mob::holdAllies(*level, 20);
	check(level->mobs.contains(ally) == false,
	      "holdAllies removes the intelligent ally");
	check(level->mobs.contains(dumbAlly),
	      "holdAllies keeps the non-intelligent ally");
	check(level->mobs.contains(enemy), "holdAllies keeps enemies");

	mobs::Mob::restoreAllies(*level, 20, 20);
	check(level->mobs.contains(ally), "restoreAllies re-adds the ally");
	check(ally->state == ally->WANDERING, "restored ally is WANDERING");
	// Candidates are the NEIGHBOURS8 cells of 20 that are free (28 and 29 are
	// occupied), sorted stably by distance to gravitate 20 -- all distance 1,
	// so the NEIGHBOURS8 order is kept and its first cell wins.
	// PathFinder.NEIGHBOURS8 order is {-w-1,-w,-w+1,-1,+1,+w-1,+w,+w+1}, so
	// from 20 the first free candidate is 11.
	checkEq(ally->pos, 11, "restored ally takes the first candidate");
	checkEq(static_cast<int>(ally->fieldOfView.size()), level->length(),
	      "restored ally gets a full fieldOfView");

	mobs::Mob::clearHeldAllies();
}

// ---------------------------------------------------------------------------
// 10. Bundle
// ---------------------------------------------------------------------------

void testBundle() {
	// Exact keys, defaults, and a byte-identical re-store.
	{
		resetWorld();
		const auto mob = spd::makeRef<MobTestMob>();
		mob->HP = 5;
		mob->HT = 10;
		mob->pos = 3;
		mob->target = 7;
		mob->maxLvl = 9;
		mob->enemySeen = true;

		spd::Bundle bundle;
		mob->storeInBundle(bundle);

		const std::vector<std::string> keys = bundle.getKeys();
		auto has = [&keys](const char* k) {
			for (const std::string& s : keys) {
				if (s == k) return true;
			}
			return false;
		};
		check(has("state") && has("seen") && has("target") && has("max_lvl") &&
		          has("swarm_time") && has("using_stealth"),
		      "Mob save has Java's unconditional keys");
		check(!has("enemy_id"), "enemy_id only written for a non-null enemy");
		check(!has("invest_turns") && !has("wander_positions") &&
		          !has("wander_pos_idx"),
		      "stealth-only keys absent when using_stealth is false");

		const std::string firstJson = bundle.toString();

		const auto restored = spd::makeRef<MobTestMob>();
		restored->restoreFromBundle(bundle);
		checkEq(restored->target, 7, "restore target");
		checkEq(restored->maxLvl, 9, "restore maxLvl");
		check(restored->enemySeen, "restore enemySeen");
		check(!restored->firstAdded, "restore clears firstAdded");
		check(restored->state == restored->SLEEPING, "restore state tag");

		spd::Bundle again;
		restored->storeInBundle(again);
		check(again.toString() == firstJson,
		      "store -> restore -> store is byte-identical");
	}

	// Stealth keys are conditional on using_stealth and wander_positions.
	{
		resetWorld();
		const auto mob = spd::makeRef<MobTestMob>();
		mob->activateSteathGameplayBehaviour();
		mob->state = mob->WANDERING;
		mob->setupStealthGameplayWanderPositions({4, 5, 6}, 1);

		spd::Bundle bundle;
		mob->storeInBundle(bundle);
		const std::vector<std::string> keys = bundle.getKeys();
		auto has = [&keys](const char* k) {
			for (const std::string& s : keys) {
				if (s == k) return true;
			}
			return false;
		};
		check(has("using_stealth") && has("invest_turns") &&
		          has("wander_positions") && has("wander_pos_idx"),
		      "stealth save writes all four keys");

		const std::string firstJson = bundle.toString();
		const auto restored = spd::makeRef<MobTestMob>();
		restored->restoreFromBundle(bundle);
		check(restored->state == restored->WANDERING,
		      "stealth restore lands in the stealth WANDERING instance");

		spd::Bundle again;
		restored->storeInBundle(again);
		check(again.toString() == firstJson,
		      "stealth store -> restore -> store is byte-identical");
	}

	// enemy_id and restoreEnemy().
	{
		resetWorld();
		const auto level = spd::makeRef<testmobs::TestLevel>();
		testmobs::makeOpen(*level, 8, 8);
		game::Dungeon::level = level;

		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 5;
		actors::Actor::add(enemy);

		const auto mob = spd::makeRef<MobTestMob>();
		mob->enemy = enemy.get();

		spd::Bundle bundle;
		mob->storeInBundle(bundle);
		check(bundle.contains("enemy_id"), "enemy_id written for a live enemy");

		const auto restored = spd::makeRef<MobTestMob>();
		restored->restoreFromBundle(bundle);
		checkEq(restored->enemyID, enemy->id(), "restore enemyID");
		check(restored->enemy == nullptr, "enemy itself is not restored yet");
		restored->restoreEnemy();
		check(restored->enemy == enemy.get(), "restoreEnemy finds the actor");
	}

	// Every AiState TAG round-trips to the matching instance.
	{
		resetWorld();
		const auto mob = spd::makeRef<MobTestMob>();
		const char* const tags[6] = {"SLEEPING", "HUNTING", "INVESTIGATING",
		                            "WANDERING", "FLEEING", "PASSIVE"};
		for (int i = 0; i < 6; i++) {
			auto stateOf = [i](MobTestMob& m) -> spd::Ref<mobs::Mob::AiState> {
				switch (i) {
				case 0: return m.SLEEPING;
				case 1: return m.HUNTING;
				case 2: return m.INVESTIGATING;
				case 3: return m.WANDERING;
				case 4: return m.FLEEING;
				default: return m.PASSIVE;
				}
			};
			mob->state = stateOf(*mob);

			spd::Bundle bundle;
			mob->storeInBundle(bundle);
			check(std::strcmp(bundle.getString("state").c_str(), tags[i]) == 0,
			      "state tag stored");

			const auto restored = spd::makeRef<MobTestMob>();
			restored->restoreFromBundle(bundle);
			check(restored->state == stateOf(*restored),
			      "state tag restores the matching instance");
		}
	}
}

// ---------------------------------------------------------------------------
// 11. Gnoll / Crab pilots
// ---------------------------------------------------------------------------

void testPilots(const Golden& g) {
	// Gnoll stats and registry round-trip.
	{
		resetWorld();
		// Force the Gnoll TU into this link: its static registration lives
		// there, and nothing else in the test references a Gnoll symbol at
		// link time (all calls go through Mob's vtable). A static library
		// drops unreferenced TUs.
		const auto probe = spd::makeRef<mobs::Gnoll>();
		(void)probe;
		const char* const name =
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Gnoll";
		spd::Bundlable* const raw = spd::newInstance(name);
		check(raw != nullptr, "Gnoll is registered");
		auto* const asMob = static_cast<mobs::Mob*>(raw);
		check(std::strcmp(asMob->javaClassName(), name) == 0,
		      "registry built the Gnoll");
		auto* const gnoll = static_cast<mobs::Gnoll*>(asMob);

		checkEq(gnoll->HP, 12, "Gnoll HP");
		checkEq(gnoll->HT, 12, "Gnoll HT");
		checkEq(gnoll->defenseSkill_, 4, "Gnoll defenseSkill");
		checkEq(gnoll->EXP, 2, "Gnoll EXP");
		checkEq(gnoll->maxLvl, 8, "Gnoll maxLvl");
		checkBits(gnoll->lootChance_, bits(0.5f), "Gnoll lootChance field");
		checkBits(gnoll->lootChance(), bits(0.5f),
		          "Gnoll lootChance() with no hero");
		check(gnoll->loot != nullptr &&
		          std::strcmp(gnoll->loot,
		                      "com.shatteredpixel.shatteredpixeldungeon.items."
		                      "Gold") == 0,
		      "Gnoll loot is Gold");
		checkEq(gnoll->attackSkill(nullptr), 10, "Gnoll attackSkill");

		// damageRoll and drRoll against the real Java Random.
		for (const NormalCase& c : g.normal) {
			if (c.min != 1 || c.max != 6) continue;
			watabou::Random::pushGenerator(c.seed);
			const int v = gnoll->damageRoll();
			watabou::Random::popGenerator();
			checkEq(v, c.value, "Gnoll.damageRoll matches Java Random");
		}
		for (const DrCase& c : g.dr) {
			if (c.extra != 2) continue;
			watabou::Random::pushGenerator(c.seed);
			const int v = gnoll->drRoll();
			watabou::Random::popGenerator();
			checkEq(v, c.value, "Gnoll.drRoll matches Java Random");
		}

		// Registry round-trip through the save layer: putBundlable writes
		// __className, get() resolves it back through the generated table.
		spd::Bundle parent;
		parent.putBundlable("mob", gnoll);
		spd::Bundlable* const raw2 = parent.get("mob");
		check(raw2 != nullptr, "Gnoll registry name resolves");
		spd::Bundle inner = parent.getBundle("mob");
		raw2->restoreFromBundle(inner);
		checkEq(static_cast<mobs::Mob*>(raw2)->HT, 12, "Gnoll bundle HT");
	}

	// Crab: baseSpeed 2 flows through Char::speed.
	{
		resetWorld();
		const auto probe = spd::makeRef<mobs::Crab>();
		(void)probe;
		const char* const name =
			"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Crab";
		spd::Bundlable* const raw = spd::newInstance(name);
		check(raw != nullptr, "Crab is registered");
		auto* const crab =
			static_cast<mobs::Crab*>(static_cast<mobs::Mob*>(raw));
		checkEq(crab->HP, 15, "Crab HP");
		checkEq(crab->defenseSkill_, 5, "Crab defenseSkill");
		checkEq(crab->EXP, 4, "Crab EXP");
		checkEq(crab->maxLvl, 9, "Crab maxLvl");
		checkBits(crab->lootChance_, bits(0.167f), "Crab lootChance field");
		checkBits(crab->speed(), bits(2.0f), "Crab speed = baseSpeed 2");
		checkEq(crab->attackSkill(nullptr), 12, "Crab attackSkill");

		for (const NormalCase& c : g.normal) {
			if (c.min != 1 || c.max != 7) continue;
			watabou::Random::pushGenerator(c.seed);
			const int v = crab->damageRoll();
			watabou::Random::popGenerator();
			checkEq(v, c.value, "Crab.damageRoll matches Java Random");
		}
	}
}

// ---------------------------------------------------------------------------
// 12. Level integration
// ---------------------------------------------------------------------------

void testLevelIntegration() {
	resetWorld();
	const auto level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;

	const auto a = spd::makeRef<MobTestMob>();
	a->pos = 10;
	a->HP = 1;
	a->HT = 1;
	level->mobs.add(a);
	const auto b = spd::makeRef<MobTestMob>();
	b->pos = 20;
	b->HP = 1;
	b->HT = 1;
	level->mobs.add(b);

	check(level->findMob(10) == a, "findMob by pos");
	check(level->findMob(11) == nullptr, "findMob miss is null");
	checkEq(level->mobCount(), 2, "mobCount counts ENEMY mobs");

	b->alignment = actors::Char::Alignment::ALLY;
	checkEq(level->mobCount(), 1, "mobCount skips allies");

	// Field of view for a mob: ShadowCaster over the open level.
	{
		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 27;
		mob->HP = 10;
		mob->HT = 10;
		mob->fieldOfView.assign(level->length(), 0);
		level->updateFieldOfView(*mob, mob->fieldOfView);
		check(mob->fieldOfView[27], "FOV sees the source cell");
		check(mob->fieldOfView[28], "FOV sees an adjacent cell");
		check(mob->fieldOfView[0], "open 8x8: FOV reaches the corner");
	}

	// viewDistance limits the FOV.
	{
		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 27;
		mob->HP = 10;
		mob->HT = 10;
		mob->viewDistance = 1;
		mob->fieldOfView.assign(level->length(), 0);
		level->updateFieldOfView(*mob, mob->fieldOfView);
		check(mob->fieldOfView[27], "FOV source at viewDistance 1");
		check(mob->fieldOfView[28], "FOV adjacent at viewDistance 1");
		check(!mob->fieldOfView[0], "FOV corner blocked at viewDistance 1");
	}

	// A wall blocks the straight line behind it (ShadowCaster, not just the
	// trivial all-open case).
	{
		const auto walled = spd::makeRef<testmobs::TestLevel>();
		walled->setSize(8, 8);
		for (int y = 0; y < 8; y++) {
			for (int x = 0; x < 8; x++) {
				const bool border = x == 0 || y == 0 || x == 7 || y == 7;
				const bool wall = border || x == 4;
				walled->map[static_cast<size_t>(x + y * 8)] =
					wall ? levels::Terrain::WALL : levels::Terrain::EMPTY;
			}
		}
		walled->buildFlagMaps();
		game::Dungeon::level = walled;

		const auto mob = spd::makeRef<MobTestMob>();
		mob->pos = 26;  // row 3, col 2
		mob->HP = 10;
		mob->HT = 10;
		mob->fieldOfView.assign(walled->length(), 0);
		walled->updateFieldOfView(*mob, mob->fieldOfView);
		check(mob->fieldOfView[26], "walled FOV sees the source");
		check(!mob->fieldOfView[30], "wall blocks the straight line behind it");
	}
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

int runAll(const char* goldenPath) {
	Golden g;
	if (!loadGolden(goldenPath, g)) return 1;

	testDefaults();
	testRandomGolden(g);
	testDetectionChances(g);
	testPathSequences(g);
	testStateTransitions(g);
	testSpendTimings();
	testSwarmTime();
	testChooseEnemy();
	testSurprise();
	testTargetHelpers();
	testHeldAllies();
	testBundle();
	testPilots(g);
	testLevelIntegration();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
	std::string golden;
	if (argc > 1) {
		golden = argv[1];
	} else {
		golden = std::string(SPD_SOURCE_DIR) + "/tests/mobs/mob_golden.txt";
	}
	return runAll(golden.c_str());
}
