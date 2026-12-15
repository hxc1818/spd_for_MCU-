// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Piranha
// and PhantomPiranha (Piranha.java 214 lines, PhantomPiranha.java 129 lines,
// v4.0.3).
//
// WHAT THIS PINS
//  1. Constructor defaults: depth scaling (HP/HT = 10 + depth*5,
//     defenseSkill = 10 + depth*2), baseSpeed 2, EXP 0, MysteryMeat loot at
//     1f, SLEEPING state. Phantom: PhantomMeat loot at 1f.
//  2. The BlobImmunity initializer: Burning is immune, Electricity and
//     Freezing are NOT (they are filtered out of BlobImmunity's list).
//  3. damageRoll/attackSkill/drRoll depth formulas, spawningWeight 0,
//     reset true; drRoll's draw order (Char::drRoll first).
//  4. Water-only movement: getCloser/getFurther walk the water-and-passable
//     map, refuse a land target adjacent to the piranha, refuse when no water
//     path exists, and getCloser honours rooted.
//  5. Dry-land death: act() on a dry cell dies (Statistics.piranhasKilled++,
//     removed from level.mobs); water keeps it alive.
//  6. Phantom teleportation: a ranged Char hit is halved and relocates the
//     phantom to a free water neighbour of the attacker (detaching
//     PinCushion); with no such neighbour it teleports away to another water
//     cell; an adjacent attacker gets full damage and no move; a Corruption
//     source suppresses the relocation. dieOnLand() teleports away, and only
//     dies when flying (teleportAway refuses).
//  7. Bundle round-trips through the registry for both classes, including the
//     "$"-free top-level names and the loot class names.
//  8. Piranha::random() returns both classes (seed-pinned), never anything
//     else.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/PhantomPiranha.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Piranha.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace items = game::items;
namespace levels = game::levels;
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestLevel;

const char* const kPiranhaName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Piranha";
const char* const kPhantomName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.PhantomPiranha";
const char* const kMysteryMeat =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";
const char* const kPhantomMeat =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.PhantomMeat";
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";
const char* const kFreezing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kPinCushion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";
const char* const kCorruption =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";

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

// Every test starts from a blank world.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::depth = 0;
	watabou::Random::resetGenerators();
}

// A fully open 9x9 floor, installed as Dungeon.level.
spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

int cell(const TestLevel& level, int x, int y) {
	return x + y * level.width();
}

// Paint an inclusive rectangle of water and rebuild the flag maps.
void paintWater(const spd::Ref<TestLevel>& level, int left, int top, int right,
                int bottom) {
	testmobs::paint(*level, left, top, right, bottom, levels::Terrain::WATER);
	level->buildFlagMaps();
}

// Loot seams overridden so die() can run without a Heap/Level::drop and
// without Mob::lootChance()'s unported hero-gear branch.
class LootlessPiranha : public mobs::Piranha {
public:
	float lootChance() override { return 1.0f; }
	spd::Ref<items::Item> createLoot() override { return nullptr; }
};

class LootlessPhantom : public mobs::PhantomPiranha {
public:
	float lootChance() override { return 1.0f; }
	spd::Ref<items::Item> createLoot() override { return nullptr; }
};

// Exposes Char's protected immunity list (the tests/actors convention).
class ExposedPiranha : public mobs::Piranha {
public:
	using actors::Char::immunities;
};

// Attaches a test buff whose -fno-rtti identity is exactly `name`.
void attachNamed(actors::Char& target, const char* name) {
	const spd::Ref<testmobs::bufftest::NamedBuff> b =
		spd::makeRef<testmobs::bufftest::NamedBuff>(name);
	b->attachTo(target);
}

actors::Char* heroProvider() {
	return game::Dungeon::hero.get();
}

// A dead hero satisfies Mob.rollToDropLoot()'s Dungeon.hero read while
// skipping the live-hero EXP tail of destroy().
void installDeadHero() {
	game::Dungeon::hero = spd::makeRef<hero::Hero>();
	game::Dungeon::hero->pos = 0;
	game::Dungeon::hero->HP = 0;
	game::Dungeon::hero->lvl = 1;
	game::Dungeon::setHeroCharProvider(&heroProvider);
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	game::Dungeon::depth = 11;

	const auto p = spd::makeRef<mobs::Piranha>();
	checkEq(p->HP, 65, "Piranha HP = 10 + depth*5");
	checkEq(p->HT, 65, "Piranha HT = 10 + depth*5");
	checkEq(p->defenseSkill_, 32, "Piranha defenseSkill = 10 + depth*2");
	checkBits(p->baseSpeed, bits(2.0f), "Piranha baseSpeed = 2f");
	checkEq(p->EXP, 0, "Piranha EXP = 0");
	checkBits(p->lootChance_, bits(1.0f), "Piranha lootChance = 1f");
	check(p->loot != nullptr && std::strcmp(p->loot, kMysteryMeat) == 0,
	      "Piranha loot is MysteryMeat");
	check(p->alignment == actors::Char::Alignment::ENEMY,
	      "Piranha alignment = ENEMY");
	check(p->state == p->SLEEPING, "Piranha starts SLEEPING");

	// The BlobImmunity initializer: Burning added, Electricity/Freezing
	// filtered out.
	const auto pe = spd::makeRef<ExposedPiranha>();
	check(pe->immunities.contains(spd::String(kBurning)),
	      "Piranha is immune to Burning");
	check(!pe->immunities.contains(spd::String(kElectricity)),
	      "Piranha is NOT immune to Electricity");
	check(!pe->immunities.contains(spd::String(kFreezing)),
	      "Piranha is NOT immune to Freezing");

	const auto ph = spd::makeRef<mobs::PhantomPiranha>();
	check(ph->loot != nullptr && std::strcmp(ph->loot, kPhantomMeat) == 0,
	      "PhantomPiranha loot is PhantomMeat");
	checkBits(ph->lootChance_, bits(1.0f), "PhantomPiranha lootChance = 1f");
	check(ph->state == ph->SLEEPING, "PhantomPiranha starts SLEEPING");
	checkBits(ph->baseSpeed, bits(2.0f),
	          "PhantomPiranha inherits baseSpeed = 2f");
}

// ---------------------------------------------------------------------------
// 2. Stat formulas and draw order
// ---------------------------------------------------------------------------

void testStats() {
	resetWorld();
	game::Dungeon::depth = 6;
	const auto p = spd::makeRef<mobs::Piranha>();

	checkEq(p->attackSkill(nullptr), 32, "attackSkill = 20 + depth*2");
	checkBits(p->spawningWeight(), bits(0.0f), "spawningWeight = 0");
	check(p->reset(), "reset() = true");

	watabou::Random::pushGenerator(123456789);
	bool inRange = true;
	for (int i = 0; i < 2000; i++) {
		const int32_t v = p->damageRoll();
		if (v < 6 || v > 16) inRange = false;
	}
	watabou::Random::popGenerator();
	check(inRange, "damageRoll stays in [depth, 4 + depth*2]");

	// drRoll: Char::drRoll() first, then NormalIntRange(0, depth).
	const auto plain = spd::makeRef<testmobs::MobTestMob>();
	int orderPinned = 0;
	for (long long seed = 0; seed < 8; seed++) {
		watabou::Random::pushGenerator(seed);
		const int32_t base = plain->drRoll();
		const int32_t extra = watabou::Random::NormalIntRange(0, 6);
		watabou::Random::popGenerator();
		const int32_t expected = base + extra;

		watabou::Random::pushGenerator(seed);
		const int32_t got = p->drRoll();
		watabou::Random::popGenerator();
		checkEq(got, expected, "drRoll = base first, then NormalIntRange");

		watabou::Random::pushGenerator(seed);
		const int32_t extraFirst = watabou::Random::NormalIntRange(0, 6);
		const int32_t baseSecond = plain->drRoll();
		watabou::Random::popGenerator();
		if (extraFirst + baseSecond != expected) ++orderPinned;
	}
	check(orderPinned > 0, "drRoll order differs from the reversed order");
}

// ---------------------------------------------------------------------------
// 3. surprisedBy's field-of-view refresh
// ---------------------------------------------------------------------------

void testSurprisedBy() {
	resetWorld();
	const auto level = openLevel();

	const auto hero = spd::makeRef<testmobs::TestHero>();
	hero->pos = cell(*level, 4, 4);
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);

	const auto p = spd::makeRef<mobs::Piranha>();
	p->pos = cell(*level, 2, 4);
	p->fieldOfView.assign(static_cast<size_t>(level->length()), 1);

	check(p->surprisedBy(hero.get(), true),
	      "a sleeping piranha is surprised");

	p->state = p->HUNTING;
	p->fieldOfView.assign(static_cast<size_t>(level->length()), 0);
	check(p->surprisedBy(hero.get(), false),
	      "an enemy outside the field of view surprises");

	p->fieldOfView[static_cast<size_t>(hero->pos)] = 1;
	check(!p->surprisedBy(hero.get(), false),
	      "a visible enemy does not surprise");

	hero->invisible = 1;
	check(p->surprisedBy(hero.get(), false),
	      "an invisible enemy surprises");
	hero->invisible = 0;

	// A null (empty) fieldOfView is rebuilt through Level.updateFieldOfView.
	p->fieldOfView.clear();
	check(!p->surprisedBy(hero.get(), false),
	      "fieldOfView was lazily rebuilt (open room: hero visible)");
	check(static_cast<size_t>(p->fieldOfView.size()) ==
	          static_cast<size_t>(level->length()),
	      "fieldOfView now has the level length");

	testmobs::heroSlot() = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
}

// ---------------------------------------------------------------------------
// 4. Water-only movement
// ---------------------------------------------------------------------------
void testWaterMovement() {
	resetWorld();
	const auto level = openLevel();
	// A horizontal water channel on row 4, plus an isolated puddle.
	paintWater(level, 1, 4, 7, 4);
	paintWater(level, 6, 6, 6, 6);

	const auto p = spd::makeRef<mobs::Piranha>();
	p->fieldOfView.assign(static_cast<size_t>(level->length()), 1);

	// Along the channel: a step is taken and stays on water.
	p->pos = cell(*level, 2, 4);
	const int start = p->pos;
	check(p->getCloser(cell(*level, 6, 4)), "getCloser walks the water channel");
	check(p->pos != start, "getCloser moved");
	check(level->water[static_cast<size_t>(p->pos)] != 0,
	      "getCloser stays on water");

	// A land target adjacent to the piranha is unreachable: water&passable
	// is false there.
	p->pos = cell(*level, 2, 4);
	check(!p->getCloser(cell(*level, 2, 3)),
	      "getCloser refuses an adjacent land target");
	checkEq(p->pos, cell(*level, 2, 4), "refused getCloser did not move");

	// The isolated puddle has no water path anywhere.
	p->pos = cell(*level, 6, 6);
	check(!p->getCloser(cell(*level, 2, 4)),
	      "getCloser refuses when no water path exists");

	// getFurther: in the puddle there is nowhere to run; in the channel it
	// takes a water step away from the target.
	check(!p->getFurther(cell(*level, 2, 4)),
	      "getFurther refuses in an isolated puddle");
	p->pos = cell(*level, 4, 4);
	const int fleeStart = p->pos;
	check(p->getFurther(cell(*level, 2, 4)),
	      "getFurther walks away along the channel");
	check(p->pos != fleeStart, "getFurther moved");
	check(level->water[static_cast<size_t>(p->pos)] != 0,
	      "getFurther stays on water");

	// rooted: getCloser returns immediately.
	p->pos = cell(*level, 2, 4);
	p->rooted = true;
	check(!p->getCloser(cell(*level, 6, 4)), "rooted getCloser = false");
	p->rooted = false;
}

// ---------------------------------------------------------------------------
// 5. Dry-land death
// ---------------------------------------------------------------------------

void testDryLandDeath() {
	resetWorld();
	const auto level = openLevel();
	paintWater(level, 1, 4, 7, 4);
	installDeadHero();

	const auto p = spd::makeRef<LootlessPiranha>();
	p->pos = cell(*level, 2, 3);  // dry
	p->HP = p->HT = 20;
	level->mobs.add(p);
	actors::Actor::add(p);

	const int32_t killedBefore = game::Statistics::piranhasKilled;
	check(p->act(), "act() returns true after dying on land");
	check(!p->isAlive(), "dry-land act() kills the piranha");
	checkEq(p->HP, 0, "dry-land death leaves HP 0");
	checkEq(game::Statistics::piranhasKilled, killedBefore + 1,
	        "piranhasKilled incremented");
	check(!level->mobs.contains(p), "dead piranha left level.mobs");

	// On water it keeps acting instead of dying.
	const auto q = spd::makeRef<LootlessPiranha>();
	q->pos = cell(*level, 3, 4);  // water
	q->HP = q->HT = 20;
	q->fieldOfView.assign(static_cast<size_t>(level->length()), 1);
	level->mobs.add(q);
	actors::Actor::add(q);
	check(q->act(), "act() on water returns the state machine's result");
	check(q->isAlive(), "water keeps the piranha alive");
}

// ---------------------------------------------------------------------------
// 6. Phantom teleportation
// ---------------------------------------------------------------------------

void testPhantomTeleport() {
	resetWorld();
	const auto level = openLevel();
	paintWater(level, 1, 1, 7, 7);
	for (int i = 0; i < level->length(); ++i) level->heroFOV[i] = 0;

	const auto phantom = spd::makeRef<mobs::PhantomPiranha>();
	phantom->pos = cell(*level, 2, 2);
	phantom->HP = phantom->HT = 200;
	level->mobs.add(phantom);
	actors::Actor::add(phantom);

	const auto attacker = spd::makeRef<testmobs::TestEnemy>();
	attacker->pos = cell(*level, 6, 2);
	actors::Actor::add(attacker);

	// Non-adjacent Char hit: halved (11/2f -> 6) and relocated next to the
	// attacker, aggro on the attacker. A PinCushion is detached first.
	attachNamed(*phantom, kPinCushion);
	check(phantom->buff(kPinCushion) != nullptr, "PinCushion attached");
	const int32_t hpBefore = phantom->HP;
	phantom->damage(11, actors::Char::DamageSource(*attacker));
	checkEq(phantom->HP, hpBefore - 6, "ranged hit is halved");
	check(level->adjacent(phantom->pos, attacker->pos),
	      "phantom teleported next to the attacker");
	check(level->water[static_cast<size_t>(phantom->pos)] != 0,
	      "teleport destination is water");
	check(phantom->enemy == attacker.get(), "phantom aggroed the attacker");
	check(phantom->buff(kPinCushion) == nullptr, "PinCushion was detached");

	// Adjacent attacker: full damage, no move.
	phantom->pos = cell(*level, 2, 2);
	attacker->pos = cell(*level, 3, 2);
	const int32_t hpBefore2 = phantom->HP;
	phantom->damage(11, actors::Char::DamageSource(*attacker));
	checkEq(phantom->HP, hpBefore2 - 11, "adjacent hit is not halved");
	checkEq(phantom->pos, cell(*level, 2, 2),
	        "adjacent hit does not teleport");

	// Corruption source: damage still applies, relocation is suppressed.
	phantom->pos = cell(*level, 2, 2);
	const int32_t hpBefore3 = phantom->HP;
	phantom->damage(11,
	                actors::Char::DamageSource(kCorruption));
	checkEq(phantom->HP, hpBefore3 - 6, "Corruption hit is still halved");
	checkEq(phantom->pos, cell(*level, 2, 2),
	        "Corruption source suppresses the teleport");

	// No free water neighbour of the source -> teleportAway to another water
	// cell (out of FOV preferred).
	resetWorld();
	const auto level2 = openLevel();
	paintWater(level2, 2, 2, 2, 2);
	paintWater(level2, 7, 7, 7, 7);
	for (int i = 0; i < level2->length(); ++i) level2->heroFOV[i] = 0;

	const auto phantom2 = spd::makeRef<mobs::PhantomPiranha>();
	phantom2->pos = cell(*level2, 2, 2);
	phantom2->HP = phantom2->HT = 200;
	level2->mobs.add(phantom2);
	actors::Actor::add(phantom2);

	const auto attacker2 = spd::makeRef<testmobs::TestEnemy>();
	attacker2->pos = cell(*level2, 4, 4);
	actors::Actor::add(attacker2);

	phantom2->damage(11, actors::Char::DamageSource(*attacker2));
	checkEq(phantom2->pos, cell(*level2, 7, 7),
	        "no water neighbour: teleported to the other water cell");

	// dieOnLand: teleports away while there is water elsewhere.
	const auto phantom3 = spd::makeRef<LootlessPhantom>();
	phantom3->pos = cell(*level2, 4, 6);  // dry
	phantom3->HP = phantom3->HT = 200;
	level2->mobs.add(phantom3);
	actors::Actor::add(phantom3);
	phantom3->dieOnLand();
	check(phantom3->isAlive(), "phantom survives dry land by teleporting");
	check(level2->water[static_cast<size_t>(phantom3->pos)] != 0,
	      "phantom landed on water");

	// Flying disables teleportAway, so dry land kills it.
	phantom3->pos = cell(*level2, 4, 6);  // dry
	phantom3->flying = true;
	installDeadHero();
	const int32_t killedBefore = game::Statistics::piranhasKilled;
	phantom3->dieOnLand();
	check(!phantom3->isAlive(),
	      "flying phantom cannot teleport and dies on land");
	checkEq(game::Statistics::piranhasKilled, killedBefore + 1,
	        "phantom death counted");
}

// ---------------------------------------------------------------------------
// 7. Drops and bundle round-trips
// ---------------------------------------------------------------------------

void testDropsAndBundles() {
	resetWorld();
	game::Dungeon::depth = 7;

	// PhantomMeat IS ported: createLoot() builds it through the registry.
	const auto ph = spd::makeRef<mobs::PhantomPiranha>();
	watabou::Random::pushGenerator(13579);
	const spd::Ref<items::Item> meat = ph->createLoot();
	watabou::Random::popGenerator();
	check(meat != nullptr, "PhantomPiranha createLoot() builds PhantomMeat");
	if (meat != nullptr) {
		check(meat->isInstanceOf(kPhantomMeat),
		      "PhantomPiranha loot is a PhantomMeat");
	}

	// Piranha round-trip through the save layer.
	{
		const auto probe = spd::makeRef<mobs::Piranha>();
		(void)probe;
	}
	spd::Bundlable* const raw = spd::newInstance(kPiranhaName);
	check(raw != nullptr, "Piranha is registered");
	auto* const p = static_cast<mobs::Mob*>(raw);
	p->HP = 3;
	spd::Bundle parent;
	parent.putBundlable("mob", p);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "Piranha registry name resolves");
	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::Mob*>(raw2);
	checkEq(restored->HP, 3, "restored Piranha HP");
	checkEq(restored->HT, 45, "restored Piranha HT at depth 7");
	checkEq(restored->defenseSkill_, 24, "restored Piranha defenseSkill");
	check(std::strcmp(restored->loot, kMysteryMeat) == 0,
	      "restored Piranha loot");

	// PhantomPiranha round-trip.
	{
		const auto probe = spd::makeRef<mobs::PhantomPiranha>();
		(void)probe;
	}
	spd::Bundlable* const rawPh = spd::newInstance(kPhantomName);
	check(rawPh != nullptr, "PhantomPiranha is registered");
	auto* const phRestored = static_cast<mobs::Mob*>(rawPh);
	spd::Bundle parentPh;
	parentPh.putBundlable("mob", phRestored);
	spd::Bundlable* const rawPh2 = parentPh.get("mob");
	check(rawPh2 != nullptr, "PhantomPiranha registry name resolves");
	spd::Bundle innerPh = parentPh.getBundle("mob");
	rawPh2->restoreFromBundle(innerPh);
	check(std::strcmp(rawPh2->javaClassName(), kPhantomName) == 0,
	      "restored bundle is a PhantomPiranha");
	check(std::strcmp(static_cast<mobs::Mob*>(rawPh2)->loot, kPhantomMeat) ==
	          0,
	      "restored PhantomPiranha loot");
}

// ---------------------------------------------------------------------------
// 8. random()
// ---------------------------------------------------------------------------

void testRandom() {
	resetWorld();
	const auto p = spd::makeRef<mobs::Piranha>();
	(void)p;

	watabou::Random::pushGenerator(20241215);
	bool sawPlain = false;
	bool sawPhantom = false;
	bool allPiranhas = true;
	for (int i = 0; i < 2000; i++) {
		const spd::Ref<mobs::Piranha> m = mobs::Piranha::random();
		const char* const name = m->javaClassName();
		if (std::strcmp(name, kPiranhaName) == 0) {
			sawPlain = true;
		} else if (std::strcmp(name, kPhantomName) == 0) {
			sawPhantom = true;
		} else {
			allPiranhas = false;
		}
	}
	watabou::Random::popGenerator();

	check(allPiranhas, "random() only builds Piranhas");
	check(sawPlain, "random() builds plain Piranhas");
	check(sawPhantom, "random() builds PhantomPiranhas");
}

}  // namespace

int main() {
	testDefaults();
	testStats();
	testSurprisedBy();
	testWaterMovement();
	testDryLandDeath();
	testPhantomTeleport();
	testDropsAndBundles();
	testRandom();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
