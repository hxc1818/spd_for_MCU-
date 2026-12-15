// Unit tests for the Wave 32A trinket family
// (src/game/.../items/trinkets/*.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity for every trinket, nested class and tracker: the exact JVM
//     binary names, registry resolution/newInstance, the isInstanceOf chains
//     (X -> Trinket -> Item, PlaceHolder -> Trinket, RandomTrinket -> Item,
//     trackers -> FlavourBuff -> Buff) and the Messages chains.
//  2. The Trinket base: levelKnown/unique from the initializer, the
//     non-upgradable predicate, energyVal() = 5, and restoreFromBundle()
//     re-marking levelKnown/cursedKnown for pre-2.5 saves.
//  3. upgradeEnergyCost() for every concrete trinket (and PlaceHolder's 0),
//     at level 0 and after an upgrade.
//  4. trinketLevel(Class) through a real Hero + Belongings lookup, and every
//     static multiplier/level formula with its -1 (no trinket) branch and its
//     0..3 switch cases.
//  5. Bundle round trips: Item keys + each class's own keys ("feels" /
//     "shuffles", "rolled_trinkets", "left", the GasSpewer cell/depth/branch/
//     gas_type/gas_quantity, mnemonicExtended), both directly and through the
//     class registry.
//  6. Ported behaviour with no unported system: TrinketCatalyst's save of the
//     rolled list, the MossyClump/TrapMechanism seeded feeling decks (2 grass/
//     4 water and 3 traps/3 chasm per cycle), DimensionalSundial's clock seam,
//     ShardOfOblivion's loot multiplier and passive-ID gate, VialOfBlood's
//     hero-HT healing cap, and ChaoticCenser's turn math + tracker ticks.
//
// NOT CALLED (documented seams):
//   * TrinketCatalyst::doPickUp (Item::doPickUp is a loud stub);
//   * GasSpewer::act() in its depth-matching branch (needs a full Level).
// ShardOfOblivion::execute(IDENTIFY) is called only for its static
// curUser/curItem assignment; the selector UI behind it is unported.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ChaoticCenser.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/CrackedSpyglass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/DimensionalSundial.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ExoticCrystals.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/EyeOfNewt.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/FerretTuft.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/MimicTooth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/MossyClump.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ParchmentScrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/PetrifiedSeed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/RatSkull.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/SaltCube.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ShardOfOblivion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ThirteenLeafClover.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/TrapMechanism.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/Trinket.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/TrinketCatalyst.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/VialOfBlood.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/WondrousResin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace trinkets = spdn::items::trinkets;
namespace buffs_ns = spdn::actors::buffs;
namespace hero_ns = spdn::actors::hero;
namespace items_ns = spdn::items;
namespace messages = spdn::messages;

const char* const kTrinket =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket";
const char* const kPlaceHolder =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket$"
	"PlaceHolder";
const char* const kCatalyst =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrinketCatalyst";
const char* const kRandomTrinket =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrinketCatalyst$"
	"RandomTrinket";
const char* const kChaoticCenser =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ChaoticCenser";
const char* const kCenserGasTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ChaoticCenser$CenserGasTracker";
const char* const kGasSpewer =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ChaoticCenser$GasSpewer";
const char* const kCrackedSpyglass =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.CrackedSpyglass";
const char* const kDimensionalSundial =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"DimensionalSundial";
const char* const kExoticCrystals =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ExoticCrystals";
const char* const kEyeOfNewt =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.EyeOfNewt";
const char* const kFerretTuft =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.FerretTuft";
const char* const kMimicTooth =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.MimicTooth";
const char* const kMossyClump =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.MossyClump";
const char* const kParchmentScrap =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ParchmentScrap";
const char* const kPetrifiedSeed =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.PetrifiedSeed";
const char* const kRatSkull =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.RatSkull";
const char* const kSaltCube =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.SaltCube";
const char* const kShardOfOblivion =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ShardOfOblivion";
const char* const kWandUseTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ShardOfOblivion$WandUseTracker";
const char* const kThrownUseTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ShardOfOblivion$ThrownUseTracker";
const char* const kThirteenLeafClover =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ThirteenLeafClover";
const char* const kTrapMechanism =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrapMechanism";
const char* const kVialOfBlood =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.VialOfBlood";
const char* const kWondrousResin =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.WondrousResin";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";
const char* const kFlavourBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";
// Java: Buff extends Actor, and Actor extends Object.
const char* const kActor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor";
const char* const kObject = "java.lang.Object";
const char* const kRegrowth =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Regrowth";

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
	const float diff = got > want ? got - want : want - got;
	if (diff > 1e-5f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

void checkStr(const spd::String& got, const char* want, const char* what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s\n  got  \"%s\"\n  want \"%s\"\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

void checkMessageChain(const messages::MessageClass* c,
                       const char* const* names, int count,
                       const char* what) {
	for (int i = 0; i < count; ++i) {
		++g_checks;
		if (c == nullptr || std::strcmp(c->name, names[i]) != 0) {
			std::fprintf(stderr, "FAIL: %s message chain entry %d\n", what, i);
			++g_failures;
			return;
		}
		c = c->superclass;
	}
}

// Exposes Trinket's protected upgradeEnergyCost()/trinketLevel() without
// changing the production access level.
template <class T>
struct Expose : T {
	int32_t cost() { return this->upgradeEnergyCost(); }
};

struct World {
	spd::Ref<hero_ns::Hero> hero;
	int64_t oldSeed;
	int32_t oldDepth;
	int32_t oldBranch;

	World()
		: oldSeed(spdn::Dungeon::seed),
		  oldDepth(spdn::Dungeon::depth),
		  oldBranch(spdn::Dungeon::branch) {
		spdn::Dungeon::hero = nullptr;
		spdn::actors::Actor::clear();
		hero = spd::makeRef<hero_ns::Hero>();
		spdn::Dungeon::hero = hero;
		// Dungeon::heroChar() refuses a set hero without a provider (Dungeon.h).
		spdn::Dungeon::setHeroCharProvider(
			[]() -> spdn::actors::Char* { return spdn::Dungeon::hero.get(); });
		spdn::Dungeon::seed = 0;
		spdn::Dungeon::depth = 0;
		spdn::Dungeon::branch = 0;
	}
	~World() {
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::seed = oldSeed;
		spdn::Dungeon::depth = oldDepth;
		spdn::Dungeon::branch = oldBranch;
	}
};

template <class T>
spd::Ref<T> carry(World& world, const spd::Ref<T>& item) {
	world.hero->belongings.backpack.items.add(item);
	return item;
}

void checkRegistered(const char* name) {
	check(spd::findClass(name) != nullptr, name);
	const spd::Ref<spd::Bundlable> made(spd::newInstance(name));
	check(made != nullptr, name);
	if (made != nullptr) {
		checkStr(spd::String(made->javaClassName()), name, name);
	}
}

template <class T>
void checkTrinketIdentity(T& item, const char* name, const char* what) {
	checkStr(spd::String(item.javaClassName()), name, what);
	check(item.isInstanceOf(name), "isInstanceOf self");
	check(item.isInstanceOf(kTrinket), "isInstanceOf Trinket");
	check(item.isInstanceOf(kItem), "isInstanceOf Item");
	check(!item.isInstanceOf(kBuff), "a trinket is not a Buff");
	const char* chain[] = {name, kTrinket, kItem, kObject};
	checkMessageChain(item.messageClass(), chain, 4, what);
}

template <class T>
void checkTrackerIdentity(T& tracker, const char* name, const char* what) {
	checkStr(spd::String(tracker.javaClassName()), name, what);
	check(tracker.isInstanceOf(name), "tracker isInstanceOf self");
	check(tracker.isInstanceOf(kFlavourBuff),
	      "tracker isInstanceOf FlavourBuff");
	check(tracker.isInstanceOf(kBuff), "tracker isInstanceOf Buff");
	const char* chain[] = {name, kFlavourBuff, kBuff, kActor, kObject};
	checkMessageChain(tracker.messageClass(), chain, 5, what);
}

// Saves `item`, renames the class, restores it through the registry and
// returns the restored object (or null when the registry can't build it).
template <class T>
spd::Ref<T> restoreThroughRegistry(T& item) {
	spd::Bundle saved;
	item.storeInBundle(saved);
	saved.putString("__className", item.javaClassName());
	spd::Bundle parent;
	parent.putBundle("it", saved);
	spd::Bundlable* const raw = parent.get("it");
	if (raw == nullptr) return nullptr;
	return spd::Ref<T>(static_cast<T*>(raw));
}

// ---------------------------------------------------------------------------
// 1. Identity, registry, Messages
// ---------------------------------------------------------------------------
void testIdentity() {
	const char* const registryNames[] = {
		kChaoticCenser, kCenserGasTracker, kGasSpewer, kCrackedSpyglass,
		kDimensionalSundial, kExoticCrystals, kEyeOfNewt, kFerretTuft,
		kMimicTooth, kMossyClump, kParchmentScrap, kPetrifiedSeed, kRatSkull,
		kSaltCube, kShardOfOblivion, kWandUseTracker, kThrownUseTracker,
		kThirteenLeafClover, kTrapMechanism, kPlaceHolder, kCatalyst,
		kRandomTrinket, kVialOfBlood, kWondrousResin,
	};
	for (const char* name : registryNames) {
		checkRegistered(name);
	}

	trinkets::ChaoticCenser censer;
	checkTrinketIdentity(censer, kChaoticCenser, "ChaoticCenser");
	trinkets::CrackedSpyglass spyglass;
	checkTrinketIdentity(spyglass, kCrackedSpyglass, "CrackedSpyglass");
	trinkets::DimensionalSundial sundial;
	checkTrinketIdentity(sundial, kDimensionalSundial, "DimensionalSundial");
	trinkets::ExoticCrystals crystals;
	checkTrinketIdentity(crystals, kExoticCrystals, "ExoticCrystals");
	trinkets::EyeOfNewt eye;
	checkTrinketIdentity(eye, kEyeOfNewt, "EyeOfNewt");
	trinkets::FerretTuft ferret;
	checkTrinketIdentity(ferret, kFerretTuft, "FerretTuft");
	trinkets::MimicTooth tooth;
	checkTrinketIdentity(tooth, kMimicTooth, "MimicTooth");
	trinkets::MossyClump moss;
	checkTrinketIdentity(moss, kMossyClump, "MossyClump");
	trinkets::ParchmentScrap scrap;
	checkTrinketIdentity(scrap, kParchmentScrap, "ParchmentScrap");
	trinkets::PetrifiedSeed seed;
	checkTrinketIdentity(seed, kPetrifiedSeed, "PetrifiedSeed");
	trinkets::RatSkull skull;
	checkTrinketIdentity(skull, kRatSkull, "RatSkull");
	trinkets::SaltCube salt;
	checkTrinketIdentity(salt, kSaltCube, "SaltCube");
	trinkets::ShardOfOblivion shard;
	checkTrinketIdentity(shard, kShardOfOblivion, "ShardOfOblivion");
	trinkets::ThirteenLeafClover clover;
	checkTrinketIdentity(clover, kThirteenLeafClover, "ThirteenLeafClover");
	trinkets::TrapMechanism mechanism;
	checkTrinketIdentity(mechanism, kTrapMechanism, "TrapMechanism");
	trinkets::VialOfBlood vial;
	checkTrinketIdentity(vial, kVialOfBlood, "VialOfBlood");
	trinkets::WondrousResin resin;
	checkTrinketIdentity(resin, kWondrousResin, "WondrousResin");

	trinkets::Trinket::PlaceHolder holder;
	checkTrinketIdentity(holder, kPlaceHolder, "Trinket$PlaceHolder");

	trinkets::TrinketCatalyst catalyst;
	checkStr(spd::String(catalyst.javaClassName()), kCatalyst,
	         "TrinketCatalyst");
	check(catalyst.isInstanceOf(kCatalyst), "catalyst isInstanceOf self");
	check(catalyst.isInstanceOf(kItem), "catalyst isInstanceOf Item");
	check(!catalyst.isInstanceOf(kBuff), "catalyst is not a Buff");
	const char* catalystChain[] = {kCatalyst, kItem, kObject};
	checkMessageChain(catalyst.messageClass(), catalystChain, 3,
	                  "TrinketCatalyst");

	trinkets::TrinketCatalyst::RandomTrinket randomTrinket;
	checkStr(spd::String(randomTrinket.javaClassName()), kRandomTrinket,
	         "TrinketCatalyst$RandomTrinket");
	check(randomTrinket.isInstanceOf(kRandomTrinket),
	      "RandomTrinket isInstanceOf self");
	check(randomTrinket.isInstanceOf(kItem),
	      "RandomTrinket isInstanceOf Item");
	const char* randomChain[] = {kRandomTrinket, kItem, kObject};
	checkMessageChain(randomTrinket.messageClass(), randomChain, 3,
	                  "TrinketCatalyst$RandomTrinket");

	// CenserGasTracker extends Buff directly, not FlavourBuff.
	trinkets::ChaoticCenser::CenserGasTracker gasTracker;
	checkStr(spd::String(gasTracker.javaClassName()), kCenserGasTracker,
	         "CenserGasTracker");
	check(gasTracker.isInstanceOf(kCenserGasTracker),
	      "gas tracker isInstanceOf self");
	check(gasTracker.isInstanceOf(kBuff), "gas tracker isInstanceOf Buff");
	const char* gasChain[] = {kCenserGasTracker, kBuff, kActor, kObject};
	checkMessageChain(gasTracker.messageClass(), gasChain, 4,
	                  "CenserGasTracker");
	trinkets::ChaoticCenser::GasSpewer gasSpewer;
	checkTrackerIdentity(gasSpewer, kGasSpewer, "GasSpewer");
	trinkets::ShardOfOblivion::WandUseTracker wandTracker;
	checkTrackerIdentity(wandTracker, kWandUseTracker, "WandUseTracker");
	trinkets::ShardOfOblivion::ThrownUseTracker thrownTracker;
	checkTrackerIdentity(thrownTracker, kThrownUseTracker,
	                     "ThrownUseTracker");

	// Real text through the chains.
	checkStr(messages::Messages::get(skull.messageClass(), "name"),
	         "rat skull", "Messages: RatSkull.name");
	checkStr(messages::Messages::get(holder.messageClass(), "name"),
	         "trinket", "Messages: PlaceHolder.name");
	checkStr(messages::Messages::get(wandTracker.messageClass(), "name"),
	         "Unidentified Wand Used",
	         "Messages: WandUseTracker.name");
	checkStr(messages::Messages::get(thrownTracker.messageClass(), "name"),
	         "Unidentified Thrown Weapon Used",
	         "Messages: ThrownUseTracker.name");
}

// ---------------------------------------------------------------------------
// 2. Trinket base
// ---------------------------------------------------------------------------
void testBase() {
	trinkets::RatSkull skull;
	check(skull.unique, "trinkets are unique");
	check(skull.levelKnown, "the initializer marks the level known");
	check(!skull.cursedKnown, "the initializer does not mark curses known");
	check(!skull.isIdentified(),
	      "isIdentified is levelKnown && cursedKnown");
	skull.cursedKnown = true;
	check(skull.isIdentified(), "identified once both are known");
	check(!skull.isUpgradable(), "trinkets are not scroll-upgradable");
	checkEq(skull.energyVal(), 5, "energyVal is 5");
	checkEq(skull.level(), 0, "starts at level 0");

	// restoreFromBundle re-marks both for pre-2.5 saves.
	trinkets::RatSkull fresh;
	fresh.levelKnown = false;
	fresh.cursedKnown = false;
	spd::Bundle saved;
	fresh.storeInBundle(saved);
	trinkets::RatSkull restored;
	restored.restoreFromBundle(saved);
	check(restored.levelKnown && restored.cursedKnown,
	      "restore marks level and curses known");

	// info() appends statsDesc() after Item::info().
	trinkets::FerretTuft ferret;
	ferret.cursedKnown = true;
	check(ferret.info().contains("evasion"),
	      "info() carries the stats description");
}

// ---------------------------------------------------------------------------
// 3. upgradeEnergyCost()
// ---------------------------------------------------------------------------
void testEnergyCost() {
	checkEq(Expose<trinkets::Trinket::PlaceHolder>().cost(), 0,
	        "PlaceHolder costs 0");
	checkEq(Expose<trinkets::RatSkull>().cost(), 6, "RatSkull level 0");
	checkEq(Expose<trinkets::CrackedSpyglass>().cost(), 6,
	        "CrackedSpyglass level 0");
	checkEq(Expose<trinkets::DimensionalSundial>().cost(), 6,
	        "DimensionalSundial level 0");
	checkEq(Expose<trinkets::ExoticCrystals>().cost(), 6,
	        "ExoticCrystals level 0");
	checkEq(Expose<trinkets::EyeOfNewt>().cost(), 6, "EyeOfNewt level 0");
	checkEq(Expose<trinkets::FerretTuft>().cost(), 6, "FerretTuft level 0");
	checkEq(Expose<trinkets::MimicTooth>().cost(), 6, "MimicTooth level 0");
	checkEq(Expose<trinkets::ParchmentScrap>().cost(), 10,
	        "ParchmentScrap level 0");
	checkEq(Expose<trinkets::PetrifiedSeed>().cost(), 6,
	        "PetrifiedSeed level 0");
	checkEq(Expose<trinkets::SaltCube>().cost(), 6, "SaltCube level 0");
	checkEq(Expose<trinkets::ShardOfOblivion>().cost(), 6,
	        "ShardOfOblivion level 0");
	checkEq(Expose<trinkets::ThirteenLeafClover>().cost(), 6,
	        "ThirteenLeafClover level 0");
	checkEq(Expose<trinkets::TrapMechanism>().cost(), 6,
	        "TrapMechanism level 0");
	checkEq(Expose<trinkets::VialOfBlood>().cost(), 6, "VialOfBlood level 0");
	checkEq(Expose<trinkets::WondrousResin>().cost(), 10,
	        "WondrousResin level 0");

	Expose<trinkets::MossyClump> moss;
	checkEq(moss.cost(), 10, "MossyClump level 0");
	moss.upgrade();
	checkEq(moss.cost(), 15, "MossyClump level 1 is 15");
	Expose<trinkets::WondrousResin> resin;
	resin.upgrade();
	resin.upgrade();
	checkEq(resin.cost(), 20, "WondrousResin level 2 is 20");
	Expose<trinkets::ChaoticCenser> censer;
	censer.upgrade();
	checkEq(censer.cost(), 8, "ChaoticCenser level 1 is 8");
}

// ---------------------------------------------------------------------------
// 4. Multiplier formulas
// ---------------------------------------------------------------------------
void testFormulas() {
	// -1 is the no-trinket level every no-arg form passes when absent.
	checkNear(trinkets::RatSkull::exoticChanceMultiplier(-1), 1.0f,
	          "RatSkull(-1)");
	checkNear(trinkets::RatSkull::exoticChanceMultiplier(0), 2.0f,
	          "RatSkull(0)");
	checkNear(trinkets::RatSkull::exoticChanceMultiplier(3), 5.0f,
	          "RatSkull(3)");

	checkNear(trinkets::CrackedSpyglass::extraLootChance(-1), 0.0f,
	          "Spyglass(-1)");
	checkNear(trinkets::CrackedSpyglass::extraLootChance(0), 0.375f,
	          "Spyglass(0)");
	checkNear(trinkets::CrackedSpyglass::extraLootChance(1), 0.75f,
	          "Spyglass(1)");

	checkNear(trinkets::ExoticCrystals::consumableExoticChance(-1), 0.0f,
	          "Exotic(-1)");
	checkNear(trinkets::ExoticCrystals::consumableExoticChance(0), 0.2f,
	          "Exotic(0)");
	checkNear(trinkets::ExoticCrystals::extraConsumableChance(1), 1.0f / 3.0f,
	          "Exotic extra(1)");
	checkNear(trinkets::ExoticCrystals::extraConsumableChance(3), 1.0f,
	          "Exotic extra(3)");

	checkNear(trinkets::EyeOfNewt::visionRangeMultiplier(-1), 1.0f,
	          "Eye(-1)");
	checkNear(trinkets::EyeOfNewt::visionRangeMultiplier(0), 0.875f,
	          "Eye(0)");
	checkNear(trinkets::EyeOfNewt::visionRangeMultiplier(1), 0.75f,
	          "Eye(1)");
	checkEq(trinkets::EyeOfNewt::mindVisionRange(-1), 0, "Mind(-1)");
	checkEq(trinkets::EyeOfNewt::mindVisionRange(0), 2, "Mind(0)");
	checkEq(trinkets::EyeOfNewt::mindVisionRange(1), 3, "Mind(1)");

	checkNear(trinkets::FerretTuft::evasionMultiplier(-1), 1.0f, "Ferret(-1)");
	checkNear(trinkets::FerretTuft::evasionMultiplier(0), 1.125f,
	          "Ferret(0)");
	checkNear(trinkets::FerretTuft::evasionMultiplier(1), 1.25f,
	          "Ferret(1)");

	checkNear(trinkets::MimicTooth::mimicChanceMultiplier(-1), 1.0f,
	          "Mimic(-1)");
	checkNear(trinkets::MimicTooth::mimicChanceMultiplier(0), 1.5f,
	          "Mimic(0)");
	checkNear(trinkets::MimicTooth::mimicChanceMultiplier(1), 2.0f,
	          "Mimic(1)");
	checkNear(trinkets::MimicTooth::ebonyMimicChance(-1), 0.0f,
	          "Ebony(-1)");
	checkNear(trinkets::MimicTooth::ebonyMimicChance(0), 0.125f,
	          "Ebony(0)");
	checkNear(trinkets::MimicTooth::ebonyMimicChance(1), 0.25f,
	          "Ebony(1)");

	checkNear(trinkets::ParchmentScrap::enchantChanceMultiplier(-1), 1.0f,
	          "Scrap enchant default");
	checkNear(trinkets::ParchmentScrap::enchantChanceMultiplier(0), 2.0f,
	          "Scrap enchant(0)");
	checkNear(trinkets::ParchmentScrap::enchantChanceMultiplier(1), 4.0f,
	          "Scrap enchant(1)");
	checkNear(trinkets::ParchmentScrap::enchantChanceMultiplier(2), 7.0f,
	          "Scrap enchant(2)");
	checkNear(trinkets::ParchmentScrap::enchantChanceMultiplier(3), 10.0f,
	          "Scrap enchant(3)");
	checkNear(trinkets::ParchmentScrap::curseChanceMultiplier(0), 1.5f,
	          "Scrap curse(0)");
	checkNear(trinkets::ParchmentScrap::curseChanceMultiplier(1), 2.0f,
	          "Scrap curse(1)");
	checkNear(trinkets::ParchmentScrap::curseChanceMultiplier(2), 1.0f,
	          "Scrap curse(2)");
	checkNear(trinkets::ParchmentScrap::curseChanceMultiplier(3), 0.0f,
	          "Scrap curse(3)");

	checkNear(trinkets::PetrifiedSeed::grassLootMultiplier(-1), 1.0f,
	          "Seed grass(-1)");
	checkNear(trinkets::PetrifiedSeed::grassLootMultiplier(0), 1.0f,
	          "Seed grass(0)");
	checkNear(trinkets::PetrifiedSeed::grassLootMultiplier(3), 1.25f,
	          "Seed grass(3)");
	checkNear(trinkets::PetrifiedSeed::stoneInsteadOfSeedChance(-1), 0.0f,
	          "Seed stone(-1)");
	checkNear(trinkets::PetrifiedSeed::stoneInsteadOfSeedChance(0), 0.25f,
	          "Seed stone(0)");
	checkNear(trinkets::PetrifiedSeed::stoneInsteadOfSeedChance(1), 0.46f,
	          "Seed stone(1)");
	checkNear(trinkets::PetrifiedSeed::stoneInsteadOfSeedChance(2), 0.65f,
	          "Seed stone(2)");
	checkNear(trinkets::PetrifiedSeed::stoneInsteadOfSeedChance(3), 0.8f,
	          "Seed stone(3)");

	checkNear(trinkets::SaltCube::hungerGainMultiplier(-1), 1.0f,
	          "Salt hunger(-1)");
	checkNear(trinkets::SaltCube::hungerGainMultiplier(0), 0.8f,
	          "Salt hunger(0)");
	checkNear(trinkets::SaltCube::hungerGainMultiplier(3), 0.5f,
	          "Salt hunger(3)");
	checkNear(trinkets::SaltCube::healthRegenMultiplier(-1), 1.0f,
	          "Salt regen(-1)");
	checkNear(trinkets::SaltCube::healthRegenMultiplier(0), 0.84f,
	          "Salt regen(0)");
	checkNear(trinkets::SaltCube::healthRegenMultiplier(1), 0.73f,
	          "Salt regen(1)");
	checkNear(trinkets::SaltCube::healthRegenMultiplier(2), 0.66f,
	          "Salt regen(2)");
	checkNear(trinkets::SaltCube::healthRegenMultiplier(3), 0.6f,
	          "Salt regen(3)");

	checkNear(trinkets::ThirteenLeafClover::alterHeroDamageChance(-1), 0.0f,
	          "Clover(-1)");
	checkNear(trinkets::ThirteenLeafClover::alterHeroDamageChance(0), 0.25f,
	          "Clover(0)");
	checkNear(trinkets::ThirteenLeafClover::alterHeroDamageChance(3), 1.0f,
	          "Clover(3)");

	checkNear(trinkets::VialOfBlood::totalHealMultiplier(-1), 1.0f,
	          "Vial(-1)");
	checkNear(trinkets::VialOfBlood::totalHealMultiplier(0), 1.125f,
	          "Vial(0)");
	checkNear(trinkets::VialOfBlood::totalHealMultiplier(3), 1.5f,
	          "Vial(3)");

	checkNear(trinkets::WondrousResin::positiveCurseEffectChance(-1), 0.0f,
	          "Resin positive(-1)");
	checkNear(trinkets::WondrousResin::positiveCurseEffectChance(0), 0.25f,
	          "Resin positive(0)");
	checkNear(trinkets::WondrousResin::extraCurseEffectChance(0), 0.125f,
	          "Resin extra(0)");
	checkNear(trinkets::WondrousResin::extraCurseEffectChance(3), 0.5f,
	          "Resin extra(3)");
	trinkets::WondrousResin::forcePositive = true;
	checkNear(trinkets::WondrousResin::positiveCurseEffectChance(), 1.0f,
	          "Resin forcePositive");
	trinkets::WondrousResin::forcePositive = false;

	checkNear(trinkets::MossyClump::overrideNormalLevelChance(-1), 0.0f,
	          "Moss(-1)");
	checkNear(trinkets::MossyClump::overrideNormalLevelChance(0), 0.25f,
	          "Moss(0)");
	checkNear(trinkets::MossyClump::overrideNormalLevelChance(3), 1.0f,
	          "Moss(3)");

	checkNear(trinkets::TrapMechanism::overrideNormalLevelChance(-1), 0.0f,
	          "Trap(-1)");
	checkNear(trinkets::TrapMechanism::overrideNormalLevelChance(0), 0.25f,
	          "Trap(0)");
	checkNear(trinkets::TrapMechanism::revealHiddenTrapChance(-1), 0.0f,
	          "Trap reveal(-1)");
	checkNear(trinkets::TrapMechanism::revealHiddenTrapChance(0), 0.1f,
	          "Trap reveal(0)");
	checkNear(trinkets::TrapMechanism::revealHiddenTrapChance(3), 0.4f,
	          "Trap reveal(3)");

	checkNear(trinkets::DimensionalSundial::enemySpawnMultiplierDaytime(-1),
	          1.0f, "Sundial day(-1)");
	checkNear(trinkets::DimensionalSundial::enemySpawnMultiplierDaytime(0),
	          0.95f, "Sundial day(0)");
	checkNear(trinkets::DimensionalSundial::enemySpawnMultiplierDaytime(3),
	          0.8f, "Sundial day(3)");
	checkNear(trinkets::DimensionalSundial::enemySpawnMultiplierNighttime(-1),
	          1.0f, "Sundial night(-1)");
	checkNear(trinkets::DimensionalSundial::enemySpawnMultiplierNighttime(0),
	          1.25f, "Sundial night(0)");
	checkNear(trinkets::DimensionalSundial::enemySpawnMultiplierNighttime(3),
	          2.0f, "Sundial night(3)");

	checkEq(trinkets::ChaoticCenser::averageTurnsUntilGas(-1), -1,
	        "Censer turns(-1)");
	checkEq(trinkets::ChaoticCenser::averageTurnsUntilGas(0), 300,
	        "Censer turns(0)");
	checkEq(trinkets::ChaoticCenser::averageTurnsUntilGas(1), 150,
	        "Censer turns(1)");
	checkEq(trinkets::ChaoticCenser::averageTurnsUntilGas(2), 100,
	        "Censer turns(2)");
	checkEq(trinkets::ChaoticCenser::averageTurnsUntilGas(3), 75,
	        "Censer turns(3)");
	checkEq(trinkets::ChaoticCenser::averageTurnsUntilGas(4), 60,
	        "Censer turns(4)");

	checkNear(trinkets::ShardOfOblivion::lootChanceMultiplier(-1), 1.0f,
	          "Shard loot(-1) needs no hero");
}

// ---------------------------------------------------------------------------
// 5. trinketLevel() through a real Hero
// ---------------------------------------------------------------------------
void testTrinketLevel() {
	World world;
	checkNear(trinkets::FerretTuft::evasionMultiplier(), 1.0f,
	          "no hero trinket -> level -1");
	const spd::Ref<trinkets::FerretTuft> tuft =
		spd::makeRef<trinkets::FerretTuft>();
	carry(world, tuft);
	checkNear(trinkets::FerretTuft::evasionMultiplier(), 1.125f,
	          "carried at level 0");
	tuft->upgrade();
	checkNear(trinkets::FerretTuft::evasionMultiplier(), 1.25f,
	          "carried at level 1");

	check(!trinkets::MimicTooth::stealthyMimics(),
	      "stealthyMimics is false without the tooth");
	carry(world, spd::makeRef<trinkets::MimicTooth>());
	check(trinkets::MimicTooth::stealthyMimics(),
	      "stealthyMimics is true with the tooth");

	check(!trinkets::VialOfBlood::delayBurstHealing(),
	      "delayBurstHealing is false without the vial");
	carry(world, spd::makeRef<trinkets::VialOfBlood>());
	check(trinkets::VialOfBlood::delayBurstHealing(),
	      "delayBurstHealing is true with the vial");
	checkEq(trinkets::VialOfBlood::bloodVialLevel(), 0,
	        "bloodVialLevel is the carried level");

	check(!trinkets::ShardOfOblivion::passiveIDDisabled(),
	      "passive ID is enabled without the shard");
	carry(world, spd::makeRef<trinkets::ShardOfOblivion>());
	check(trinkets::ShardOfOblivion::passiveIDDisabled(),
	      "passive ID is disabled with the shard");
}

// ---------------------------------------------------------------------------
// 6. Hero-dependent formulas
// ---------------------------------------------------------------------------
void testHeroFormulas() {
	World world;

	// VialOfBlood.maxHealPerTurn caps the heal from the hero's HT.
	world.hero->HT = 20;
	checkEq(trinkets::VialOfBlood::maxHealPerTurn(-1), 20, "Vial max(-1)");
	checkEq(trinkets::VialOfBlood::maxHealPerTurn(0), 7, "Vial max(0)");
	checkEq(trinkets::VialOfBlood::maxHealPerTurn(1), 5, "Vial max(1)");
	checkEq(trinkets::VialOfBlood::maxHealPerTurn(2), 3, "Vial max(2)");
	checkEq(trinkets::VialOfBlood::maxHealPerTurn(3), 2, "Vial max(3)");
	world.hero->HT = 40;
	checkEq(trinkets::VialOfBlood::maxHealPerTurn(0), 10,
	        "Vial max(0) scales with HT");

	// ShardOfOblivion.lootChanceMultiplier counts unidentified equipment.
	checkNear(trinkets::ShardOfOblivion::lootChanceMultiplier(0), 1.0f,
	          "nothing unidentified");
	const spd::Ref<spdn::items::weapon::melee::Dagger> dagger =
		spd::makeRef<spdn::items::weapon::melee::Dagger>();
	world.hero->belongings.weapon_ = dagger;
	checkNear(trinkets::ShardOfOblivion::lootChanceMultiplier(0), 1.2f,
	          "one unidentified weapon, level 0 cap");
	checkNear(trinkets::ShardOfOblivion::lootChanceMultiplier(3), 1.2f,
	          "one unidentified weapon, +20%");
	dagger->levelKnown = true;
	dagger->cursedKnown = true;
	checkNear(trinkets::ShardOfOblivion::lootChanceMultiplier(3), 1.0f,
	          "identified equipment does not count");

	// The two use trackers count as unidentified equipment while active.
	world.hero->belongings.weapon_ = nullptr;
	buffs_ns::Buff::affect<trinkets::ShardOfOblivion::WandUseTracker>(
		world.hero, kWandUseTracker);
	checkNear(trinkets::ShardOfOblivion::lootChanceMultiplier(1), 1.2f,
	          "wand tracker counts");
	buffs_ns::Buff::affect<trinkets::ShardOfOblivion::ThrownUseTracker>(
		world.hero, kThrownUseTracker);
	checkNear(trinkets::ShardOfOblivion::lootChanceMultiplier(1), 1.4f,
	          "the level+1 cap still applies");
	checkNear(trinkets::ShardOfOblivion::lootChanceMultiplier(3), 1.4f,
	          "two trackers, +40%");

	// Tracker durations and display math.
	checkNear(trinkets::ShardOfOblivion::WandUseTracker::DURATION, 50.0f,
	          "wand tracker duration");
	trinkets::ShardOfOblivion::WandUseTracker wand;
	checkEq(wand.icon(), spdn::ui::BuffIndicator::WAND,
	        "wand tracker icon");
	checkNear(wand.iconFadePercent(), 0.98f,
	          "fresh tracker fades (DURATION - visualcooldown)/DURATION");
	trinkets::ShardOfOblivion::ThrownUseTracker thrown;
	checkEq(thrown.icon(), 85, "thrown tracker keeps Java's icon id");

	// The throwable trackers' text is baked.
	checkStr(messages::Messages::get(wand.messageClass(), "name"),
	         "Unidentified Wand Used", "Messages: wand tracker name");
}

// ---------------------------------------------------------------------------
// 7. Seeded feeling decks and bundles
// ---------------------------------------------------------------------------
void testFeelingDecks() {
	{
		World world;
		spdn::Dungeon::seed = 987654321;
		const spd::Ref<trinkets::MossyClump> clump =
			spd::makeRef<trinkets::MossyClump>();
		carry(world, clump);

		int grass = 0;
		int water = 0;
		for (int i = 0; i < 6; ++i) {
			const spdn::levels::Level::Feeling f =
				trinkets::MossyClump::getNextFeeling();
			if (f == spdn::levels::Level::Feeling::GRASS) ++grass;
			if (f == spdn::levels::Level::Feeling::WATER) ++water;
		}
		checkEq(grass, 2, "one cycle has two grass feelings");
		checkEq(water, 4, "one cycle has four water feelings");

		// The deck refills (shuffles increments).
		check(trinkets::MossyClump::getNextFeeling() !=
		          spdn::levels::Level::Feeling::NONE,
		      "the deck refills");

		// Bundle round-trip of the remaining deck + shuffle counter.
		spd::Bundle saved;
		clump->storeInBundle(saved);
		check(saved.contains("feels"), "feels are saved");
		checkEq(saved.getInt("shuffles"), 2, "shuffles counted two refills");
		const std::vector<bool> feels = saved.getBooleanArray("feels");
		checkEq(static_cast<long long>(feels.size()), 5,
		        "five feelings left after the refill draw");

		trinkets::MossyClump restored;
		restored.restoreFromBundle(saved);
		spd::Bundle saved2;
		restored.storeInBundle(saved2);
		const std::vector<bool> feels2 = saved2.getBooleanArray("feels");
		checkEq(static_cast<long long>(feels2.size()),
		        static_cast<long long>(feels.size()),
		        "restored deck size");
		bool same = feels.size() == feels2.size();
		for (size_t i = 0; same && i < feels.size(); ++i) {
			same = feels[i] == feels2[i];
		}
		check(same, "restored deck contents");
	}
	{
		World world;
		spdn::Dungeon::seed = 13579;
		carry(world, spd::makeRef<trinkets::TrapMechanism>());
		int traps = 0;
		int chasm = 0;
		for (int i = 0; i < 6; ++i) {
			const spdn::levels::Level::Feeling f =
				trinkets::TrapMechanism::getNextFeeling();
			if (f == spdn::levels::Level::Feeling::TRAPS) ++traps;
			if (f == spdn::levels::Level::Feeling::CHASM) ++chasm;
		}
		checkEq(traps, 3, "one cycle has three trap feelings");
		checkEq(chasm, 3, "one cycle has three chasm feelings");
	}
	{
		World world;
		check(trinkets::MossyClump::getNextFeeling() ==
		          spdn::levels::Level::Feeling::NONE,
		      "no clump -> NONE");
		check(trinkets::TrapMechanism::getNextFeeling() ==
		          spdn::levels::Level::Feeling::NONE,
		      "no mechanism -> NONE");
	}
}

// ---------------------------------------------------------------------------
// 8. DimensionalSundial's clock seam
// ---------------------------------------------------------------------------
int32_t noonHour() {
	return 12;
}
int32_t nightHour() {
	return 21;
}

void testSundialClock() {
	World world;
	trinkets::DimensionalSundial::sundialWarned = false;
	checkNear(trinkets::DimensionalSundial::spawnMultiplierAtCurrentTime(),
	          1.0f, "no sundial -> 1");
	carry(world, spd::makeRef<trinkets::DimensionalSundial>());

	trinkets::DimensionalSundial::setHourOfDayFn(&noonHour);
	checkNear(trinkets::DimensionalSundial::spawnMultiplierAtCurrentTime(),
	          0.95f, "noon is daytime at level 0");
	check(!trinkets::DimensionalSundial::sundialWarned,
	      "daytime does not warn");

	trinkets::DimensionalSundial::setHourOfDayFn(&nightHour);
	checkNear(trinkets::DimensionalSundial::spawnMultiplierAtCurrentTime(),
	          1.25f, "21:00 is nighttime at level 0");
	check(trinkets::DimensionalSundial::sundialWarned,
	      "nighttime latches the once-only warning");

	trinkets::DimensionalSundial::setHourOfDayFn(nullptr);
	check(trinkets::DimensionalSundial::hourOfDayFn() != nullptr,
	      "nullptr restores the default clock");
}

// ---------------------------------------------------------------------------
// 9. ShardOfOblivion actions/execute
// ---------------------------------------------------------------------------
void testShardActions() {
	World world;
	const spd::Ref<trinkets::ShardOfOblivion> shard =
		spd::makeRef<trinkets::ShardOfOblivion>();

	const spd::ArrayList<spd::String> actions = shard->actions(world.hero.get());
	bool hasIdentify = false;
	bool hasDrop = false;
	for (int i = 0; i < actions.size(); ++i) {
		if (actions.get(i).equals(trinkets::ShardOfOblivion::AC_IDENTIFY)) {
			hasIdentify = true;
		}
		if (actions.get(i).equals("DROP")) hasDrop = true;
	}
	check(hasIdentify, "IDENTIFY is offered");
	check(hasDrop, "Item's DROP is kept");

	// IDENTIFY sets the static current item, then stops at the unported
	// selector.
	shard->execute(world.hero.get(),
	               spd::String(trinkets::ShardOfOblivion::AC_IDENTIFY));
	shard->setCurrent(nullptr);
}

// ---------------------------------------------------------------------------
// 10. ChaoticCenser trackers
// ---------------------------------------------------------------------------
void testCenserTrackers() {
	World world;

	const spd::Ref<trinkets::ChaoticCenser::CenserGasTracker> noTrinket =
		buffs_ns::Buff::affect<trinkets::ChaoticCenser::CenserGasTracker>(
			world.hero, kCenserGasTracker);
	check(noTrinket->act(), "tracker acts");
	const float spent = noTrinket->cooldown();
	check(spent >= 1.0f && spent <= 5.0f,
	      "without a censer it spends NormalIntRange(1, 5)");

	carry(world, spd::makeRef<trinkets::ChaoticCenser>());
	const spd::Ref<trinkets::ChaoticCenser::CenserGasTracker> tracker =
		buffs_ns::Buff::affect<trinkets::ChaoticCenser::CenserGasTracker>(
			world.hero, kCenserGasTracker);
	check(tracker->act(), "levelled tracker acts");
	spd::Bundle saved;
	tracker->storeInBundle(saved);
	check(saved.contains("left"), "the countdown is saved under left");
	const int32_t left = saved.getInt("left");
	check(left >= 246 && left <= 359,
	      "left is IntRange(249,360) minus a 1..3 tick");

	// GasSpewer: fields, save format and the depth-mismatch detach.
	const spd::Ref<trinkets::ChaoticCenser::GasSpewer> spewer =
		buffs_ns::Buff::affect<trinkets::ChaoticCenser::GasSpewer>(
			world.hero, kGasSpewer, 10.0f);
	spewer->set(42, spd::findClass(kRegrowth), 77);
	spd::Bundle gasSaved;
	spewer->storeInBundle(gasSaved);
	checkEq(gasSaved.getInt("cell"), 42, "saved cell");
	checkEq(gasSaved.getInt("gas_quantity"), 77, "saved gas quantity");
	checkEq(gasSaved.getInt("depth"), 0, "saved depth");
	checkEq(gasSaved.getInt("branch"), 0, "saved branch");
	const spd::Class* const gasClass = gasSaved.getClass("gas_type");
	check(gasClass != nullptr, "saved gas type resolves");
	if (gasClass != nullptr) {
		checkStr(spd::String(gasClass->name), kRegrowth, "saved gas type");
	}

	// The saved depth (0) no longer matches, so act() skips the gas drop.
	spdn::Dungeon::depth = 5;
	check(spewer->act(), "spewer acts");
	// Java's detach() removes the buff from the target but leaves the
	// non-owning `target` field set (Buff.java:84-86).
	check(world.hero->buff(kGasSpewer) == nullptr, "spewer detaches");
	spdn::Dungeon::depth = 0;
}

// ---------------------------------------------------------------------------
// 11. TrinketCatalyst and PlaceHolder
// ---------------------------------------------------------------------------
void testCatalyst() {
	trinkets::TrinketCatalyst catalyst;
	check(catalyst.unique, "the catalyst is unique");
	check(catalyst.isIdentified(), "the catalyst is always identified");
	check(!catalyst.isUpgradable(), "the catalyst is not upgradable");
	check(!catalyst.hasRolledTrinkets(), "nothing rolled yet");

	spd::Bundle saved;
	catalyst.storeInBundle(saved);
	check(!saved.contains("rolled_trinkets"),
	      "an empty roll list is not saved");

	trinkets::RatSkull skull;
	std::vector<spd::Bundlable*> rolled{&skull};
	saved.putCollection("rolled_trinkets", rolled);
	catalyst.restoreFromBundle(saved);
	check(catalyst.hasRolledTrinkets(), "a rolled list restores");

	spd::Bundle saved2;
	catalyst.storeInBundle(saved2);
	check(saved2.contains("rolled_trinkets"), "a non-empty list is saved");

	trinkets::Trinket::PlaceHolder holder;
	trinkets::RatSkull trinket;
	items_ns::Item plain;
	check(holder.isSimilar(trinket),
	      "PlaceHolder is similar to any Trinket");
	check(!holder.isSimilar(plain), "PlaceHolder is not similar to a plain Item");
	checkStr(holder.info(), "", "PlaceHolder has no info");
	checkStr(holder.statsDesc(), "", "PlaceHolder has no stats desc");
}

// ---------------------------------------------------------------------------
// 12. Bundle round trips through the registry
// ---------------------------------------------------------------------------
void testBundles() {
	trinkets::RatSkull skull;
	skull.cursedKnown = true;
	skull.upgrade();
	const spd::Ref<trinkets::RatSkull> restored =
		restoreThroughRegistry(skull);
	check(restored != nullptr, "RatSkull restores through the registry");
	if (restored != nullptr) {
		checkEq(restored->level(), 1, "restored level");
		check(restored->levelKnown && restored->cursedKnown,
		      "restored trinket is identified");
	}

	trinkets::Trinket::PlaceHolder holder;
	const spd::Ref<trinkets::Trinket::PlaceHolder> restoredHolder =
		restoreThroughRegistry(holder);
	check(restoredHolder != nullptr, "PlaceHolder restores");

	trinkets::TrinketCatalyst catalyst;
	const spd::Ref<trinkets::TrinketCatalyst> restoredCatalyst =
		restoreThroughRegistry(catalyst);
	check(restoredCatalyst != nullptr, "TrinketCatalyst restores");
	if (restoredCatalyst != nullptr) {
		check(restoredCatalyst->isIdentified(),
		      "restored catalyst is identified");
	}

	// A tracker's mnemonicExtended is the Buff key.
	const spd::Ref<trinkets::ShardOfOblivion::WandUseTracker> tracker =
		spd::makeRef<trinkets::ShardOfOblivion::WandUseTracker>();
	tracker->mnemonicExtended = true;
	const spd::Ref<trinkets::ShardOfOblivion::WandUseTracker> restoredTracker =
		restoreThroughRegistry(*tracker);
	check(restoredTracker != nullptr, "WandUseTracker restores");
	if (restoredTracker != nullptr) {
		check(restoredTracker->mnemonicExtended,
		      "restored mnemonicExtended");
	}

	// MossyClump through the registry keeps its deck.
	{
		World world;
		spdn::Dungeon::seed = 42;
		const spd::Ref<trinkets::MossyClump> clump =
			spd::makeRef<trinkets::MossyClump>();
		carry(world, clump);
		trinkets::MossyClump::getNextFeeling();
		const spd::Ref<trinkets::MossyClump> restoredClump =
			restoreThroughRegistry(*clump);
		check(restoredClump != nullptr, "MossyClump restores");
		if (restoredClump != nullptr) {
			spd::Bundle again;
			restoredClump->storeInBundle(again);
			checkEq(static_cast<long long>(
				        again.getBooleanArray("feels").size()),
			        5, "the restored deck has five left");
			checkEq(again.getInt("shuffles"), 1, "the shuffle counter");
		}
	}
}

// ---------------------------------------------------------------------------
// 13. Stats descriptions over the baked messages
// ---------------------------------------------------------------------------
void testStatsDesc() {
	trinkets::RatSkull skull;
	skull.cursedKnown = true;
	check(skull.statsDesc().contains("_2x_"),
	      "RatSkull level 0 announces its 2x multiplier");

	trinkets::FerretTuft ferret;
	ferret.cursedKnown = true;
	check(ferret.statsDesc().contains("12.5"),
	      "FerretTuft level 0 shows +12.5% evasion");

	trinkets::ChaoticCenser censer;
	censer.cursedKnown = true;
	check(censer.statsDesc().contains("300"),
	      "ChaoticCenser level 0 shows 300 turns");

	trinkets::VialOfBlood vial;
	vial.cursedKnown = true;
	check(vial.statsDesc().contains("12.5"),
	      "VialOfBlood level 0 shows +12.5% healing");
}

}  // namespace

int main() {
	testIdentity();
	testBase();
	testEnergyCost();
	testFormulas();
	testTrinketLevel();
	testHeroFormulas();
	testFeelingDecks();
	testSundialClock();
	testShardActions();
	testCenserTrackers();
	testCatalyst();
	testBundles();
	testStatsDesc();

	if (g_failures == 0) {
		std::printf("test_wave32_trinkets: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave32_trinkets: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
