// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic.
//
// WHAT THIS PINS (Mimic.java v4.0.3, 361 lines)
//  1. The instance initializer (:55-65): EXP 0, NEUTRAL alignment, PASSIVE
//     state, the DEMONIC property, the MimicSprite dotted name, level 0, no
//     items, not stealthy, and the dotted class name. HP/HT stay 0 until
//     setLevel() -- Java's adjustStats is the only writer.
//  2. setLevel()/adjustStats(): HP = HT = (1+level)*6, defenseSkill = 2+level/2,
//     enemySeen = true, and the alignment/state are left alone.
//  3. The disguise and every wakeup: stopHiding() sets HUNTING but keeps
//     NEUTRAL (Java does not touch alignment there); damage(), defenseProc(),
//     die() and a NEGATIVE buff flip NEUTRAL to ENEMY and wake to HUNTING; a
//     POSITIVE buff does not.
//  4. damageRoll(): NormalIntRange(2+2*level, 2+2*level) while disguised
//     (still two Float draws, like Java) and NormalIntRange(1+level,
//     2+2*level) once hostile -- replayed against the seeded RNG stream.
//  5. drRoll(): Char::drRoll() first, then NormalIntRange(0, 1+level/2).
//  6. attackSkill(): INFINITE_ACCURACY only while NEUTRAL, target visible and
//     non-null; 6+level otherwise.
//  7. beckon(): a disguised mimic ignores it; a hostile one runs Mob's body.
//     spawningWeight() is 0 and reset() leaves PASSIVE but rewinds anything
//     else to WANDERING.
//  8. spawnAt(): pos/level/stats are set, the passed items are stored, the
//     prize is generated (seeded so case 0 always picks the ported Gold), the
//     three Overloads agree, and a Mimic subclass refuses.
//  9. The "level"/"items"/"stealthy" save keys round-trip through Bundle, and
//     restore's Java-order NEUTRAL -> ENEMY fixup runs for an awake mimic but
//     not for a PASSIVE one.
// 10. The registry can rebuild a Mimic from its dotted name.
// 11. interact()'s hero branch: with the hero invisible, the mimic stops
//     hiding, turns ENEMY and spends the hero's turn instead of attacking.
// 12. name()/description()'s disguised branch comes from Heap's messages;
//     a stealthy mimic omits the hidden hint.
// 13. die() clears an empty stored list (the drop loop runs zero times) and
//     still reaches Mob's loot roll.
//
// FATAL PATHS (re-exec'd child only -- spd::throwJavaException aborts):
//   * die-with-items   -- the stored items reach Dungeon.level.drop(), a loud
//                         stub in this build;
//   * reveal-in-fov    -- stopHiding()'s GLog/Speck/Sample announcement;
//   * spawn-ebony     -- EbonyMimic is still unported (GoldenMimic and
//                         CrystalMimic are ported now);
//   * interact-non-hero-- Char::interact is unported.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
namespace mobs = actors::mobs;
namespace items = game::items;
namespace messages = game::messages;
namespace hero = actors::hero;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestHero;
using testmobs::TestLevel;

const char* const kMimicName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
const char* const kGoldName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Gold";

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

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, no limited drops, depth 0 and the default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	game::Dungeon::depth = 0;
	watabou::Random::resetGenerators();
}

spd::Ref<TestLevel> openLevel(int w = 9, int h = 9) {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, w, h);
	game::Dungeon::level = level;
	return level;
}

// The hero seam used by tests that only need a Char-level hero.
actors::Char* heroProvider() {
	return game::Dungeon::hero.get();
}

// Finds a seed whose first Random.Int(5) is `wanted`: spawnAt's prize switch is
// the first draw, so this pins the Gold case without depending on an
// unported Generator class.
int64_t seedForFirstInt5(int wanted) {
	for (int64_t seed = 0;; ++seed) {
		watabou::Random::pushGenerator(seed);
		const int32_t got = watabou::Random::Int(5);
		watabou::Random::popGenerator();
		if (got == wanted) return seed;
	}
}

// Mimic's die() dispatches into the virtual rollToDropLoot(). The real body
// aborts at Level::drop when items are stored, so this probe counts the call
// and leaves the unported drop to the fatal subprocess case.
class RecordingMimic : public mobs::Mimic {
public:
	int lootCalls = 0;
	void rollToDropLoot() override { ++lootCalls; }
};

// Mob::lootChance() refuses whenever a hero is representable. This probe pins
// the chance at 0 so die() can run Mob's loot roll headless (the same pattern
// as test_mob_die.cpp's LootStub).
class NoLootMimic : public mobs::Mimic {
public:
	float lootChance() override { return 0.0f; }
};

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto mimic = spd::makeRef<mobs::Mimic>();

	checkEq(mimic->HP, 0, "Mimic starts with HP 0 (no setLevel yet)");
	checkEq(mimic->HT, 0, "Mimic starts with HT 0");
	checkEq(mimic->EXP, 0, "Mimic EXP is 0");
	checkEq(mimic->level, 0, "Mimic level starts at 0");
	check(!mimic->items_.has_value(), "Mimic starts with a null items list");
	check(!mimic->stealthy(), "Mimic is not stealthy by default");
	check(mimic->alignment == actors::Char::Alignment::NEUTRAL,
	      "Mimic starts NEUTRAL");
	check(mimic->state == mimic->PASSIVE, "Mimic starts PASSIVE");
	check(mimic->properties().contains(actors::Char::Property::DEMONIC),
	      "Mimic has the DEMONIC property");
	check(mimic->spriteClass != nullptr &&
	          std::strcmp(mimic->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "MimicSprite") == 0,
	      "Mimic spriteClass is MimicSprite");
	check(std::strcmp(mimic->javaClassName(), kMimicName) == 0,
	      "Mimic javaClassName");
}

// ---------------------------------------------------------------------------
// 2. setLevel / adjustStats
// ---------------------------------------------------------------------------

void testSetLevel() {
	resetWorld();
	const auto mimic = spd::makeRef<mobs::Mimic>();

	mimic->setLevel(0);
	checkEq(mimic->level, 0, "setLevel stores 0");
	checkEq(mimic->HP, 6, "level 0 HP");
	checkEq(mimic->HT, 6, "level 0 HT");
	checkEq(mimic->defenseSkill_, 2, "level 0 defenseSkill");
	check(mimic->enemySeen, "adjustStats marks the enemy seen");

	mimic->setLevel(4);
	checkEq(mimic->level, 4, "setLevel stores 4");
	checkEq(mimic->HP, 30, "level 4 HP");
	checkEq(mimic->HT, 30, "level 4 HT");
	checkEq(mimic->defenseSkill_, 4, "level 4 defenseSkill");

	mimic->setLevel(9);
	checkEq(mimic->HP, 60, "level 9 HP");
	checkEq(mimic->defenseSkill_, 6, "level 9 defenseSkill (2 + 9/2)");

	// setLevel only touches the stats: the disguise stays.
	check(mimic->alignment == actors::Char::Alignment::NEUTRAL,
	      "setLevel leaves the alignment alone");
	check(mimic->state == mimic->PASSIVE, "setLevel leaves the state alone");
}

// ---------------------------------------------------------------------------
// 3. Disguise and wakeups
// ---------------------------------------------------------------------------

void testDisguiseAndWakeups() {
	// stopHiding(): HUNTING, alignment untouched.
	{
		resetWorld();
		const auto mimic = spd::makeRef<mobs::Mimic>();
		mimic->stopHiding();
		check(mimic->state == mimic->HUNTING,
		      "stopHiding moves PASSIVE to HUNTING");
		check(mimic->alignment == actors::Char::Alignment::NEUTRAL,
		      "stopHiding does not change the alignment");
	}

	// damage() wakes a passive mimic.
	{
		resetWorld();
		const auto mimic = spd::makeRef<mobs::Mimic>();
		mimic->HP = 10;
		mimic->HT = 10;
		mimic->damage(2, actors::Char::DamageSource("com.testmobs.TestDamage"));
		checkEq(mimic->HP, 8, "damage still subtracts HP after waking");
		check(mimic->alignment == actors::Char::Alignment::ENEMY,
		      "damage turns NEUTRAL into ENEMY");
		check(mimic->state == mimic->HUNTING, "damage wakes to HUNTING");
	}

	// defenseProc() wakes a passive mimic.
	{
		resetWorld();
		// Mob::defenseProc() calls surprisedBy(), which reads Dungeon.level.
		const auto level = openLevel();
		(void)level;
		const auto mimic = spd::makeRef<mobs::Mimic>();
		TestEnemy enemy;
		enemy.pos = 41;
		checkEq(mimic->defenseProc(&enemy, 3), 3,
		        "defenseProc returns the damage");
		check(mimic->alignment == actors::Char::Alignment::ENEMY,
		      "defenseProc turns NEUTRAL into ENEMY");
		check(mimic->state == mimic->HUNTING,
		      "defenseProc wakes to HUNTING");
	}

	// add(NEGATIVE) wakes; add(POSITIVE) does not.
	{
		resetWorld();
		const auto mimic = spd::makeRef<mobs::Mimic>();
		const auto negative = spd::makeRef<testmobs::bufftest::NamedBuff>(
			"com.testmobs.NegativeBuff");
		negative->type = actors::buffs::Buff::buffType::NEGATIVE;
		check(mimic->add(negative), "a negative buff is added");
		check(mimic->alignment == actors::Char::Alignment::ENEMY,
		      "a negative buff turns NEUTRAL into ENEMY");
		check(mimic->state == mimic->HUNTING,
		      "a negative buff wakes to HUNTING");

		const auto mimic2 = spd::makeRef<mobs::Mimic>();
		const auto positive = spd::makeRef<testmobs::bufftest::NamedBuff>(
			"com.testmobs.PositiveBuff");
		positive->type = actors::buffs::Buff::buffType::POSITIVE;
		check(mimic2->add(positive), "a positive buff is added");
		check(mimic2->alignment == actors::Char::Alignment::NEUTRAL,
		      "a positive buff keeps the disguise");
		check(mimic2->state == mimic2->PASSIVE,
		      "a positive buff keeps PASSIVE");
	}

	// die() wakes and dispatches into rollToDropLoot().
	{
		resetWorld();
		const auto level = openLevel();
		(void)level;
		const auto mimic = spd::makeRef<RecordingMimic>();
		mimic->pos = 40;
		mimic->setLevel(1);
		mimic->die();
		check(mimic->alignment == actors::Char::Alignment::ENEMY,
		      "die turns NEUTRAL into ENEMY");
		check(mimic->state == mimic->HUNTING, "die wakes to HUNTING");
		checkEq(mimic->HP, 0, "die zeroes HP");
		checkEq(mimic->lootCalls, 1,
		        "die dispatches into the virtual rollToDropLoot()");
	}
}

// ---------------------------------------------------------------------------
// 4-6. Combat numbers
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const int64_t seed = 0x51ee7;
	const auto mimic = spd::makeRef<mobs::Mimic>();
	mimic->setLevel(3);

	// Disguised: NormalIntRange(8, 8) -- still two Float draws.
	watabou::Random::pushGenerator(seed);
	const int32_t expectedHidden = watabou::Random::NormalIntRange(8, 8);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	const int32_t gotHidden = mimic->damageRoll();
	watabou::Random::popGenerator();
	checkEq(gotHidden, expectedHidden, "disguised damageRoll is 2+2*level");
	checkEq(gotHidden, 8, "disguised damageRoll at level 3 is 8");

	// Hostile: NormalIntRange(4, 8).
	mimic->alignment = actors::Char::Alignment::ENEMY;
	watabou::Random::pushGenerator(seed);
	const int32_t expectedHostile = watabou::Random::NormalIntRange(4, 8);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	const int32_t gotHostile = mimic->damageRoll();
	watabou::Random::popGenerator();
	checkEq(gotHostile, expectedHostile,
	        "hostile damageRoll is NormalIntRange(1+level, 2+2*level)");
}

void testDrRoll() {
	resetWorld();
	const int64_t seed = 0x1d20;
	const auto mimic = spd::makeRef<mobs::Mimic>();
	mimic->setLevel(3);

	// Java evaluates super.drRoll() first, then NormalIntRange(0, 1+level/2).
	watabou::Random::pushGenerator(seed);
	actors::Char& asChar = *mimic;
	const int32_t base = asChar.actors::Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 2);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = mimic->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(got, base + extra,
	        "drRoll = Char::drRoll() then NormalIntRange(0, 1+level/2)");
	checkEq(nextGot, nextExpected, "drRoll consumes exactly those draws");
}

void testAttackSkill() {
	resetWorld();
	const auto mimic = spd::makeRef<mobs::Mimic>();
	mimic->setLevel(3);

	TestEnemy enemy;
	enemy.invisible = 0;
	checkEq(mimic->attackSkill(&enemy), actors::Char::INFINITE_ACCURACY,
	        "a disguised mimic has infinite accuracy on a visible target");

	enemy.invisible = 1;
	checkEq(mimic->attackSkill(&enemy), 9,
	        "an invisible target gets 6+level");
	checkEq(mimic->attackSkill(nullptr), 9, "a null target gets 6+level");

	enemy.invisible = 0;
	mimic->alignment = actors::Char::Alignment::ENEMY;
	checkEq(mimic->attackSkill(&enemy), 9,
	        "a hostile mimic gets 6+level even on a visible target");
}

// ---------------------------------------------------------------------------
// 7. beckon / spawningWeight / reset
// ---------------------------------------------------------------------------

void testBeckonAndReset() {
	resetWorld();
	const auto mimic = spd::makeRef<mobs::Mimic>();

	mimic->target = -1;
	mimic->beckon(12);
	checkEq(mimic->target, -1, "a disguised mimic ignores beckon");
	check(mimic->state == mimic->PASSIVE,
	      "a disguised mimic keeps PASSIVE after beckon");

	mimic->alignment = actors::Char::Alignment::ENEMY;
	mimic->beckon(12);
	checkEq(mimic->target, 12, "a hostile mimic records the beckon cell");
	check(mimic->state == mimic->WANDERING,
	      "a hostile mimic wanders after beckon");

	checkEq(static_cast<long long>(mimic->spawningWeight() * 1000.0f), 0,
	        "spawningWeight is 0");

	mimic->state = mimic->PASSIVE;
	check(mimic->reset(), "reset returns true");
	check(mimic->state == mimic->PASSIVE, "reset keeps PASSIVE");
	mimic->state = mimic->HUNTING;
	check(mimic->reset(), "reset returns true when awake");
	check(mimic->state == mimic->WANDERING, "reset rewinds to WANDERING");
}

// ---------------------------------------------------------------------------
// 8. spawnAt
// ---------------------------------------------------------------------------

void testSpawnAt() {
	resetWorld();
	const auto level = openLevel();
	(void)level;
	game::Dungeon::depth = 5;

	const auto gold = spd::makeRef<items::Gold>();
	const int64_t seed = seedForFirstInt5(0);  // prize switch case 0: Gold

	watabou::Random::pushGenerator(seed);
	const auto mimic = mobs::Mimic::spawnAt(40, {gold});
	watabou::Random::popGenerator();

	checkEq(mimic->pos, 40, "spawnAt places the mimic");
	checkEq(mimic->level, 5, "spawnAt uses Dungeon.scalingDepth()");
	checkEq(mimic->HP, 36, "spawnAt adjusts HP for the level");
	checkEq(mimic->HT, 36, "spawnAt adjusts HT for the level");
	checkEq(mimic->defenseSkill_, 4, "spawnAt adjusts defenseSkill");
	check(mimic->enemySeen, "spawnAt marks the enemy seen");
	check(mimic->alignment == actors::Char::Alignment::NEUTRAL,
	      "a spawned mimic is still disguised");
	check(mimic->state == mimic->PASSIVE, "a spawned mimic is PASSIVE");
	check(mimic->items_.has_value(), "spawnAt creates the items list");
	if (mimic->items_.has_value()) {
		checkEq(mimic->items_->size(), 2,
		        "spawnAt stores the item and the generated prize");
		check(mimic->items_->get(0) == gold, "the given item is stored first");
		check(mimic->items_->get(1) != nullptr &&
		          mimic->items_->get(1)->isInstanceOf(kGoldName),
		      "the seeded prize is Gold");
	}

	// The class overload and the useDecks overload agree with the simple one.
	watabou::Random::pushGenerator(seed);
	const auto byClass = mobs::Mimic::spawnAt(41, kMimicName, {});
	watabou::Random::popGenerator();
	checkEq(byClass->pos, 41, "the class overload places the mimic");
	checkEq(byClass->level, 5, "the class overload scales the level");
	check(byClass->items_.has_value() && byClass->items_->size() == 1,
	      "the class overload stores only the prize");

	watabou::Random::pushGenerator(seed);
	const auto noDecks = mobs::Mimic::spawnAt(42, false, {});
	watabou::Random::popGenerator();
	checkEq(noDecks->pos, 42, "the useDecks overload places the mimic");
	check(noDecks->items_.has_value() && noDecks->items_->size() == 1,
	      "the useDecks overload stores only the prize");
}

// ---------------------------------------------------------------------------
// 9. Bundle round-trip
// ---------------------------------------------------------------------------

void testBundle() {
	resetWorld();
	const auto mimic = spd::makeRef<mobs::Mimic>();
	mimic->setLevel(3);
	mimic->items_.emplace();
	mimic->items_->add(spd::makeRef<items::Gold>());
	mimic->items_->add(spd::makeRef<items::Gold>());
	mimic->stealthy_ = true;
	mimic->state = mimic->WANDERING;
	mimic->enemySeen = false;

	spd::Bundle bundle;
	mimic->storeInBundle(bundle);
	check(bundle.contains("level"), "the level key is written");
	check(bundle.contains("items"), "the items key is written");
	check(bundle.contains("stealthy"), "the stealthy key is written");

	const auto restored = spd::makeRef<mobs::Mimic>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->level, 3, "the level round-trips");
	checkEq(restored->HP, 24, "the level-scaled HP round-trips");
	checkEq(restored->HT, 24, "the level-scaled HT round-trips");
	checkEq(restored->defenseSkill_, 3, "the level-scaled defenseSkill");
	check(restored->stealthy(), "the stealthy flag round-trips");
	check(restored->items_.has_value() &&
	          restored->items_->size() == 2,
	      "both stored items round-trip");
	if (restored->items_.has_value()) {
		for (const spd::Ref<items::Item>& item : *restored->items_) {
			check(item != nullptr && item->isInstanceOf(kGoldName),
			      "each restored item is a Gold");
		}
	}
	check(restored->state == restored->WANDERING,
	      "the AI state round-trips");
	check(restored->alignment == actors::Char::Alignment::ENEMY,
	      "restore turns an awake NEUTRAL mimic into ENEMY");

	// A PASSIVE mimic has no "items" key and keeps its disguise after restore.
	const auto passive = spd::makeRef<mobs::Mimic>();
	spd::Bundle passiveBundle;
	passive->storeInBundle(passiveBundle);
	check(!passiveBundle.contains("items"),
	      "a null items list writes no key");
	const auto passiveRestored = spd::makeRef<mobs::Mimic>();
	passiveRestored->restoreFromBundle(passiveBundle);
	check(!passiveRestored->items_.has_value(),
	      "a missing items key restores null");
	check(passiveRestored->state == passiveRestored->PASSIVE,
	      "the PASSIVE state round-trips");
	check(passiveRestored->alignment ==
	          actors::Char::Alignment::NEUTRAL,
	      "a PASSIVE mimic stays NEUTRAL after restore");
}

// ---------------------------------------------------------------------------
// 10. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the Mimic TU into this link: its registration lives there.
	const auto probe = spd::makeRef<mobs::Mimic>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kMimicName);
	check(raw != nullptr, "Mimic is registered");
	if (raw == nullptr) return;
	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), kMimicName) == 0,
	      "the registry built a Mimic");
	asMob->maxLvl = 42;

	spd::Bundle parent;
	parent.putBundlable("mob", asMob);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "the Mimic registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::Mob*>(raw2);
	checkEq(restored->maxLvl, 42, "a Mimic bundle field round-trips");
	checkEq(restored->HT, 0, "the restored Mimic's HT");
}

// ---------------------------------------------------------------------------
// 11. interact(): the hero branch
// ---------------------------------------------------------------------------

void testInteractHero() {
	resetWorld();
	const auto level = openLevel();
	(void)level;

	const auto mimic = spd::makeRef<mobs::Mimic>();
	mimic->pos = 40;

	const auto h = spd::makeRef<hero::Hero>();
	h->pos = 41;
	// Invisibility sends Java down the else branch: no attack, the hero just
	// spends a turn and the mimic turns hostile.
	h->invisible = 1;
	game::Dungeon::hero = h;

	check(mimic->interact(h.get()), "interact returns true");
	check(mimic->alignment == actors::Char::Alignment::ENEMY,
	      "interact turns the mimic ENEMY");
	check(mimic->state == mimic->HUNTING, "interact stops the disguise");
}

// ---------------------------------------------------------------------------
// 12. name() / description()
// ---------------------------------------------------------------------------

void testNameAndDescription() {
	resetWorld();
	const auto mimic = spd::makeRef<mobs::Mimic>();
	items::Heap heap;

	const spd::String chest =
		messages::Messages::get(heap.messageClass(), "chest");
	const spd::String chestDesc =
		messages::Messages::get(heap.messageClass(), "chest_desc");

	check(mimic->name() == chest, "a disguised mimic is named like a chest");

	const spd::String hint = mimic->description();
	check(hint.startsWith(chestDesc),
	      "a disguised mimic describes itself as a chest");
	check(hint.byteLength() > chestDesc.byteLength(),
	      "a non-stealthy mimic appends the hidden hint");

	mimic->stealthy_ = true;
	check(mimic->description() == chestDesc,
	      "a stealthy mimic omits the hidden hint");
}

// ---------------------------------------------------------------------------
// 13. die() with an empty stored list clears it
// ---------------------------------------------------------------------------

void testDieClearsEmptyItems() {
	resetWorld();
	const auto level = openLevel();
	(void)level;

	// A dead hero satisfies Mob::rollToDropLoot()'s Dungeon.hero read while
	// skipping destroy()'s live-hero EXP tail (a documented refusal).
	game::Dungeon::hero = spd::makeRef<hero::Hero>();
	game::Dungeon::hero->lvl = 1;
	game::Dungeon::hero->HP = 0;
	game::Dungeon::setHeroCharProvider(&heroProvider);

	const auto mimic = spd::makeRef<NoLootMimic>();
	mimic->pos = 40;
	mimic->setLevel(1);
	mimic->items_.emplace();  // an empty stored list

	mimic->die();
	check(!mimic->items_.has_value(),
	      "die clears the stored list (Java sets items = null)");
	checkEq(mimic->HP, 0, "die zeroes HP");

	game::Dungeon::setHeroCharProvider(nullptr);
}

// ---------------------------------------------------------------------------
// Fatal paths -- re-exec'd child only
// ---------------------------------------------------------------------------

void caseDieWithItems() {
	resetWorld();
	const auto level = openLevel();
	(void)level;

	const auto mimic = spd::makeRef<mobs::Mimic>();
	mimic->pos = 40;
	mimic->setLevel(2);
	mimic->items_.emplace();
	mimic->items_->add(spd::makeRef<items::Gold>());
	mimic->die();  // rollToDropLoot -> Dungeon.level.drop (loud stub)
}

void caseRevealInFov() {
	resetWorld();
	const auto level = openLevel();

	const auto mimic = spd::makeRef<mobs::Mimic>();
	mimic->pos = 40;
	mimic->HP = 6;
	mimic->HT = 6;
	actors::Actor::add(mimic);

	const auto h = spd::makeRef<TestHero>();
	h->pos = 41;
	testmobs::heroSlot() = h.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);

	level->heroFOV[40] = 1;
	mimic->stopHiding();  // GLog/Speck/Sample announcement
}

void caseSpawnEbony() {
	resetWorld();
	// EbonyMimic is the remaining unported Mimic subclass (GoldenMimic and
	// CrystalMimic are ported in this wave).
	mobs::Mimic::spawnAt(
		40,
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.EbonyMimic",
		{});
}

void caseInteractNonHero() {
	resetWorld();
	const auto mimic = spd::makeRef<mobs::Mimic>();
	TestEnemy enemy;
	enemy.pos = 41;
	mimic->interact(&enemy);  // Char::interact is unported
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"die-with-items", caseDieWithItems},
	{"reveal-in-fov", caseRevealInFov},
	{"spawn-ebony", caseSpawnEbony},
	{"interact-non-hero", caseInteractNonHero},
};

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
	for (const Case& c : kCases) {
		if (std::string(c.name) == name) {
			std::fprintf(stderr, "fatal-case %s: entering\n", name);
			c.fn();
			std::fprintf(stderr, "fatal-case %s: SURVIVED, expected abort\n",
			             name);
			return kSurvived;
		}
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
	return std::string(buf, static_cast<size_t>(n));
#endif
}

int runParent(const std::string& exe) {
	int failures = 0;
	for (const Case& c : kCases) {
		const std::string cmd = "\"" + exe + "\" " + c.name;
		const int rc = std::system(cmd.c_str());
		// Never rc > 0: Windows aborts can return negative NTSTATUS values.
		const bool died =
			rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-20s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testDefaults();
	testSetLevel();
	testDisguiseAndWakeups();
	testDamageRoll();
	testDrRoll();
	testAttackSkill();
	testBeckonAndReset();
	testSpawnAt();
	testBundle();
	testRegistryRoundTrip();
	testInteractHero();
	testNameAndDescription();
	testDieClearsEmptyItems();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		++g_failures;
	} else {
		g_failures += runParent(exe);
	}

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
