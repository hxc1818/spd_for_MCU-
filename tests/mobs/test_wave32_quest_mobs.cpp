// Unit tests for the Wave 32A quest mobs (SPN v4.0.3).
//
// WHAT THIS PINS
//  1. Every ported class (13 mobs plus GnollGeomancer's three nested
//     Bundlables) is registered under its exact JVM binary name and its
//     javaClassName() round-trips.
//  2. The -fno-rtti isInstanceOf chains of the nested Buff/Item classes.
//  3. Bundle round-trips: every mob's Mob state plus each class's own save
//     keys (sprite names, recovering, hits/ability/targeted cells,
//     seen_notif_cd, sapper ids, rock positions, shielding).
//  4. DelayedRockFall's per-cell char/cell dispatch through a probe subclass.
//  5. Each mob's representable behaviour: stats, properties, default states,
//     the seeded damage rolls, the geometry gates, the passive beckon, the
//     sapper's spawn-anchored wandering, the geomancer's rock target search,
//     the spire's Pickaxe invulnerability, and the guardian's crumple.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.
// Unported systems are never driven: the tests only call what this build can
// represent (registry, bundles, stats and pure helpers).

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Crab.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalGuardian.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalSpire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalWisp.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DelayedRockFall.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/EbonyMimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/FungalCore.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/FungalSentry.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/FungalSpinner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollExile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollGeomancer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollGuard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollSapper.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/HermitCrab.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace items = game::items;
namespace mobs = actors::mobs;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestLevel;

const char* const kCrystalGuardian =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalGuardian";
const char* const kCrystalSpire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalSpire";
const char* const kCrystalWisp =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalWisp";
const char* const kDelayedRockFall =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DelayedRockFall";
const char* const kEbonyMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.EbonyMimic";
const char* const kFungalCore =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalCore";
const char* const kFungalSentry =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalSentry";
const char* const kFungalSpinner =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalSpinner";
const char* const kGnollExile =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollExile";
const char* const kGnollGeomancer =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer";
const char* const kGnollGuard =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGuard";
const char* const kGnollSapper =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollSapper";
const char* const kHermitCrab =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.HermitCrab";

const char* const kRockArmor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
	"RockArmor";
const char* const kGnollRockFall =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
	"GnollRockFall";
const char* const kBoulder =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
	"Boulder";

const char* const kBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";
const char* const kFlavourBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";
const char* const kShieldBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ShieldBuff";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kPickaxe =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.Pickaxe";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";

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

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (got == nullptr || std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got %s, want %s)\n", what,
		             got == nullptr ? "<null>" : got, want);
		++g_failures;
	}
}

// Every test starts from a blank world (the Mob suite's usual reset).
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

template <class T>
void checkClassName(const char* expected, const char* what) {
	const auto obj = spd::makeRef<T>();
	checkStr(obj->javaClassName(), expected, what);
}

// ---------------------------------------------------------------------------
// 1. Class names and registry
// ---------------------------------------------------------------------------

const char* const kRegistryNames[] = {
	kCrystalGuardian, kCrystalSpire,     kCrystalWisp,
	kDelayedRockFall, kEbonyMimic,        kFungalCore,
	kFungalSentry,    kFungalSpinner,     kGnollExile,
	kGnollGeomancer,  kGnollGuard,        kGnollSapper,
	kHermitCrab,      kRockArmor,         kGnollRockFall,
	kBoulder,
};

void testClassNames() {
	resetWorld();
	checkClassName<mobs::CrystalGuardian>(kCrystalGuardian,
	                                      "CrystalGuardian name");
	checkClassName<mobs::CrystalSpire>(kCrystalSpire, "CrystalSpire name");
	checkClassName<mobs::CrystalWisp>(kCrystalWisp, "CrystalWisp name");
	checkClassName<mobs::DelayedRockFall>(kDelayedRockFall,
	                                      "DelayedRockFall name");
	checkClassName<mobs::EbonyMimic>(kEbonyMimic, "EbonyMimic name");
	checkClassName<mobs::FungalCore>(kFungalCore, "FungalCore name");
	checkClassName<mobs::FungalSentry>(kFungalSentry, "FungalSentry name");
	checkClassName<mobs::FungalSpinner>(kFungalSpinner, "FungalSpinner name");
	checkClassName<mobs::GnollExile>(kGnollExile, "GnollExile name");
	checkClassName<mobs::GnollGeomancer>(kGnollGeomancer,
	                                     "GnollGeomancer name");
	checkClassName<mobs::GnollGuard>(kGnollGuard, "GnollGuard name");
	checkClassName<mobs::GnollSapper>(kGnollSapper, "GnollSapper name");
	checkClassName<mobs::HermitCrab>(kHermitCrab, "HermitCrab name");
	checkClassName<mobs::GnollGeomancer::RockArmor>(kRockArmor,
	                                                "RockArmor name");
	checkClassName<mobs::GnollGeomancer::GnollRockFall>(kGnollRockFall,
	                                                    "GnollRockFall name");
	checkClassName<mobs::GnollGeomancer::Boulder>(kBoulder, "Boulder name");
}

void testRegistry() {
	resetWorld();

	// Force every TU into this link through a direct construction first.
	const auto a = spd::makeRef<mobs::CrystalGuardian>();
	const auto b = spd::makeRef<mobs::CrystalSpire>();
	const auto c = spd::makeRef<mobs::CrystalWisp>();
	const auto d = spd::makeRef<mobs::DelayedRockFall>();
	const auto e = spd::makeRef<mobs::EbonyMimic>();
	const auto f = spd::makeRef<mobs::FungalCore>();
	const auto g = spd::makeRef<mobs::FungalSentry>();
	const auto h = spd::makeRef<mobs::FungalSpinner>();
	const auto i = spd::makeRef<mobs::GnollExile>();
	const auto j = spd::makeRef<mobs::GnollGeomancer>();
	const auto k = spd::makeRef<mobs::GnollGuard>();
	const auto l = spd::makeRef<mobs::GnollSapper>();
	const auto m = spd::makeRef<mobs::HermitCrab>();
	const auto n = spd::makeRef<mobs::GnollGeomancer::RockArmor>();
	const auto o = spd::makeRef<mobs::GnollGeomancer::GnollRockFall>();
	const auto p = spd::makeRef<mobs::GnollGeomancer::Boulder>();
	(void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h;
	(void)i; (void)j; (void)k; (void)l; (void)m; (void)n; (void)o; (void)p;

	for (const char* const name : kRegistryNames) {
		// The registry hands out Bundlables; wrap to free them.
		const spd::Ref<spd::Bundlable> raw(spd::newInstance(name));
		check(raw != nullptr, name);
		if (raw == nullptr) continue;
		checkStr(raw->javaClassName(), name,
		         "the registry rebuilt the right class");
	}
}

// ---------------------------------------------------------------------------
// 2. isInstanceOf chains
// ---------------------------------------------------------------------------

void testInstanceOfChains() {
	resetWorld();

	const auto delayed = spd::makeRef<mobs::DelayedRockFall>();
	check(delayed->isInstanceOf(kDelayedRockFall), "DelayedRockFall is itself");
	check(delayed->isInstanceOf(kFlavourBuff), "DelayedRockFall is a FlavourBuff");
	check(delayed->isInstanceOf(kBuff), "DelayedRockFall is a Buff");

	const auto rockfall = spd::makeRef<mobs::GnollGeomancer::GnollRockFall>();
	check(rockfall->isInstanceOf(kGnollRockFall), "GnollRockFall is itself");
	check(rockfall->isInstanceOf(kDelayedRockFall),
	      "GnollRockFall is a DelayedRockFall");
	check(rockfall->isInstanceOf(kFlavourBuff),
	      "GnollRockFall is a FlavourBuff");
	check(rockfall->isInstanceOf(kBuff), "GnollRockFall is a Buff");
	check(!rockfall->isInstanceOf(kItem), "GnollRockFall is not an Item");

	const auto armor = spd::makeRef<mobs::GnollGeomancer::RockArmor>();
	check(armor->isInstanceOf(kRockArmor), "RockArmor is itself");
	check(armor->isInstanceOf(kShieldBuff), "RockArmor is a ShieldBuff");
	check(armor->isInstanceOf(kBuff), "RockArmor is a Buff");

	const auto boulder = spd::makeRef<mobs::GnollGeomancer::Boulder>();
	check(boulder->isInstanceOf(kBoulder), "Boulder is itself");
	check(boulder->isInstanceOf(kItem), "Boulder is an Item");
	check(!boulder->isInstanceOf(kBuff), "Boulder is not a Buff");
}

// ---------------------------------------------------------------------------
// 3. Bundle round-trips
// ---------------------------------------------------------------------------

template <class T>
void checkMobBundle(const char* what) {
	const auto m = spd::makeRef<T>();
	m->HP = 7;
	spd::Bundle bundle;
	m->storeInBundle(bundle);

	const auto restored = spd::makeRef<T>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->HP, 7, what);
}

void testBundles() {
	resetWorld();

	checkMobBundle<mobs::CrystalWisp>("CrystalWisp HP round-trips");
	checkMobBundle<mobs::CrystalGuardian>("CrystalGuardian HP round-trips");
	checkMobBundle<mobs::CrystalSpire>("CrystalSpire HP round-trips");
	checkMobBundle<mobs::EbonyMimic>("EbonyMimic HP round-trips");
	checkMobBundle<mobs::FungalCore>("FungalCore HP round-trips");
	checkMobBundle<mobs::FungalSentry>("FungalSentry HP round-trips");
	checkMobBundle<mobs::FungalSpinner>("FungalSpinner HP round-trips");
	checkMobBundle<mobs::GnollExile>("GnollExile HP round-trips");
	checkMobBundle<mobs::GnollGeomancer>("GnollGeomancer HP round-trips");
	checkMobBundle<mobs::GnollGuard>("GnollGuard HP round-trips");
	checkMobBundle<mobs::GnollSapper>("GnollSapper HP round-trips");
	checkMobBundle<mobs::HermitCrab>("HermitCrab HP round-trips");

	// DelayedRockFall's "positions" key.
	{
		const auto buff = spd::makeRef<mobs::DelayedRockFall>();
		buff->setRockPositions({5, 6, 7});
		spd::Bundle bundle;
		buff->storeInBundle(bundle);

		const auto restored = spd::makeRef<mobs::DelayedRockFall>();
		restored->restoreFromBundle(bundle);
		check(restored->rockPositions.has_value() &&
		          restored->rockPositions->size() == 3,
		      "DelayedRockFall positions round-trip");
		if (restored->rockPositions.has_value() &&
		    restored->rockPositions->size() == 3) {
			checkEq((*restored->rockPositions)[0], 5, "first position");
			checkEq((*restored->rockPositions)[2], 7, "last position");
		}
	}

	// RockArmor's ShieldBuff "shielding" key.
	{
		const auto armor = spd::makeRef<mobs::GnollGeomancer::RockArmor>();
		armor->setShield(7);
		spd::Bundle bundle;
		armor->storeInBundle(bundle);
		const auto restored =
			spd::makeRef<mobs::GnollGeomancer::RockArmor>();
		restored->restoreFromBundle(bundle);
		checkEq(restored->shielding(), 7, "RockArmor shielding round-trips");
	}

	// CrystalGuardian's "recovering" key.
	{
		const auto guardian = spd::makeRef<mobs::CrystalGuardian>();
		guardian->recovering_ = true;
		spd::Bundle bundle;
		guardian->storeInBundle(bundle);
		const auto restored = spd::makeRef<mobs::CrystalGuardian>();
		restored->restoreFromBundle(bundle);
		check(restored->recovering(), "CrystalGuardian recovering round-trips");
	}

	// CrystalSpire's hits/ability/targeted cells.
	{
		const auto spire = spd::makeRef<mobs::CrystalSpire>();
		spire->hits = 2;
		spire->abilityCooldown = 3.5f;
		spire->targetedCells = {{1, 2}, {3}};
		spd::Bundle bundle;
		spire->storeInBundle(bundle);

		const auto restored = spd::makeRef<mobs::CrystalSpire>();
		restored->restoreFromBundle(bundle);
		checkEq(restored->hits, 2, "CrystalSpire hits round-trip");
		check(restored->abilityCooldown > 3.49f &&
		          restored->abilityCooldown < 3.51f,
		      "CrystalSpire ability cooldown round-trips");
		checkEq(static_cast<long long>(restored->targetedCells.size()), 2,
		        "CrystalSpire targeted cells round-trip");
		if (restored->targetedCells.size() == 2) {
			checkEq(static_cast<long long>(restored->targetedCells[0].size()),
			        2, "first targeted cell row");
			checkEq(restored->targetedCells[1][0], 3,
			        "second targeted cell row");
		}
	}

	// GnollExile's "seen_notif_cd".
	{
		const auto exile = spd::makeRef<mobs::GnollExile>();
		exile->seenNotifyCooldown = 9;
		spd::Bundle bundle;
		exile->storeInBundle(bundle);
		const auto restored = spd::makeRef<mobs::GnollExile>();
		restored->restoreFromBundle(bundle);
		checkEq(restored->seenNotifyCooldown, 9,
		        "GnollExile seenNotifyCooldown round-trips");
	}

	// GnollGuard's "sapper_id".
	{
		const auto guard = spd::makeRef<mobs::GnollGuard>();
		guard->sapperID = 42;
		spd::Bundle bundle;
		guard->storeInBundle(bundle);
		const auto restored = spd::makeRef<mobs::GnollGuard>();
		restored->restoreFromBundle(bundle);
		checkEq(restored->sapperID, 42, "GnollGuard sapperID round-trips");
	}

	// GnollSapper's own keys.
	{
		const auto sapper = spd::makeRef<mobs::GnollSapper>();
		sapper->partnerID = 12;
		sapper->spawnPos = 34;
		sapper->abilityCooldown = 5;
		sapper->lastAbilityWasRockfall = true;
		sapper->throwingRockFromPos = 7;
		sapper->throwingRockToPos = 8;
		spd::Bundle bundle;
		sapper->storeInBundle(bundle);
		const auto restored = spd::makeRef<mobs::GnollSapper>();
		restored->restoreFromBundle(bundle);
		checkEq(restored->partnerID, 12, "GnollSapper partnerID round-trips");
		checkEq(restored->spawnPos, 34, "GnollSapper spawnPos round-trips");
		checkEq(restored->abilityCooldown, 5,
		        "GnollSapper abilityCooldown round-trips");
		check(restored->lastAbilityWasRockfall,
		      "GnollSapper lastAbilityWasRockfall round-trips");
		checkEq(restored->throwingRockFromPos, 7,
		        "GnollSapper throwingRockFromPos round-trips");
		checkEq(restored->throwingRockToPos, 8,
		        "GnollSapper throwingRockToPos round-trips");
	}

	// GnollGeomancer's own keys.
	{
		const auto geomancer = spd::makeRef<mobs::GnollGeomancer>();
		geomancer->hits = 2;  // below 3: the boss-bar seam is not reached
		geomancer->abilityCooldown = 4;
		geomancer->lastAbilityWasRockfall = true;
		geomancer->throwingRocksFromPos = std::vector<int32_t>{1, -1, 3};
		geomancer->throwingRockToPos = 9;
		geomancer->sapperID = 5;
		geomancer->sapperSpawns = std::vector<int32_t>{10, -1, 12};
		spd::Bundle bundle;
		geomancer->storeInBundle(bundle);
		const auto restored = spd::makeRef<mobs::GnollGeomancer>();
		restored->restoreFromBundle(bundle);
		checkEq(restored->hits, 2, "GnollGeomancer hits round-trip");
		checkEq(restored->abilityCooldown, 4,
		        "GnollGeomancer abilityCooldown round-trips");
		check(restored->lastAbilityWasRockfall,
		      "GnollGeomancer lastAbilityWasRockfall round-trips");
		check(restored->throwingRocksFromPos.has_value() &&
		          restored->throwingRocksFromPos->size() == 3,
		      "GnollGeomancer rock positions round-trip");
		checkEq(restored->throwingRockToPos, 9,
		        "GnollGeomancer rock target round-trips");
		checkEq(restored->sapperID, 5, "GnollGeomancer sapperID round-trips");
		check(restored->sapperSpawns.has_value() &&
		          restored->sapperSpawns->size() == 3,
		      "GnollGeomancer sapper spawns round-trip");
	}
}

// ---------------------------------------------------------------------------
// 4. DelayedRockFall's per-cell dispatch
// ---------------------------------------------------------------------------

namespace {

// A probe that records which cells took the char branch and which the empty
// branch (Java's affectChar/affectCell are overridable).
class ProbeRockFall : public mobs::DelayedRockFall {
public:
	std::vector<int32_t> charsHit;
	std::vector<int32_t> cellsHit;

	const char* javaClassName() const override {
		return "com.testmobs.ProbeRockFall";
	}

	void affectChar(actors::Char* ch) override {
		charsHit.push_back(ch->pos);
	}

	void affectCell(int32_t cell) override { cellsHit.push_back(cell); }
};

}  // namespace

void testDelayedRockFallDispatch() {
	resetWorld();
	const auto level = openLevel();
	(void)level;

	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 40;
	actors::Actor::add(enemy);

	const auto probe = spd::makeRef<ProbeRockFall>();
	probe->attachTo(*enemy);
	probe->setRockPositions({40, 41});

	check(probe->act(), "DelayedRockFall act continues the turn");
	checkEq(static_cast<long long>(probe->charsHit.size()), 1,
	        "one cell had a char");
	if (probe->charsHit.size() == 1) {
		checkEq(probe->charsHit[0], 40, "the char cell is reported");
	}
	checkEq(static_cast<long long>(probe->cellsHit.size()), 1,
	        "one cell was empty");
	if (probe->cellsHit.size() == 1) {
		checkEq(probe->cellsHit[0], 41, "the empty cell is reported");
	}
	check(enemy->buff("com.testmobs.ProbeRockFall") == nullptr,
	      "the rockfall detached itself");
}

// ---------------------------------------------------------------------------
// 5. Per-mob behaviour
// ---------------------------------------------------------------------------

void testCrystalWisp() {
	resetWorld();
	const auto wisp = spd::makeRef<mobs::CrystalWisp>();

	checkEq(wisp->HP, 30, "CrystalWisp HP");
	checkEq(wisp->HT, 30, "CrystalWisp HT");
	checkEq(wisp->defenseSkill_, 16, "CrystalWisp defenseSkill");
	checkEq(wisp->EXP, 7, "CrystalWisp EXP");
	checkEq(wisp->maxLvl, -2, "CrystalWisp maxLvl");
	check(wisp->flying, "CrystalWisp flies");
	check(actors::Char::hasProp(wisp.get(), actors::Char::Property::INORGANIC),
	      "CrystalWisp is INORGANIC");
	checkEq(wisp->attackSkill(nullptr), 18, "CrystalWisp attackSkill");

	const int64_t seed = 0x51ee7;
	watabou::Random::pushGenerator(seed);
	const int32_t expectedDmg = watabou::Random::NormalIntRange(5, 10);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	const int32_t gotDmg = wisp->damageRoll();
	watabou::Random::popGenerator();
	checkEq(gotDmg, expectedDmg, "CrystalWisp damageRoll is 5-10");

	watabou::Random::pushGenerator(seed);
	// Sequence the two draws explicitly: C++ does not order the operands of
	// `+`, while the port (like Java) rolls the base DR first.
	const int32_t baseDr = wisp->Char::drRoll();
	const int32_t expectedDr = baseDr + watabou::Random::NormalIntRange(0, 5);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	const int32_t gotDr = wisp->drRoll();
	watabou::Random::popGenerator();
	checkEq(gotDr, expectedDr, "CrystalWisp drRoll adds 0-5");

	const auto level = openLevel();
	wisp->pos = 40;
	level->map[50] = levels::Terrain::MINE_CRYSTAL;
	level->buildFlagMaps();
	watabou::BoolArray passable(static_cast<std::size_t>(level->length()), 0);
	wisp->modifyPassable(passable);
	check(passable[50] != 0, "CrystalWisp can pass a crystal tile");
	check(passable[49] == 0, "CrystalWisp leaves empty tiles unpassable");

	const auto enemy = spd::makeRef<TestEnemy>();
	// 43 is (7,4): still inside the map. insideMap() excludes the border row
	// and column, so a target on 44 (the right border of a 9-wide level) would
	// stop Ballistica early.
	enemy->pos = 43;
	actors::Actor::add(enemy);
	check(wisp->canAttack(enemy.get()),
	      "CrystalWisp can magic-bolt along an open line");
}

void testCrystalGuardian() {
	resetWorld();
	const auto guardian = spd::makeRef<mobs::CrystalGuardian>();

	checkEq(guardian->HP, 100, "CrystalGuardian HP");
	checkEq(guardian->HT, 100, "CrystalGuardian HT");
	checkEq(guardian->defenseSkill_, 14, "CrystalGuardian defenseSkill");
	checkEq(guardian->EXP, 10, "CrystalGuardian EXP");
	checkEq(guardian->maxLvl, -2, "CrystalGuardian maxLvl");
	check(guardian->state == guardian->SLEEPING,
	      "CrystalGuardian starts SLEEPING");
	check(actors::Char::hasProp(guardian.get(),
	                            actors::Char::Property::INORGANIC),
	      "CrystalGuardian is INORGANIC");
	check(actors::Char::hasProp(guardian.get(),
	                            actors::Char::Property::MINIBOSS),
	      "CrystalGuardian is a MINIBOSS");
	checkEq(guardian->attackSkill(nullptr), 20,
	        "CrystalGuardian attackSkill");
	check(!guardian->recovering(), "CrystalGuardian starts intact");

	// The crumple: HP 0 is turned back into 1 and the recovery begins.
	guardian->HP = 0;
	check(guardian->isAlive(), "a crumpled guardian is still alive");
	checkEq(guardian->HP, 1, "the crumple restores 1 HP");
	check(guardian->recovering(), "the crumple starts recovery");

	// While recovering it has no defense and cannot be surprised.
	checkEq(guardian->defenseSkill(nullptr), 0,
	        "a recovering guardian has 0 defense");
	check(!guardian->surprisedBy(nullptr, false),
	      "a recovering guardian is never surprised");
}

void testCrystalSpire() {
	resetWorld();
	const auto spire = spd::makeRef<mobs::CrystalSpire>();

	checkEq(spire->HP, 300, "CrystalSpire HP");
	checkEq(spire->HT, 300, "CrystalSpire HT");
	checkEq(spire->EXP, 20, "CrystalSpire EXP");
	check(spire->state == spire->PASSIVE, "CrystalSpire starts PASSIVE");
	check(spire->alignment == actors::Char::Alignment::NEUTRAL,
	      "CrystalSpire starts NEUTRAL");
	check(actors::Char::hasProp(spire.get(), actors::Char::Property::BOSS),
	      "CrystalSpire is a BOSS");
	check(actors::Char::hasProp(spire.get(),
	                            actors::Char::Property::IMMOVABLE),
	      "CrystalSpire is IMMOVABLE");

	const auto blindness = spd::makeRef<buffs::Blindness>();
	check(spire->isImmune(*blindness), "CrystalSpire is immune to Blindness");

	check(!spire->isInvulnerable(kPickaxe),
	      "CrystalSpire is not invulnerable to the Pickaxe");
	check(spire->isInvulnerable(kBurning),
	      "CrystalSpire is invulnerable to everything else");

	const auto haste = spd::makeRef<buffs::Haste>();
	check(!spire->add(haste), "CrystalSpire accepts no buffs");

	// Damage from a non-Pickaxe source is zeroed before Char::damage.
	const int32_t before = spire->HP;
	spire->damage(10, actors::Char::DamageSource(kBurning));
	checkEq(spire->HP, before,
	        "non-Pickaxe damage does not hurt the CrystalSpire");

	spire->beckon(12);  // no-op, must not crash
	check(spire->reset(), "CrystalSpire resets");
}

void testEbonyMimic() {
	resetWorld();
	const auto mimic = spd::makeRef<mobs::EbonyMimic>();
	mimic->setLevel(2);
	mimic->alignment = actors::Char::Alignment::NEUTRAL;

	// Disguised Mimic damage is 2+2*level with equal bounds (deterministic);
	// the Ebony mimic doubles it on the surprise.
	checkEq(mimic->damageRoll(), 12, "a disguised EbonyMimic deals double");
	check(mimic->stealthy(), "EbonyMimic is stealthy");
	check(mimic->name().byteLength() > 0, "a disguised EbonyMimic has a name");

	const auto plain = spd::makeRef<mobs::Mimic>();
	plain->setLevel(2);
	check(!plain->stealthy(), "a plain Mimic is not stealthy");

	mimic->alignment = actors::Char::Alignment::ENEMY;
	check(mimic->stealthy(), "EbonyMimic stays stealthy when hostile");

	// A hostile Mimic rolls the random 1+level .. 2+2*level range; a disguised
	// one rolls the deterministic 2+2*level. Compare like with like.
	plain->alignment = actors::Char::Alignment::ENEMY;
	const int64_t seed = 0x1b0b;
	watabou::Random::pushGenerator(seed);
	const int32_t expected = plain->damageRoll();
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	const int32_t got = mimic->damageRoll();
	watabou::Random::popGenerator();
	checkEq(got, expected, "a hostile EbonyMimic rolls Mimic damage");
}

void testFungalCore() {
	resetWorld();
	const auto core = spd::makeRef<mobs::FungalCore>();

	checkEq(core->HP, 300, "FungalCore HP");
	checkEq(core->HT, 300, "FungalCore HT");
	checkEq(core->EXP, 20, "FungalCore EXP");
	check(core->state == core->PASSIVE, "FungalCore is PASSIVE");
	check(actors::Char::hasProp(core.get(), actors::Char::Property::IMMOVABLE),
	      "FungalCore is IMMOVABLE");
	check(actors::Char::hasProp(core.get(), actors::Char::Property::BOSS),
	      "FungalCore is a BOSS");
	check(core->reset(), "FungalCore resets");
	check(core->spawningWeight() == 0.0f, "FungalCore never spawns randomly");
}

void testFungalSentry() {
	resetWorld();
	const auto sentry = spd::makeRef<mobs::FungalSentry>();

	checkEq(sentry->HP, 200, "FungalSentry HP");
	checkEq(sentry->defenseSkill_, 12, "FungalSentry defenseSkill");
	checkEq(sentry->EXP, 10, "FungalSentry EXP");
	checkEq(sentry->maxLvl, -2, "FungalSentry maxLvl");
	check(sentry->state == sentry->WANDERING,
	      "FungalSentry installs its Waiting state as WANDERING");
	check(actors::Char::hasProp(sentry.get(),
	                            actors::Char::Property::IMMOVABLE),
	      "FungalSentry is IMMOVABLE");
	check(actors::Char::hasProp(sentry.get(),
	                            actors::Char::Property::MINIBOSS),
	      "FungalSentry is a MINIBOSS");
	check(!sentry->getCloser(10), "FungalSentry never gets closer");
	check(!sentry->getFurther(10), "FungalSentry never gets further");
	check(sentry->reset(), "FungalSentry resets");
	check(sentry->spawningWeight() == 0.0f,
	      "FungalSentry never spawns randomly");
	checkEq(sentry->attackSkill(nullptr), 50, "FungalSentry attackSkill");

	watabou::Random::pushGenerator(7);
	const int32_t expected = watabou::Random::NormalIntRange(5, 10);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(7);
	const int32_t got = sentry->damageRoll();
	watabou::Random::popGenerator();
	checkEq(got, expected, "FungalSentry damageRoll is 5-10");

	const auto level = openLevel();
	(void)level;
	sentry->pos = 40;
	const auto enemy = spd::makeRef<TestEnemy>();
	// 43 is (7,4): still inside the map. insideMap() excludes the border row
	// and column, so a target on 44 (the right border of a 9-wide level) would
	// stop Ballistica early.
	enemy->pos = 43;
	actors::Actor::add(enemy);
	check(sentry->canAttack(enemy.get()),
	      "FungalSentry can magic-bolt along an open line");
}

void testFungalSpinner() {
	resetWorld();
	const auto spinner = spd::makeRef<mobs::FungalSpinner>();

	checkEq(spinner->HP, 40, "FungalSpinner HP");
	checkEq(spinner->defenseSkill_, 16, "FungalSpinner defenseSkill");
	checkEq(spinner->EXP, 7, "FungalSpinner EXP");
	checkEq(spinner->maxLvl, -2, "FungalSpinner maxLvl");
	checkEq(spinner->attackProc(nullptr, 9), 9,
	        "FungalSpinner does not poison and returns the damage");

	// Regrowth immunity is a Class in Java; the -fno-rtti token is its name.
	check(spinner->isImmune(actors::Char::DamageSource(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Regrowth")),
	      "FungalSpinner is immune to Regrowth");
}

void testGnollExile() {
	resetWorld();
	const auto exile = spd::makeRef<mobs::GnollExile>();

	checkEq(exile->HP, 24, "GnollExile HP");
	checkEq(exile->defenseSkill_, 6, "GnollExile defenseSkill");
	check(exile->state == exile->PASSIVE, "GnollExile starts PASSIVE");
	check(exile->lootChance_ == 0.0f, "GnollExile rolls no normal loot");
	checkEq(exile->attackSkill(nullptr), 15, "GnollExile attackSkill");

	watabou::Random::pushGenerator(3);
	const int32_t expected = watabou::Random::NormalIntRange(1, 10);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(3);
	const int32_t got = exile->damageRoll();
	watabou::Random::popGenerator();
	checkEq(got, expected, "GnollExile damageRoll is 1-10");

	// A passive exile is still attracted, but stays passive, and only when
	// the cooldown allows it.
	exile->target = 3;
	exile->seenNotifyCooldown = 0;
	exile->beckon(55);
	checkEq(exile->target, 55, "a passive exile is beckoned");
	check(exile->state == exile->PASSIVE,
	      "beckoning does not aggro a passive exile");
	exile->seenNotifyCooldown = 30;
	exile->beckon(56);
	checkEq(exile->target, 55, "the cooldown limits passive beckoning");
	exile->seenNotifyCooldown = 0;
	exile->state = exile->WANDERING;
	exile->beckon(57);
	checkEq(exile->target, 57, "an aggroed exile is beckoned normally");

	// The +1 reach: two tiles away through open space, but not through a wall.
	const auto level = openLevel();
	exile->pos = 40;
	const auto foe = spd::makeRef<TestEnemy>();
	foe->pos = 42;
	check(exile->canAttack(foe.get()),
	      "GnollExile reaches two tiles through open space");
	// The distance map is 8-connected, so all three two-step intermediates
	// between 42 and 40 (32, 41 and 50) must be walls to block the reach.
	level->map[32] = levels::Terrain::WALL;
	level->map[41] = levels::Terrain::WALL;
	level->map[50] = levels::Terrain::WALL;
	level->buildFlagMaps();
	check(!exile->canAttack(foe.get()),
	      "a wall blocks the exile's extended reach");
}

void testGnollGuard() {
	resetWorld();
	const auto guard = spd::makeRef<mobs::GnollGuard>();

	checkEq(guard->HP, 35, "GnollGuard HP");
	checkEq(guard->defenseSkill_, 15, "GnollGuard defenseSkill");
	checkEq(guard->EXP, 7, "GnollGuard EXP");
	checkEq(guard->maxLvl, -2, "GnollGuard maxLvl");
	checkStr(guard->loot,
	         "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	         "Spear",
	         "GnollGuard loot is a Spear");
	check(guard->lootChance_ == 0.1f, "GnollGuard loot chance");
	check(!guard->hasSapper(), "GnollGuard starts unlinked");
	checkEq(guard->attackSkill(nullptr), 20, "GnollGuard attackSkill");

	const auto level = openLevel();
	guard->pos = 40;
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 60;
	guard->enemy = enemy.get();

	watabou::Random::pushGenerator(11);
	const int32_t expectedRanged = watabou::Random::NormalIntRange(16, 22);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(11);
	const int32_t gotRanged = guard->damageRoll();
	watabou::Random::popGenerator();
	checkEq(gotRanged, expectedRanged, "GnollGuard ranged damage is 16-22");

	enemy->pos = 41;
	watabou::Random::pushGenerator(11);
	const int32_t expectedMelee = watabou::Random::NormalIntRange(6, 12);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(11);
	const int32_t gotMelee = guard->damageRoll();
	watabou::Random::popGenerator();
	checkEq(gotMelee, expectedMelee, "GnollGuard melee damage is 6-12");

	// The spear reaches two tiles in a straight open line only.
	guard->pos = 40;
	enemy->pos = 42;
	check(guard->canAttack(enemy.get()),
	      "GnollGuard spears two tiles through open space");
	level->map[41] = levels::Terrain::WALL;
	level->buildFlagMaps();
	check(!guard->canAttack(enemy.get()),
	      "a wall blocks the guard's spear");
}

void testGnollSapper() {
	resetWorld();
	const auto sapper = spd::makeRef<mobs::GnollSapper>();

	checkEq(sapper->HP, 45, "GnollSapper HP");
	checkEq(sapper->defenseSkill_, 15, "GnollSapper defenseSkill");
	checkEq(sapper->EXP, 10, "GnollSapper EXP");
	checkEq(sapper->maxLvl, -2, "GnollSapper maxLvl");
	check(sapper->state == sapper->SLEEPING, "GnollSapper starts SLEEPING");
	check(actors::Char::hasProp(sapper.get(),
	                            actors::Char::Property::MINIBOSS),
	      "GnollSapper is a MINIBOSS");
	check(sapper->spawningWeight() == 0.0f,
	      "GnollSapper never spawns randomly");
	check(sapper->reset(), "GnollSapper resets");
	check(!sapper->getPartner(), "an unlinked sapper has no partner");

	sapper->spawnPos = 37;
	mobs::GnollSapper::Wandering wandering(*sapper);
	checkEq(wandering.randomDestination(), 37,
	        "GnollSapper wanders back to its spawn");

	sapper->abilityCooldown = 10;
	sapper->damage(15, actors::Char::DamageSource(kBurning));
	// int 10 - 15/10f = 8.5 -> truncated to 8.
	checkEq(sapper->abilityCooldown, 8,
	        "damage shortens the sapper's ability cooldown");
}

void testGnollGeomancer() {
	resetWorld();
	const auto geomancer = spd::makeRef<mobs::GnollGeomancer>();

	checkEq(geomancer->HP, 150, "GnollGeomancer HP");
	checkEq(geomancer->EXP, 20, "GnollGeomancer EXP");
	check(geomancer->state == geomancer->SLEEPING,
	      "GnollGeomancer starts SLEEPING");
	check(actors::Char::hasProp(geomancer.get(),
	                            actors::Char::Property::BOSS),
	      "GnollGeomancer is a BOSS");
	check(actors::Char::hasProp(geomancer.get(),
	                            actors::Char::Property::IMMOVABLE),
	      "GnollGeomancer is IMMOVABLE");
	check(geomancer->reset(), "GnollGeomancer resets");
	check(geomancer->spawningWeight() == 0.0f,
	      "GnollGeomancer never spawns randomly");
	check(!geomancer->getCloser(10), "GnollGeomancer never gets closer");
	check(!geomancer->getFurther(10), "GnollGeomancer never gets further");
	check(geomancer->description().byteLength() > 0,
	      "a sleeping GnollGeomancer describes itself");

	const auto level = openLevel();
	(void)level;
	const auto target = spd::makeRef<TestEnemy>();
	target->pos = 40;
	geomancer->pos = 0;
	geomancer->fieldOfView.assign(static_cast<std::size_t>(level->length()),
	                              0);

	check(!mobs::GnollGeomancer::prepRockThrowAttack(target.get(),
	                                                 geomancer.get())
	           .has_value(),
	      "no boulder means no rock throw");

	level->map[30] = levels::Terrain::MINE_BOULDER;
	level->buildFlagMaps();
	geomancer->fieldOfView[30] = 1;
	const auto aim =
		mobs::GnollGeomancer::prepRockThrowAttack(target.get(),
		                                         geomancer.get());
	check(aim.has_value(), "a visible boulder in line is a throw target");
	if (aim.has_value()) {
		check(aim->sourcePos.has_value() && *aim->sourcePos == 30,
		      "the rock is thrown from the boulder");
		check(aim->collisionPos.has_value() && *aim->collisionPos == 40,
		      "the rock is aimed at the target");
	}

	// A rockfall appends its GnollRockFall buff to the source.
	watabou::Random::pushGenerator(21);
	const bool prepared = mobs::GnollGeomancer::prepRockFallAttack(
		target.get(), geomancer.get(), 2, false);
	watabou::Random::popGenerator();
	check(prepared, "prepRockFallAttack reports success");
	check(geomancer->buff(kGnollRockFall) != nullptr,
	      "the rockfall buff is attached to the geomancer");
	const spd::Ref<buffs::Buff> rockfall = geomancer->buff(kGnollRockFall);
	if (rockfall != nullptr) {
		check(static_cast<mobs::GnollGeomancer::GnollRockFall*>(
		          rockfall.get())
		          ->rockPositions.has_value(),
		      "the rockfall buff remembers its cells");
	}
}

void testHermitCrab() {
	resetWorld();
	const auto hermit = spd::makeRef<mobs::HermitCrab>();
	const auto crab = spd::makeRef<mobs::Crab>();

	checkEq(hermit->HP, 25, "HermitCrab HP");
	checkEq(hermit->HT, 25, "HermitCrab HT");
	check(hermit->baseSpeed == 1.0f, "HermitCrab is half-speed");
	check(hermit->lootChance_ == 0.5f, "HermitCrab loot chance");

	const int64_t seed = 0x2c4b;
	watabou::Random::pushGenerator(seed);
	const int32_t crabBase = crab->drRoll();
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	const int32_t hermitDr = hermit->drRoll();
	watabou::Random::popGenerator();
	checkEq(hermitDr, crabBase + 2, "HermitCrab adds 2 DR");
}

}  // namespace

int main() {
	testClassNames();
	testRegistry();
	testInstanceOfChains();
	testBundles();
	testDelayedRockFallDispatch();
	testCrystalWisp();
	testCrystalGuardian();
	testCrystalSpire();
	testEbonyMimic();
	testFungalCore();
	testFungalSentry();
	testFungalSpinner();
	testGnollExile();
	testGnollGuard();
	testGnollSapper();
	testGnollGeomancer();
	testHermitCrab();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
