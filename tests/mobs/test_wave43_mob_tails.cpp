// Wave 43 lane B tests: the mob tails -- lootChance() with a live hero, the
// session sprite pool, the Ghoul life-link visibility and the MobSprite die
// fade.
//
// WHAT THIS PINS
//  1. Mob::lootChance() with no hero is the raw field, and a Char-level hero
//     stand-in (no Hero data) keeps that value instead of refusing.
//  2. With a live Hero the Java multiplier chain runs exactly:
//       * RingOfWealth's Wealth buff multiplies by LOOT_FACTOR^buffedBonus;
//       * Talent$BountyHunterTracker alone changes nothing, and talent points
//         without an active Preparation change nothing either;
//       * with Preparation at attack level 4 and BOUNTY_HUNTER 3 the bonus is
//         0.02f * 2^(level-1) * points = 0.48f;
//       * ShardOfOblivion adds lootChanceMultiplier()-1 (one unidentified
//         equipped weapon at trinket level 0 -> +0.2f);
//     and the additions happen in Java's order (ring, bounty, shard).
//  3. The session sprite pool: repeated sprite() calls reuse one instance per
//     mob, distinct mobs get distinct instances, the count drops exactly when a
//     mob is destroyed, and a scene-linked Char::sprite wins over the pool.
//  4. Ghoul$GhoulLifeLink::updateVisibility(): the host sprite follows
//     Dungeon.level.heroFOV[ghoul.pos]; a null ghoul or null sprite is a no-op.
//  5. MobSprite's die side: completing the die animation queues the 3-second
//     fade in the parent group, the fade runs linearly to zero, and its
//     completion erases the sprite.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/compat.h"
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Preparation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Ghoul.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Gnoll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfWealth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ShardOfOblivion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GhoulSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatSprite.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace heroes = actors::hero;
namespace mobs = actors::mobs;
namespace items_ns = game::items;
namespace sprites = actors::sprites;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestLevel;

// The dotted names the production code looks up.
const char* const kBountyHunterTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"BountyHunterTracker";
const char* const kPreparation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Preparation";
const char* const kLifeLinkName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul$GhoulLifeLink";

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
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-5f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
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

spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

spd::Ref<heroes::Hero> installHero() {
	const auto h = spd::makeRef<heroes::Hero>();
	game::Dungeon::hero = h;
	return h;
}

// ---------------------------------------------------------------------------
// 1-2. lootChance
// ---------------------------------------------------------------------------

void testLootChanceNoHero() {
	resetWorld();
	const auto mob = spd::makeRef<testmobs::MobTestMob>();
	mob->lootChance_ = 0.5f;

	checkBits(mob->lootChance(), bits(0.5f),
	          "no hero: lootChance() is the raw field");

	// A Char-level stand-in is not a Hero: the Hero-only reads (talents,
	// belongings) cannot run, so the query keeps Java's "hero has nothing"
	// value instead of refusing (Java would NPE).
	const auto standin = spd::makeRef<testmobs::TestHero>();
	testmobs::heroSlot() = standin.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);
	checkBits(mob->lootChance(), bits(0.5f),
	          "a hero stand-in without Hero data keeps the raw chance");

	testmobs::heroSlot() = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
}

void testLootChanceHeroGearAndTalents() {
	resetWorld();
	const auto mob = spd::makeRef<testmobs::MobTestMob>();
	mob->lootChance_ = 0.5f;

	// A bare hero has no belongings, talents or trinkets: every factor is 1.
	const auto ring = spd::makeRef<items_ns::rings::RingOfWealth>();
	const auto h = installHero();
	checkBits(mob->lootChance(), bits(0.5f),
	          "bare hero: every multiplier is 1");

	// --- Ring of Wealth ---------------------------------------------------
	ring->level(2);
	ring->levelKnown = true;
	ring->cursedKnown = true;
	h->belongings.ring_ = ring;
	ring->activate(h.get());

	const float ringMult =
		items_ns::rings::RingOfWealth::dropChanceMultiplier(*h);
	checkBits(ringMult,
	          bits(items_ns::rings::RingOfWealth::dropChanceMultiplier(3)),
	          "the +2 ring's Wealth bonus is LOOT_FACTOR^(2+1)");
	checkBits(mob->lootChance(), bits(0.5f * ringMult),
	          "the Wealth ring multiplies the loot chance");

	// --- BountyHunter / Preparation --------------------------------------
	(void)buffs::Buff::affect<heroes::talent::BountyHunterTracker>(
		h, kBountyHunterTracker);
	checkBits(mob->lootChance(), bits(0.5f * ringMult),
	          "the tracker alone adds nothing without Preparation");

	h->talents.add(spd::LinkedHashMap<heroes::Talent, int32_t>());
	h->talents.get(0).put(heroes::Talent::BOUNTY_HUNTER, 3);
	checkBits(mob->lootChance(), bits(0.5f * ringMult),
	          "talent points alone add nothing without Preparation");

	const auto prep =
		buffs::Buff::affect<buffs::Preparation>(h, kPreparation);
	h->invisible = 1;
	for (int i = 0; i < 9; ++i) {
		(void)prep->act();
	}
	checkEq(prep->attackLevel(), 4,
	        "9 invisible turns reach Preparation attack level 4");

	const float bhBonus = 0.02f * 8.0f * 3.0f;  // 2^(4-1) * 3 talent points
	checkBits(mob->lootChance(), bits(0.5f * (ringMult + bhBonus)),
	          "BountyHunter adds 2/4/8/16% per prep level times talent points");

	// --- Shard of Oblivion ------------------------------------------------
	// One unidentified equipped weapon at trinket level 0: the multiplier is
	// 1 + 0.2 * min(1, level+1) = 1.2. The ring slot is emptied first: a ring
	// counts as unidentified until its class is known (Ring::isIdentified is
	// Item::isIdentified && isKnown), and the Wealth buff keeps working
	// without the slot because its RingBuff holds the ring itself.
	h->belongings.ring_ = nullptr;
	h->belongings.backpack.items.add(
		spd::makeRef<items_ns::trinkets::ShardOfOblivion>());
	h->belongings.weapon_ =
		spd::makeRef<items_ns::weapon::melee::Dagger>();
	check(!h->belongings.weapon_->isIdentified(),
	      "the fresh dagger is unidentified");

	const float shardMult =
		items_ns::trinkets::ShardOfOblivion::lootChanceMultiplier();
	checkBits(shardMult, bits(1.2f),
	          "one unidentified equipped item at level 0 gives 1.2x");
	checkBits(mob->lootChance(),
	          bits(0.5f * (ringMult + bhBonus + (shardMult - 1.0f))),
	          "ShardOfOblivion adds multiplier-1, after the bounty bonus");

	// Identifying the weapon drops the shard factor back to 1.
	h->belongings.weapon_->levelKnown = true;
	h->belongings.weapon_->cursedKnown = true;
	checkBits(mob->lootChance(), bits(0.5f * (ringMult + bhBonus)),
	          "an identified weapon stops feeding the shard");

	game::Dungeon::hero = nullptr;
}

// ---------------------------------------------------------------------------
// 3. session sprite pool
// ---------------------------------------------------------------------------

void testSessionSpritePool() {
	resetWorld();
	const int baseline = mobs::Mob::sessionSpriteCount();

	auto rat = spd::makeRef<mobs::Rat>();
	sprites::CharSprite* const ratSprite = rat->sprite();
	check(ratSprite != nullptr, "Rat maps to a registered sprite");
	check(rat->sprite() == ratSprite,
	      "repeated sprite() calls reuse the session instance");
	checkEq(mobs::Mob::sessionSpriteCount(), baseline + 1,
	        "one pooled sprite for the rat");

	auto gnoll = spd::makeRef<mobs::Gnoll>();
	sprites::CharSprite* const gnollSprite = gnoll->sprite();
	check(gnollSprite != nullptr, "Gnoll maps to a registered sprite");
	check(gnollSprite != ratSprite,
	      "different mobs get different session sprites");
	checkEq(mobs::Mob::sessionSpriteCount(), baseline + 2,
	        "two pooled sprites");

	// Destroying a mob releases exactly its own entry.
	gnoll = nullptr;
	checkEq(mobs::Mob::sessionSpriteCount(), baseline + 1,
	        "destroying the gnoll releases its pooled sprite");
	check(rat->sprite() == ratSprite,
	      "the surviving mob keeps its instance");

	rat = nullptr;
	checkEq(mobs::Mob::sessionSpriteCount(), baseline,
	        "destroying the rat releases the last pooled sprite");

	// A scene-linked Char::sprite wins over the pool: Java has ONE sprite
	// field, so sprite() must not create a second instance beside it.
	auto mob = spd::makeRef<mobs::Rat>();
	auto sceneSprite = spd::makeRef<sprites::RatSprite>();
	static_cast<actors::Char&>(*mob).sprite = sceneSprite.get();
	check(mob->sprite() == sceneSprite.get(),
	      "the scene-linked sprite is returned");
	checkEq(mobs::Mob::sessionSpriteCount(), baseline,
	        "no session instance is created while the scene owns the sprite");
	static_cast<actors::Char&>(*mob).sprite = nullptr;
	mob = nullptr;

	// Without the scene link the pool creates and releases again.
	mob = spd::makeRef<mobs::Rat>();
	sprites::CharSprite* const pooled = mob->sprite();
	check(pooled != nullptr && pooled != sceneSprite.get(),
	      "a fresh mob gets a fresh session instance");
	checkEq(mobs::Mob::sessionSpriteCount(), baseline + 1,
	        "the pool holds the new instance");
	mob = nullptr;
	checkEq(mobs::Mob::sessionSpriteCount(), baseline,
	        "and releases it on destruction");
}

// ---------------------------------------------------------------------------
// 4. Ghoul life-link visibility
// ---------------------------------------------------------------------------

void testGhoulLifeLinkVisibility() {
	resetWorld();
	const auto level = openLevel();

	// The link lives on a partner ghoul and points at the downed one, exactly
	// like the real life-link. The sprite is declared first so it outlives
	// every mob in this scope.
	const auto sprite = spd::makeRef<sprites::GhoulSprite>();
	const auto downed = spd::makeRef<mobs::Ghoul>();
	downed->pos = 40;
	static_cast<actors::Char&>(*downed).sprite = sprite.get();
	level->mobs.add(downed);

	const auto host = spd::makeRef<mobs::Ghoul>();
	host->pos = 41;
	level->mobs.add(host);

	const auto link = buffs::Buff::affect<mobs::Ghoul::GhoulLifeLink>(
		host, kLifeLinkName);
	link->set(3, downed);

	level->heroFOV[40] = 1;
	sprite->visible = false;
	link->updateVisibility();
	check(sprite->visible,
	      "a life-linked ghoul in the hero FOV becomes visible");

	level->heroFOV[40] = 0;
	link->updateVisibility();
	check(!sprite->visible,
	      "a life-linked ghoul outside the hero FOV is hidden");

	// The port-only afterObserve helper walks level.mobs and updates the
	// Ghouls' links (a non-Ghoul mob in the same set is skipped).
	level->mobs.add(spd::makeRef<mobs::Rat>());
	level->heroFOV[40] = 1;
	sprite->visible = false;
	mobs::Ghoul::updateLifeLinkVisibility(*level);
	check(sprite->visible,
	      "the afterObserve helper updates the Ghoul's links");
	level->heroFOV[40] = 0;
	mobs::Ghoul::updateLifeLinkVisibility(*level);
	check(!sprite->visible,
	      "and hides them outside the hero FOV");

	// Java's null checks: no sprite and no ghoul are no-ops.
	static_cast<actors::Char&>(*downed).sprite = nullptr;
	sprite->visible = true;
	link->updateVisibility();
	check(sprite->visible, "no host sprite: visibility is left untouched");

	link->ghoul = nullptr;
	link->updateVisibility();
	check(sprite->visible, "no linked ghoul: visibility is left untouched");
}

// ---------------------------------------------------------------------------
// 5. MobSprite die side
// ---------------------------------------------------------------------------

void testMobSpriteDieFade() {
	using spd::game::com::watabou::noosa::Game;
	using spd::game::com::watabou::noosa::Group;

	// Release the previous test's level/mobs while the sprite pool is alive.
	resetWorld();

	Game::elapsed = 1.0f;

	const auto parent = spd::makeRef<Group>();
	const auto sprite = spd::makeRef<sprites::RatSprite>();
	parent->add(sprite);

	sprite->die();
	checkNear(sprite->alpha(), 1.0f, "die() leaves the sprite at full alpha");
	check(sprite->exists, "the dying sprite still exists");

	// One big frame completes the 4-frame die animation; MobSprite::onComplete
	// then queues the 3s fade, which is stepped in the same pass.
	parent->update();
	checkEq(parent->length, 2, "the fade tweener joins the parent group");
	checkNear(sprite->alpha(), 2.0f / 3.0f,
	          "the die animation completes and the 3s fade starts");
	parent->update();
	checkNear(sprite->alpha(), 1.0f / 3.0f, "the fade continues");

	// Half a second more: 2.5 of FADE_TIME, still running.
	Game::elapsed = 0.5f;
	parent->update();
	checkNear(sprite->alpha(), 1.0f / 6.0f,
	          "the fade is linear across FADE_TIME");
	check(sprite->exists, "the sprite still exists mid-fade");

	// The last half second completes the fade. It must not check alpha here:
	// FadeTweener::onComplete -> killAndErase -> CharSprite::kill ->
	// processStateRemoval(INVISIBLE) resets alpha to 1 (Java does the same), so
	// completion is observed through exists/parent.
	parent->update();
	check(!sprite->exists, "the completed fade erases the sprite");
	check(sprite->parent == nullptr, "the completed fade detaches it");

	Game::elapsed = 0.0f;
}

}  // namespace

int main() {
	testLootChanceNoHero();
	testLootChanceHeroGearAndTalents();
	testSessionSpritePool();
	testGhoulLifeLinkVisibility();
	testMobSpriteDieFade();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
