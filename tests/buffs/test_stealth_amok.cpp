// Behaviour tests for the wave-23A stealth/amok batch: Amok, Shadows, Foliage.
//
// WHAT THIS PINS
//   1. Registry identity and the BuffIndicator ids (AMOK = 9, SHADOWS = 13,
//      Java's own numbers).
//   2. Amok: NEGATIVE/announced, AMOK icon, and detach()'s enemy-to-enemy
//      aggro reset (both directions: mobs targeting the target, and the target
//      targeting mobs). A non-ENEMY or dead target resets nothing.
//   3. Shadows: POSITIVE/unannounced, SHADOWS icon, zero fade, attach counting
//      Char.invisible, the adjacent-hostile refusal, act()'s timer and
//      adjacency detach, prolong() = 2 turns, the "left" save key, and the
//      Dungeon.observe() calls (through the documented test hook).
//   4. Foliage: EMBERS becomes GRASS unless an adjacent Fire is alive, the hero
//      standing in the field gets a prolonged Shadows buff, and the Blob save
//      format round-trips.
//
// All actors stand on interior cells of a 9x9 map (x,y in [1..7]).
// Plain checks and a nonzero exit, like every suite here: no gtest.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Foliage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Amok.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Shadows.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace blobs = actors::blobs;
namespace levels = game::levels;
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

// The production names the classes answer to.
constexpr const char* kAmokName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";
constexpr const char* kShadowsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Shadows";
constexpr const char* kInvisibilityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility";
constexpr const char* kFoliageName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Foliage";
constexpr const char* kBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob";
constexpr const char* kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

// A concrete Mob that exposes the protected enemy pointer to the checks.
class StealthTestMob : public actors::mobs::Mob {
public:
	using actors::mobs::Mob::enemy;

	const char* javaClassName() const override {
		return "com.spdtest.StealthTestMob";
	}
};

// Test-only subclasses exposing the protected surface a Java test subclass
// could reach.
class ProbeShadows : public buffs::Shadows {
public:
	using buffs::Shadows::left;
};

class ProbeFoliage : public blobs::Foliage {
public:
	using blobs::Blob::off;
	using blobs::Foliage::evolve;
};

// Dungeon.observe() is a loud stub in this build; the tests install this
// recording no-op through the documented test seam.
int g_observes = 0;
void countingObserve() {
	++g_observes;
}

struct ObserveScope {
	ObserveScope() {
		g_observes = 0;
		Dungeon::setObserveHookForTest(&countingObserve);
	}
	~ObserveScope() { Dungeon::setObserveHookForTest(nullptr); }
};

void resetWorld() {
	actors::Actor::clear();
	Dungeon::level = nullptr;
	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::setObserveHookForTest(nullptr);
	Dungeon::depth = 0;
}

// Dungeon::heroChar() needs a provider whenever Dungeon::hero is set (Hero is
// not fully ported). The hero in the Foliage tests is a real Hero, so resolve
// the seam to Dungeon.hero itself (same helper as test_warlock.cpp).
actors::Char* dungeonHeroAsChar() {
	return Dungeon::hero.get();
}

void installHero(const spd::Ref<actors::hero::Hero>& hero) {
	Dungeon::hero = hero;
	Dungeon::setHeroCharProvider(&dungeonHeroAsChar);
}

std::shared_ptr<levels::BuffTestLevel> makeLevel() {
	const auto level = spd::makeRef<levels::BuffTestLevel>();
	level->setSize(9, 9);
	Dungeon::level = level;
	return level;
}

// Interior cell of the 9x9 map: x,y in [1..7].
int cell9(int x, int y) {
	return y * 9 + x;
}

std::shared_ptr<StealthTestMob> makeMob(int x, int y,
                                        actors::Char::Alignment alignment) {
	const auto mob = spd::makeRef<StealthTestMob>();
	mob->pos = cell9(x, y);
	mob->HP = mob->HT = 100;
	mob->alignment = alignment;
	if (Dungeon::level) {
		Dungeon::level->mobs.add(mob);
	}
	return mob;
}

// -- identity ---------------------------------------------------------------

void testIdentity() {
	resetWorld();

	const char* const names[] = {kAmokName, kShadowsName, kFoliageName};
	for (const char* name : names) {
		spd::Bundlable* const b = spd::newInstance(name);
		check(b != nullptr, "registry constructs the ported class");
		if (b != nullptr) {
			check(std::strcmp(b->javaClassName(), name) == 0,
			      "registry class name round-trips");
			delete b;
		}
	}

	const auto amok = spd::makeRef<buffs::Amok>();
	checkInt(amok->icon(), ui::BuffIndicator::AMOK, "Amok icon is AMOK");
	checkInt(ui::BuffIndicator::AMOK, 9, "AMOK keeps BuffIndicator.java's 9");
	check(amok->type == buffs::Buff::buffType::NEGATIVE, "Amok is NEGATIVE");
	check(amok->announced, "Amok is announced");
	check(amok->isInstanceOf(kAmokName), "Amok isInstanceOf itself");
	check(amok->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff"),
	      "Amok is a FlavourBuff");

	const auto shadows = spd::makeRef<buffs::Shadows>();
	checkInt(shadows->icon(), ui::BuffIndicator::SHADOWS,
	         "Shadows icon is SHADOWS");
	checkInt(ui::BuffIndicator::SHADOWS, 13,
	         "SHADOWS keeps BuffIndicator.java's 13");
	check(shadows->type == buffs::Buff::buffType::POSITIVE,
	      "Shadows is POSITIVE");
	check(!shadows->announced, "Shadows is unannounced");
	check(shadows->iconFadePercent() == 0.0f, "Shadows never fades");
	check(shadows->isInstanceOf(kShadowsName), "Shadows isInstanceOf itself");
	check(shadows->isInstanceOf(kInvisibilityName),
	      "Shadows is an Invisibility");
	const spd::String shadowDesc = shadows->desc();
	check(!shadowDesc.isEmpty(), "Shadows desc is not Java's null");
	check(!shadowDesc.equals(game::messages::Messages::NO_TEXT_FOUND),
	      "Shadows desc resolves the baked message text");

	const auto foliage = spd::makeRef<blobs::Foliage>();
	check(foliage->isInstanceOf(kFoliageName), "Foliage isInstanceOf itself");
	check(foliage->isInstanceOf(kBlobName), "Foliage is a Blob");
	check(foliage->actPriority() == actors::Actor::BLOB_PRIO,
	      "Foliage keeps BLOB_PRIO");
	check(std::strcmp(foliage->landmark(),
	                  "com.shatteredpixel.shatteredpixeldungeon.journal."
	                  "Notes$Landmark.GARDEN") == 0,
	      "Foliage landmark is Notes.Landmark.GARDEN");
	const spd::String foliageDesc = foliage->tileDesc();
	check(!foliageDesc.isEmpty(), "Foliage tileDesc is not Java's null");
	check(!foliageDesc.equals(game::messages::Messages::NO_TEXT_FOUND),
	      "Foliage tileDesc resolves the baked message text");
}

// -- Amok -------------------------------------------------------------------

void testAmokDetach() {
	resetWorld();
	makeLevel();

	const auto target = makeMob(4, 4, actors::Char::Alignment::ENEMY);
	const auto m1 = makeMob(2, 2, actors::Char::Alignment::ENEMY);
	const auto m2 = makeMob(6, 6, actors::Char::Alignment::ENEMY);

	m1->aggro(target.get());
	m2->aggro(target.get());
	target->aggro(m2.get());

	const auto amok = spd::makeRef<buffs::Amok>();
	check(amok->attachTo(*target), "Amok attaches to the target");

	amok->detach();

	check(m1->enemy == nullptr, "a mob targeting the target is calmed");
	check(m2->enemy == nullptr, "the second targeting mob is calmed");
	check(target->enemy == nullptr,
	      "the target calms the mob it was targeting");

	// A non-ENEMY target resets nothing.
	const auto ally = makeMob(3, 3, actors::Char::Alignment::ALLY);
	const auto m3 = makeMob(5, 5, actors::Char::Alignment::ENEMY);
	m3->aggro(ally.get());
	const auto amok2 = spd::makeRef<buffs::Amok>();
	check(amok2->attachTo(*ally), "Amok attaches to an ally");
	amok2->detach();
	check(m3->enemy == ally.get(), "a non-ENEMY target resets nothing");

	// A dead target resets nothing either.
	const auto dead = makeMob(1, 1, actors::Char::Alignment::ENEMY);
	dead->HP = 0;
	const auto m4 = makeMob(7, 7, actors::Char::Alignment::ENEMY);
	m4->aggro(dead.get());
	const auto amok3 = spd::makeRef<buffs::Amok>();
	check(amok3->attachTo(*dead), "Amok attaches to a dead target");
	amok3->detach();
	check(m4->enemy == dead.get(), "a dead target resets nothing");
}

// -- Shadows ----------------------------------------------------------------

void testShadowsAttachActDetach() {
	resetWorld();
	const ObserveScope observe;
	makeLevel();

	const auto ch = spd::makeRef<actors::BuffTestChar>();
	ch->pos = cell9(4, 4);
	ch->HP = ch->HT = 100;
	ch->alignment = actors::Char::Alignment::ALLY;

	const auto shadows = spd::makeRef<buffs::Shadows>();
	check(shadows->attachTo(*ch), "Shadows attaches in the open");
	checkInt(ch->invisible, 1, "attach counts Char.invisible up");
	check(ch->buff(kShadowsName) == shadows, "Shadows is attached by name");
	checkInt(g_observes, 1, "attach calls Dungeon.observe() once");

	shadows->prolong();
	check(shadows->act(), "act returns true while alive");
	check(ch->buff(kShadowsName) == shadows,
	      "one act after prolong leaves Shadows attached");
	check(shadows->act(), "the second act returns true");
	check(ch->buff(kShadowsName) == nullptr,
	      "the second act expires the 2-turn timer");
	checkInt(ch->invisible, 0, "detach releases the invisibility count");
	checkInt(g_observes, 2, "detach calls Dungeon.observe() once more");
}

void testShadowsAdjacency() {
	resetWorld();
	const ObserveScope observe;
	makeLevel();

	const auto ch = spd::makeRef<actors::BuffTestChar>();
	ch->pos = cell9(4, 4);
	ch->HP = ch->HT = 100;
	ch->alignment = actors::Char::Alignment::ALLY;

	const auto hostile = makeMob(4, 5, actors::Char::Alignment::ENEMY);

	const auto refused = spd::makeRef<buffs::Shadows>();
	check(!refused->attachTo(*ch),
	      "an adjacent hostile mob refuses the attach");
	check(ch->buff(kShadowsName) == nullptr, "the refusal attaches nothing");
	checkInt(ch->invisible, 0, "the refusal counts nothing");

	// Same alignment is not hostile: the attach goes through.
	hostile->alignment = actors::Char::Alignment::ALLY;
	const auto accepted = spd::makeRef<buffs::Shadows>();
	check(accepted->attachTo(*ch),
	      "an adjacent aligned mob does not refuse the attach");
	accepted->prolong();

	// Becoming hostile next turn detaches from act().
	hostile->alignment = actors::Char::Alignment::ENEMY;
	check(accepted->act(), "act returns true");
	check(ch->buff(kShadowsName) == nullptr,
	      "an adjacent hostile mob detaches in act()");
}

void testShadowsBundle() {
	resetWorld();
	const auto original = spd::makeRef<buffs::Shadows>();
	original->prolong();
	spd::Bundle saved;
	original->storeInBundle(saved);
	check(saved.contains("left"), "Shadows saves the left key");

	ProbeShadows restored;
	restored.restoreFromBundle(saved);
	check(restored.left == 2.0f, "Shadows restores left");
}

// -- Foliage ----------------------------------------------------------------

void testFoliageEmbersToGrass() {
	const int32_t cell = cell9(4, 4);

	{
		resetWorld();
		const ObserveScope observe;
		const auto level = makeLevel();
		const auto hero = spd::makeRef<actors::hero::Hero>();
		hero->pos = cell9(1, 1);
		hero->HP = hero->HT = 100;
		installHero(hero);

		level->map[static_cast<size_t>(cell)] = levels::Terrain::EMBERS;

		ProbeFoliage foliage;
		foliage.seed(*level, cell, 3);
		foliage.volume = 0;
		foliage.evolve();

		checkInt(foliage.off[static_cast<size_t>(cell)], 3,
		         "a live cell copies cur into off");
		checkInt(foliage.volume, 3, "volume is the copied field");
		check(level->map[static_cast<size_t>(cell)] ==
		          levels::Terrain::GRASS,
		      "EMBERS without adjacent fire becomes GRASS");
	}

	{
		resetWorld();
		const ObserveScope observe;
		const auto level = makeLevel();
		const auto hero = spd::makeRef<actors::hero::Hero>();
		hero->pos = cell9(1, 1);
		hero->HP = hero->HT = 100;
		installHero(hero);

		level->map[static_cast<size_t>(cell)] = levels::Terrain::EMBERS;

		const spd::Class* const fireClass = spd::findClass(kFireName);
		check(fireClass != nullptr, "Fire is registered");
		if (fireClass != nullptr) {
			const spd::Ref<blobs::Fire> fire = spd::makeRef<blobs::Fire>();
			fire->seed(*level, cell + 1, 4);
			level->blobs.put(fireClass, spd::Ref<blobs::Blob>(fire));

			ProbeFoliage foliage;
			foliage.seed(*level, cell, 3);
			foliage.volume = 0;
			foliage.evolve();

			check(level->map[static_cast<size_t>(cell)] ==
			          levels::Terrain::EMBERS,
			      "an adjacent live Fire keeps EMBERS");
		}
	}
}

void testFoliageShadows() {
	resetWorld();
	const ObserveScope observe;
	const auto level = makeLevel();
	const int32_t cell = cell9(4, 4);

	const auto hero = spd::makeRef<actors::hero::Hero>();
	hero->pos = cell;
	hero->HP = hero->HT = 100;
	installHero(hero);

	ProbeFoliage foliage;
	foliage.seed(*level, cell, 3);
	foliage.volume = 0;
	foliage.evolve();

	const spd::Ref<buffs::Buff> shadows = hero->buff(kShadowsName);
	check(shadows != nullptr, "the hero in foliage gets Shadows");
	check(shadows != nullptr &&
	          shadows->type == buffs::Buff::buffType::POSITIVE,
	      "the granted Shadows is POSITIVE");
	checkInt(hero->invisible, 1, "the granted Shadows counts invisibility");
	checkInt(g_observes, 1, "the granted Shadows observed once");

	// prolong() left the timer at 2: two acts expire it.
	if (shadows != nullptr) {
		shadows->act();
		check(hero->buff(kShadowsName) != nullptr,
		      "one act after the foliage prolong keeps it");
		shadows->act();
		check(hero->buff(kShadowsName) == nullptr,
		      "the prolong really set the timer to 2");
	}

	// A hero outside the field gets nothing.
	const int32_t empty = cell9(2, 2);
	hero->pos = empty;
	ProbeFoliage again;
	again.seed(*level, cell, 3);
	again.volume = 0;
	again.evolve();
	check(hero->buff(kShadowsName) == nullptr,
	      "a hero outside the field gets no Shadows");
}

void testFoliageBundle() {
	resetWorld();
	const auto level = makeLevel();
	const int32_t cell = cell9(4, 4);

	ProbeFoliage foliage;
	foliage.seed(*level, cell, 5);
	spd::Bundle saved;
	foliage.storeInBundle(saved);

	ProbeFoliage restored;
	restored.restoreFromBundle(saved);
	checkInt(restored.volume, 5, "Foliage round-trips volume");
	check(restored.cur.size() == static_cast<size_t>(level->length()),
	      "Foliage restore rebuilds the level-sized field");
	checkInt(restored.cur[static_cast<size_t>(cell)], 5,
	         "Foliage restore reads the seeded amount");
	check(restored.off.size() == restored.cur.size(),
	      "Foliage restore rebuilds off");
}

}  // namespace

int main() {
	testIdentity();
	testAmokDetach();
	testShadowsAttachActDetach();
	testShadowsAdjacency();
	testShadowsBundle();
	testFoliageEmbersToGrass();
	testFoliageShadows();
	testFoliageBundle();

	std::printf("stealth/amok tests: %d checks, %d failures\n", g_checks,
	            g_failures);
	return g_failures == 0 ? 0 : 1;
}
