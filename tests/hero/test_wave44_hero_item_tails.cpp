// SPD-MCU -- Wave 44 lane B: the hero/item tail seams.
//
// WHAT THIS PINS
//  1. Item::targetingPos()/throwPos(): a bare item throws along Ballistica
//     PROJECTILE -- it stops on the chosen cell, and one cell short of a wall.
//  2. Wand::targetingPos(): the wand's collisionProperties profile is used
//     (WONT_STOP runs past the chosen cell and through a wall to the map
//     edge), and a cursed, known wand switches to MAGIC_BOLT.
//  3. Levitation::detachesWithinDelay(): the strict cooldown comparison and
//     the TimeBubble / timeFreeze suspension.
//  4. Hero::die()'s blessed-ankh revive: HP drops to HT/4, Invulnerability is
//     applied, the Statistics/Catalog counters advance, the blessed ankh is
//     consumed and an unblessed one is preferred against.
//  5. Artifact$ArtifactBuff::isCursed(): the outer artifact's curse state,
//     suppressed by MagicImmune.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "HeroFixture.h"
#include "TestLevel.h"
#include "compat/compat.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invulnerability.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Levitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicImmune.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/AlchemistsToolkit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TimekeepersHourglass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Swiftthistle.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace hero_ns = actors::hero;
namespace buffs = actors::buffs;
namespace items = game::items;
namespace wands = items::wands;
namespace artifacts = items::artifacts;
namespace levels = game::levels;
namespace mechanics = game::mechanics;
namespace plants = game::plants;

using hero_ns::Hero;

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

// The buff names are the JVM binary names Char::buff() keys on (-fno-rtti).
constexpr const char* kTimeBubble =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$TimeBubble";
constexpr const char* kTimeFreeze =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeFreeze";
constexpr const char* kInvulnerability =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invulnerability";
constexpr const char* kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
constexpr const char* kKitEnergy =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"AlchemistsToolkit$kitEnergy";

// A wand with an explicit collision profile: WONT_STOP is the sharpest
// contrast with a cursed wand's forced MAGIC_BOLT.
class WideProbeWand : public wands::Wand {
public:
	WideProbeWand() { collisionProperties_ = mechanics::Ballistica::WONT_STOP; }
	const char* javaClassName() const override {
		return "com.testhero.WideProbeWand";
	}
};

// A hero with no level: only the Item/Ballistica and buff paths run.
spd::Ref<Hero> makeHero() {
	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	game::Dungeon::hero = h;
	return h;
}

// ---------------------------------------------------------------------------
// 1. Item::targetingPos / throwPos
// ---------------------------------------------------------------------------
void testThrownTargeting() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestLevel> level = testhero::makeOpenLevel(8, 8);
	const spd::Ref<Hero> h = makeHero();
	h->pos = 27;  // (3, 3) in an 8-wide map
	const spd::Ref<items::Item> item = spd::makeRef<items::Item>();

	checkEq(item->targetingPos(h.get(), 30), 30,
	        "bare item: targetingPos is throwPos and stops on the target");
	checkEq(item->throwPos(h.get(), 30), 30, "bare item: throwPos");

	// A wall at 30 stops a PROJECTILE one cell short of it.
	level->map[30] = levels::Terrain::WALL;
	level->buildFlagMaps();
	checkEq(item->targetingPos(h.get(), 30), 29,
	        "bare item: a wall stops the projectile one cell short");
}

// ---------------------------------------------------------------------------
// 2. Wand::targetingPos
// ---------------------------------------------------------------------------
void testWandTargeting() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestLevel> level = testhero::makeOpenLevel(8, 8);
	const spd::Ref<Hero> h = makeHero();
	h->pos = 27;

	level->map[30] = levels::Terrain::WALL;
	level->buildFlagMaps();

	// Wand's default profile is MAGIC_BOLT: it ignores the chosen cell and
	// stops before the wall.
	const spd::Ref<wands::Wand> plain = spd::makeRef<wands::Wand>();
	checkEq(plain->targetingPos(h.get(), 28), 29,
	        "default wand: MAGIC_BOLT stops before the wall, not at dst");

	// WONT_STOP ignores both the chosen cell and the wall.
	const spd::Ref<WideProbeWand> wide = spd::makeRef<WideProbeWand>();
	checkEq(wide->targetingPos(h.get(), 28), 30,
	        "WONT_STOP wand: runs through the wall to the last map cell");

	// A cursed, known wand forces MAGIC_BOLT regardless of its profile.
	wide->cursed = true;
	wide->cursedKnown = true;
	checkEq(wide->targetingPos(h.get(), 28), 29,
	        "cursed known wand: MAGIC_BOLT overrides collisionProperties");
}

// ---------------------------------------------------------------------------
// 3. Levitation::detachesWithinDelay
// ---------------------------------------------------------------------------
void testLevitationDetachDelay() {
	testhero::resetWorld();
	const spd::Ref<Hero> h = makeHero();

	// prolong() postpones to now + duration, so cooldown() is exactly 4.
	const spd::Ref<buffs::Levitation> lev =
		buffs::Buff::prolong<buffs::Levitation>(
			h, "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
			   "Levitation",
			4.0f);
	checkEq(static_cast<long long>(lev->cooldown()), 4,
	        "levitation cooldown is the attached duration");

	check(lev->detachesWithinDelay(5.0f),
	      "detachesWithinDelay: 4 < 5 is within the delay");
	check(!lev->detachesWithinDelay(4.0f),
	      "detachesWithinDelay: the comparison is strict (4 < 4 false)");
	check(!lev->detachesWithinDelay(3.0f),
	      "detachesWithinDelay: 4 is not within 3");

	// A TimeBubble on the target suspends the countdown.
	buffs::Buff::affect<plants::Swiftthistle::TimeBubble>(h, kTimeBubble);
	check(!lev->detachesWithinDelay(5.0f),
	      "detachesWithinDelay: TimeBubble suspends it");
	h->remove(kTimeBubble);

	// Same for the hourglass time freeze.
	buffs::Buff::affect<artifacts::TimekeepersHourglass::timeFreeze>(
		h, kTimeFreeze);
	check(!lev->detachesWithinDelay(5.0f),
	      "detachesWithinDelay: timeFreeze suspends it");
}

// ---------------------------------------------------------------------------
// 4. Hero::die() -- the blessed ankh revive
// ---------------------------------------------------------------------------
void testAnkhRevive() {
	testhero::resetWorld();
	const spd::Ref<Hero> h = makeHero();
	h->HT = 20;
	h->HP = 0;
	game::Statistics::ankhsUsed = 0;

	// The unblessed ankh is listed first; Java's scan must still pick the
	// blessed one.
	const spd::Ref<items::Ankh> plain = spd::makeRef<items::Ankh>();
	const spd::Ref<items::Ankh> blessed = spd::makeRef<items::Ankh>();
	blessed->bless();
	h->belongings.backpack.items.add(plain);
	h->belongings.backpack.items.add(blessed);

	h->die();

	checkEq(h->HP, 5, "ankh revive: HP is HT/4");
	check(h->buff(kInvulnerability) != nullptr,
	      "ankh revive: Invulnerability is applied");
	checkEq(game::Statistics::ankhsUsed, 1, "ankh revive: Statistics counted");
	check(!h->belongings.backpack.items.contains(blessed),
	      "ankh revive: the blessed ankh is consumed");
	check(h->belongings.backpack.items.contains(plain),
	      "ankh revive: the unblessed ankh is untouched");
}

// ---------------------------------------------------------------------------
// 5. Artifact::ArtifactBuff::isCursed
// ---------------------------------------------------------------------------
void testArtifactBuffCursed() {
	testhero::resetWorld();
	const spd::Ref<Hero> h = makeHero();
	const spd::Ref<artifacts::AlchemistsToolkit> kit =
		spd::makeRef<artifacts::AlchemistsToolkit>();

	// activate() creates the passive kitEnergy and gives it the outer
	// Artifact reference isCursed() reads.
	kit->activate(h.get());
	const spd::Ref<buffs::Buff> raw = h->buff(kKitEnergy);
	check(raw != nullptr, "toolkit: kitEnergy is attached by activate()");
	const spd::Ref<artifacts::Artifact::ArtifactBuff> energy =
		std::static_pointer_cast<artifacts::Artifact::ArtifactBuff>(raw);

	check(!energy->isCursed(), "isCursed: an uncursed artifact is not cursed");
	kit->cursed = true;
	check(energy->isCursed(), "isCursed: reads the outer artifact's curse");

	// Direct construction, not Buff::affect: the linker must keep
	// MagicImmune.cpp (and its registry entry) in this test binary.
	const spd::Ref<buffs::MagicImmune> immune =
		spd::makeRef<buffs::MagicImmune>();
	immune->attachTo(*h);
	check(h->buff(kMagicImmune) != nullptr, "MagicImmune is attached");
	check(!energy->isCursed(),
	      "isCursed: MagicImmune suppresses the curse");
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see (the other suites'
	// anchor).
	(void)spd::registeredClassCount();

	// Link anchor: Hero::die() reaches Invulnerability through the registry
	// (Buff::prolong<T>), which the linker cannot see either.
	{
		const spd::Ref<buffs::Invulnerability> anchor =
			spd::makeRef<buffs::Invulnerability>();
		(void)anchor;
	}

	testThrownTargeting();
	testWandTargeting();
	testLevitationDetachDelay();
	testAnkhRevive();
	testArtifactBuffCursed();

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
