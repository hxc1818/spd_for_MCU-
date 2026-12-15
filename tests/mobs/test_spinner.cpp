// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Spinner
// and its companion blob ...actors.blobs.Web.
//
// WHAT THIS PINS
//  Spinner (Spinner.java v4.0.3, 275 lines)
//  1. The instance initializer: HP/HT 50, defenseSkill 17, EXP 9, maxLvl 17,
//     lootChance 0.125f, MysteryMeat loot, SpinnerSprite, ENEMY alignment,
//     SLEEPING state, and the Spinner-owned Hunting/Fleeing states. Poison
//     resistance and Web immunity are the exact dotted names.
//  2. damageRoll(): exactly NormalIntRange(10,20) per call.
//  3. attackSkill(): the constant 22.
//  4. drRoll(): Char::drRoll() FIRST, then NormalIntRange(0,6).
//  5. attackProc(): the Random.Int(2) gate; on 0 it draws IntRange(8,9),
//     attaches Poison with exactly that duration, zeroes webCoolDown and
//     switches to FLEEING; on 1 nothing changes.
//  6. The save keys "web_cooldown"/"last_enemy_pos" round-trip verbatim.
//  7. webPos(): -1 with no enemy; the non-moving-adjacent-enemy early return;
//     the cell right after the enemy on its movement line; a wall there
//     blocks it; and FLEEING bypasses the early return (aiming back at
//     self when the enemy has not moved).
//  8. Fleeing::act: with no Terror/Dread and an unpoisoned enemy in FOV it
//     turns back to HUNTING without spending a turn.
//  9. Registry round-trip of the dotted Java name.
//  Web (Web.java v4.0.3, 114 lines)
// 10. Identity, Blob ancestry and the HERO_PRIO+1 act priority.
// 11. evolve(): decay by one, volume accounting, and queueing only cells
//     that just expired; cur is untouched.
// 12. onUpdateCellFlags()/onBuildFlagMaps(): solid + flamable only for cells
//     with cur > 0 while volume > 0.
// 13. affectChar(): attaches the real Roots buff and roots the char.
// 14. clear()/fullyClear() through the Blob base.
//
// FATAL PATHS (documented, never run in-process -- throwJavaException aborts):
//   * Hunting/Fleeing sprite.zap with a non-null sprite (the sprite package is
//     unported; the null-sprite branch is the tested one).
//   * attackProc with an AscensionChallenge-carrying hero.
//   * shootWeb()/applyWebToCell(): Blob.seed installs the Web in level.blobs,
//     then Web::seed() -> Level::updateCellFlags() refuses while any blob is
//     installed (Level.cpp is frozen in this batch).
//   * Web::use(): BlobEmitter/WebParticle are unported.
//   * createLoot(): MysteryMeat is unported, so the registry refuses.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Web.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Spinner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace blobs = actors::blobs;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestLevel;

const char* const kSpinnerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Spinner";
const char* const kWebName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Web";
const char* const kBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob";
const char* const kPoisonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kRootsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";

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

// The open 9x9 level; returns it and leaves Dungeon.level installed.
spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

// The 5x5 blob level; returns it and leaves Dungeon.level installed.
spd::Ref<TestLevel> blobLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 5, 5);
	game::Dungeon::level = level;
	return level;
}

// Spinner's save-only fields are private, so tests write them the way a save
// does: store, replace the key, restore.
void setSavedInt(mobs::Spinner& s, const char* key, int32_t value) {
	spd::Bundle bundle;
	s.storeInBundle(bundle);
	bundle.putInt(key, value);
	s.restoreFromBundle(bundle);
}

int32_t savedInt(const mobs::Spinner& s, const char* key) {
	spd::Bundle bundle;
	s.storeInBundle(bundle);
	return bundle.getInt(key);
}

// A test-only subclass exposing the protected blob surface a Java test
// subclass could reach with reflection (test_core_blobs.cpp's pattern).
class BlobTestWeb : public blobs::Web {
public:
	using blobs::Blob::cellsToFlagUpdate;
	using blobs::Blob::off;
	using blobs::Web::evolve;
};

// ---------------------------------------------------------------------------
// Spinner
// ---------------------------------------------------------------------------

void testSpinnerDefaults() {
	resetWorld();
	const auto spinner = spd::makeRef<mobs::Spinner>();

	checkEq(spinner->HP, 50, "Spinner HP = 50");
	checkEq(spinner->HT, 50, "Spinner HT = 50");
	checkEq(spinner->defenseSkill_, 17, "Spinner defenseSkill = 17");
	checkEq(spinner->EXP, 9, "Spinner EXP = 9");
	checkEq(spinner->maxLvl, 17, "Spinner maxLvl = 17");
	check(spinner->lootChance_ == 0.125f, "Spinner lootChance = 0.125f");
	check(spinner->loot != nullptr &&
	          std::strcmp(spinner->loot,
	                      "com.shatteredpixel.shatteredpixeldungeon.items.food."
	                      "MysteryMeat") == 0,
	      "Spinner loot is MysteryMeat");
	check(spinner->spriteClass != nullptr &&
	          std::strcmp(spinner->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "SpinnerSprite") == 0,
	      "Spinner spriteClass is SpinnerSprite");
	check(spinner->alignment == actors::Char::Alignment::ENEMY,
	      "Spinner alignment ENEMY");
	check(spinner->state == spinner->SLEEPING, "Spinner starts SLEEPING");
	check(spinner->HUNTING != nullptr, "Hunting state exists");
	check(spinner->FLEEING != nullptr, "Fleeing state exists");
	check(spinner->HUNTING != spinner->FLEEING, "the states are distinct");
	check(spinner->resist(actors::Char::DamageSource(kPoisonName)) < 1.0f,
	      "Spinner resists Poison by name");
	check(spinner->isImmune(actors::Char::DamageSource(kWebName)),
	      "Spinner is immune to Web by name");
	check(std::strcmp(spinner->javaClassName(), kSpinnerName) == 0,
	      "Spinner javaClassName");
}

void testSpinnerDamageRoll() {
	resetWorld();
	const auto spinner = spd::makeRef<mobs::Spinner>();
	const int64_t seed = 0x5eed5b1;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(spinner->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(10, 20));
	}
	watabou::Random::popGenerator();

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 10 && v <= 20;
	check(inRange, "damageRoll stays in [10,20]");
	check(first == expected, "damageRoll is exactly NormalIntRange(10,20)");
}

void testSpinnerAttackSkill() {
	resetWorld();
	const auto spinner = spd::makeRef<mobs::Spinner>();
	checkEq(spinner->attackSkill(nullptr), 22, "Spinner attackSkill = 22");
}

void testSpinnerDrRollOrder() {
	resetWorld();
	const auto spinner = spd::makeRef<mobs::Spinner>();
	const auto plain = spd::makeRef<testmobs::MobTestMob>();

	int orderPinned = 0;
	for (int64_t seed = 0; seed < 8; seed++) {
		watabou::Random::pushGenerator(seed);
		const int32_t base = plain->drRoll();
		const int32_t extra = watabou::Random::NormalIntRange(0, 6);
		watabou::Random::popGenerator();
		const int32_t expected = base + extra;

		watabou::Random::pushGenerator(seed);
		const int32_t got = spinner->drRoll();
		watabou::Random::popGenerator();
		checkEq(got, expected, "drRoll = base first, then NormalIntRange(0,6)");

		watabou::Random::pushGenerator(seed);
		const int32_t extraFirst = watabou::Random::NormalIntRange(0, 6);
		const int32_t baseSecond = plain->drRoll();
		watabou::Random::popGenerator();
		if (extraFirst + baseSecond != expected) ++orderPinned;
	}
	check(orderPinned > 0, "drRoll order is distinguishable from reversed");
}

// The first seed in [0,1000) whose first Random.Int(2) draw is `want`.
int64_t seedWithInt2(int32_t want) {
	for (int64_t seed = 0; seed < 1000; seed++) {
		watabou::Random::pushGenerator(seed);
		const int32_t v = watabou::Random::Int(2);
		watabou::Random::popGenerator();
		if (v == want) return seed;
	}
	return -1;
}

// Poison's total damage over its remaining duration, from the buff's own
// (protected) duration through the public DOT surface.
int32_t poisonTotal(const spd::Ref<buffs::Buff>& buff) {
	return buff == nullptr ? -1 : buff->asDOTbuff()->totalIncomingDMG();
}

int32_t expectedPoisonTotal(int32_t duration) {
	int32_t total = 0;
	for (int32_t i = duration; i > 0; i--) total += i / 3 + 1;
	return total;
}

void testSpinnerAttackProc() {
	// Proc branch: Int(2) == 0.
	{
		resetWorld();
		openLevel();
		const auto spinner = spd::makeRef<mobs::Spinner>();
		const auto enemy = spd::makeRef<TestEnemy>();
		spinner->state = spinner->HUNTING;
		setSavedInt(*spinner, "web_cooldown", 5);

		const int64_t seed = seedWithInt2(0);
		check(seed >= 0, "found a seed whose Int(2) is 0");
		if (seed < 0) return;

		watabou::Random::pushGenerator(seed);
		watabou::Random::Int(2);  // the gate
		const int32_t expectedDuration = watabou::Random::IntRange(8, 9);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const int32_t got = spinner->attackProc(enemy.get(), 10);
		watabou::Random::popGenerator();

		checkEq(got, 10, "attackProc returns the incoming damage");
		const spd::Ref<buffs::Buff> poison = enemy->buff(kPoisonName);
		check(poison != nullptr, "a 0 roll attaches Poison");
		checkEq(poisonTotal(poison), expectedPoisonTotal(expectedDuration),
		        "Poison duration is exactly IntRange(8,9)");
		check(spinner->state == spinner->FLEEING, "the proc switches to FLEEING");
		checkEq(savedInt(*spinner, "web_cooldown"), 0,
		        "the proc resets webCoolDown");
	}

	// No-proc branch: Int(2) == 1.
	{
		resetWorld();
		openLevel();
		const auto spinner = spd::makeRef<mobs::Spinner>();
		const auto enemy = spd::makeRef<TestEnemy>();
		spinner->state = spinner->HUNTING;
		setSavedInt(*spinner, "web_cooldown", 5);

		const int64_t seed = seedWithInt2(1);
		check(seed >= 0, "found a seed whose Int(2) is 1");
		if (seed < 0) return;

		watabou::Random::pushGenerator(seed);
		const int32_t got = spinner->attackProc(enemy.get(), 7);
		watabou::Random::popGenerator();

		checkEq(got, 7, "no-proc attackProc returns the incoming damage");
		check(enemy->buff(kPoisonName) == nullptr, "a 1 roll attaches nothing");
		check(spinner->state == spinner->HUNTING, "a 1 roll keeps the state");
		checkEq(savedInt(*spinner, "web_cooldown"), 5,
		        "a 1 roll keeps webCoolDown");
	}
}

void testSpinnerSaveRoundTrip() {
	resetWorld();
	openLevel();
	const auto spinner = spd::makeRef<mobs::Spinner>();
	setSavedInt(*spinner, "web_cooldown", 7);
	setSavedInt(*spinner, "last_enemy_pos", 33);

	spd::Bundle bundle;
	spinner->storeInBundle(bundle);
	check(bundle.contains("web_cooldown"), "web_cooldown key is written");
	check(bundle.contains("last_enemy_pos"), "last_enemy_pos key is written");
	checkEq(bundle.getInt("web_cooldown"), 7, "web_cooldown value");
	checkEq(bundle.getInt("last_enemy_pos"), 33, "last_enemy_pos value");

	const auto restored = spd::makeRef<mobs::Spinner>();
	restored->restoreFromBundle(bundle);
	checkEq(savedInt(*restored, "web_cooldown"), 7,
	        "web_cooldown restores");
	checkEq(savedInt(*restored, "last_enemy_pos"), 33,
	        "last_enemy_pos restores");
}

void testSpinnerWebPos() {
	resetWorld();
	const auto level = openLevel();
	const auto spinner = spd::makeRef<mobs::Spinner>();
	spinner->pos = 40;  // (4,4) in the 9x9 level
	spinner->state = spinner->HUNTING;

	checkEq(spinner->webPos(), -1, "no enemy means no web");

	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 41;  // adjacent, to the right
	actors::Actor::add(enemy);  // give it a scheduler id, like a real level
	spinner->enemy = enemy.get();

	// Non-moving adjacent enemy we are about to attack: no web.
	setSavedInt(*spinner, "last_enemy_pos", 41);
	checkEq(spinner->webPos(), -1,
	        "a non-moving adjacent enemy is not webbed");

	// The enemy moved 39 -> 41; the web lands on the next cell of that line.
	setSavedInt(*spinner, "last_enemy_pos", 39);
	checkEq(spinner->webPos(), 42, "web targets the cell after the enemy");

	// A wall on that cell blocks the projectile.
	level->map[42] =
		levels::Terrain::WALL;
	level->buildFlagMaps();
	checkEq(spinner->webPos(), -1, "a wall on the web cell blocks it");
	level->map[42] =
		levels::Terrain::EMPTY;
	level->buildFlagMaps();

	// FLEEING skips the non-moving-enemy early return; with the enemy static
	// the aim is reversed (enemy -> self), so the web lands on self.
	spinner->state = spinner->FLEEING;
	setSavedInt(*spinner, "last_enemy_pos", 41);
	checkEq(spinner->webPos(), 40,
	        "FLEEING aims back at self when the enemy has not moved");
}

void testSpinnerFleeingReturnsToHunting() {
	resetWorld();
	openLevel();
	const auto spinner = spd::makeRef<mobs::Spinner>();
	const auto enemy = spd::makeRef<TestEnemy>();
	spinner->enemy = enemy.get();
	spinner->state = spinner->FLEEING;

	const bool acted = spinner->FLEEING->act(true, false);
	check(acted, "Fleeing::act returns true on the re-hunt branch");
	check(spinner->state == spinner->HUNTING,
	      "an unpoisoned enemy in FOV turns the Spinner back to HUNTING");
}

void testSpinnerRegistry() {
	resetWorld();
	const auto probe = spd::makeRef<mobs::Spinner>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kSpinnerName);
	check(raw != nullptr, "Spinner is registered");
	if (raw == nullptr) return;
	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), kSpinnerName) == 0,
	      "registry built the Spinner");
	delete asMob;
}

// ---------------------------------------------------------------------------
// Web
// ---------------------------------------------------------------------------

void testWebIdentity() {
	blobs::Web web;
	check(std::strcmp(web.javaClassName(), kWebName) == 0,
	      "Web.javaClassName");
	check(web.isInstanceOf(kWebName), "Web isInstanceOf(Web)");
	check(web.isInstanceOf(kBlobName), "Web isInstanceOf(Blob)");
	check(!web.isInstanceOf(kSpinnerName), "Web is not Spinner");
	checkEq(web.actPriority(), actors::Actor::HERO_PRIO + 1,
	        "Web acts just before the hero");
	check(!web.tileDesc().isEmpty(), "Web.tileDesc is non-empty");

	const spd::Class* const type = spd::findClass(kWebName);
	check(type != nullptr, "Web is in the class registry");
	if (type != nullptr) {
		spd::Bundlable* const raw = type->factory();
		check(raw != nullptr, "Web factory constructs");
		if (raw != nullptr) {
			auto* const asBlob = static_cast<blobs::Blob*>(raw);
			check(std::strcmp(asBlob->javaClassName(), kWebName) == 0,
			      "factory built a Web");
			delete asBlob;
		}
	}
}

void testWebEvolve() {
	resetWorld();
	const auto level = blobLevel();

	BlobTestWeb web;
	web.seed(*level, 12, 1);  // (2,2): expires this turn
	web.seed(*level, 13, 3);  // (3,2): decays to 2

	web.volume = 0;
	web.cellsToFlagUpdate.clear();
	web.evolve();

	checkEq(web.off[12], 0, "Web.evolve decays 1 to 0");
	checkEq(web.off[13], 2, "Web.evolve decays 3 to 2");
	checkEq(web.volume, 2, "Web.evolve volume is the decayed sum");
	check(web.cur[12] == 1 && web.cur[13] == 3,
	      "Web.evolve leaves cur untouched");
	check(web.cellsToFlagUpdate.contains(12),
	      "the expired cell is queued for a flag update");
	check(!web.cellsToFlagUpdate.contains(13),
	      "a still-live cell is not queued");

	// Area is the seeded rectangle and stays put: evolve never grows it.
	check(web.area.left == 2 && web.area.top == 2 && web.area.right == 4 &&
	          web.area.bottom == 3,
	      "Web.evolve keeps the seeded area");

	game::Dungeon::level = nullptr;
}

void testWebFlagHooks() {
	resetWorld();
	const auto level = blobLevel();

	BlobTestWeb web;
	web.seed(*level, 12, 2);
	web.volume = 2;

	level->solid[12] = 0;
	level->flamable[12] = 0;
	web.onUpdateCellFlags(*level, 12);
	check(level->solid[12] != 0, "onUpdateCellFlags marks the cell solid");
	check(level->flamable[12] != 0,
	      "onUpdateCellFlags marks the cell flamable");

	level->buildFlagMaps();
	web.onBuildFlagMaps(*level);
	check(level->solid[12] != 0, "onBuildFlagMaps walks the live cells");
	check(level->flamable[12] != 0,
	      "onBuildFlagMaps marks the live cells flamable");

	// volume == 0: nothing is touched.
	level->buildFlagMaps();
	web.volume = 0;
	web.onUpdateCellFlags(*level, 12);
	check(level->solid[12] == 0,
	      "a zero-volume web does not mark cells solid");
	check(level->flamable[12] == 0,
	      "a zero-volume web does not mark cells flamable");

	game::Dungeon::level = nullptr;
}

void testWebAffectChar() {
	resetWorld();
	blobLevel();

	const auto ch = spd::makeRef<TestEnemy>();
	blobs::Web::affectChar(*ch);

	check(ch->rooted, "Web::affectChar roots the char");
	check(ch->buff(kRootsName) != nullptr,
	      "Web::affectChar attaches the real Roots buff");

	game::Dungeon::level = nullptr;
}

void testWebClearAndFullyClear() {
	resetWorld();
	const auto level = blobLevel();

	BlobTestWeb web;
	web.seed(*level, 12, 5);
	checkEq(web.volume, 5, "seeded volume");
	web.clear(12);
	checkEq(web.volume, 0, "clear consumes the cell's volume");
	checkEq(web.cur[12], 0, "clear zeroes the cell");

	web.seed(*level, 12, 4);
	web.fullyClear();
	checkEq(web.volume, 0, "fullyClear zeroes the volume");
	check(web.area.isEmpty(), "fullyClear empties the area");
	bool allZero = true;
	for (const int32_t v : web.cur) allZero = allZero && v == 0;
	for (const int32_t v : web.off) allZero = allZero && v == 0;
	check(allZero, "fullyClear zeroes cur and off");

	game::Dungeon::level = nullptr;
}

}  // namespace

int main() {
	testSpinnerDefaults();
	testSpinnerDamageRoll();
	testSpinnerAttackSkill();
	testSpinnerDrRollOrder();
	testSpinnerAttackProc();
	testSpinnerSaveRoundTrip();
	testSpinnerWebPos();
	testSpinnerFleeingReturnsToHunting();
	testSpinnerRegistry();

	testWebIdentity();
	testWebEvolve();
	testWebFlagHooks();
	testWebAffectChar();
	testWebClearAndFullyClear();

	resetWorld();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("OK %d checks\n", g_checks);
	return 0;
}
