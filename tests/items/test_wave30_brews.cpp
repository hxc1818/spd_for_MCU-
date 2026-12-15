// Unit tests for the Wave 30A brews family:
//   Brew (abstract base), AquaBrew, BlizzardBrew, CausticBrew, InfernalBrew,
//   ShockingBrew, UnstableBrew
// (src/game/.../items/potions/brews/*.{h,cpp}).
//
// WHAT THIS PINS:
//   * identity/data for every concrete brew: javaClassName()'s JVM binary name,
//     the isInstanceOf chain Brew -> Potion -> Item, the Messages chain (the
//     class's own "name" text, and Brew's "discover_hint" reached through the
//     superclass link), stackable, not upgradable, the action list and the
//     default action, and the price/energy formulas (Brew 60/12, AquaBrew's
//     OUT_QUANTITY scaling, UnstableBrew's 40/8);
//   * Brew's base behaviour through a local concrete probe: DRINK is removed
//     from actions(), THROW is the default action, isKnown() is always true,
//     and value/energy are 60/12 per quantity;
//   * the Java instance initializers: AquaBrew's talentChance = 1/8 (through a
//     local accessor subclass) and the AquaBrew price rounding;
//   * the representable shatter() effects on a seeded Level (interior cells
//     only): Blizzard and Inferno seed 120 per open neighbour with the centre
//     folding in 120 per solid neighbour, Shocking's distance-3 Electricity
//     flood, Caustic's Ooze on a scheduled char, Aqua's GeyserTrap water flood
//     (with and without a curUser), and Unstable's random harmful/levitation
//     potion (seeded Random; whichever potion is rolled, its shatter seeds one
//     of the five representable blobs at the cell);
//   * a direct Bundle round trip for every concrete brew (Item's exact key set
//     and order; NOT the class registry, which still maps these names to
//     unportedClass() stubs that this batch may not edit).
//
// NOT PINNED HERE: UnstableBrew's private potionChances table is only
// exercised through shatter(); Potion's non-virtual isKnown() means
// Potion::name()/isIdentified() do not see Brew's always-known shadow
// (documented in Brew.h, the ExoticPotion precedent).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <type_traits>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/AquaBrew.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/BlizzardBrew.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/Brew.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/CausticBrew.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/InfernalBrew.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/ShockingBrew.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/UnstableBrew.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace blobs = actors::blobs;
namespace potions = spdn::items::potions;
namespace brews = potions::brews;

const char* const kItem = "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kPotion =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kBrew =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.Brew";
const char* const kAquaBrew =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.AquaBrew";
const char* const kBlizzardBrew =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.BlizzardBrew";
const char* const kCausticBrew =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.CausticBrew";
const char* const kInfernalBrew =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.InfernalBrew";
const char* const kShockingBrew =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.ShockingBrew";
const char* const kUnstableBrew =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.UnstableBrew";

const char* const kBlizzard =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blizzard";
const char* const kInferno =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Inferno";
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kFreezing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kParalyticGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ParalyticGas";
const char* const kConfusionGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ConfusionGas";

const char* const kDiscoverHint = "You can craft this item via alchemy.";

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

void checkStr(const spd::String& got, const char* want, const char* what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: a w x h open floor. Same shape as the other
// suites' fixtures (duplicated because check_includes forbids `../` includes).
class Wave30TestLevel final : public spdn::levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave30TestLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) {
			tile = spdn::levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

constexpr int32_t kWidth = 13;
constexpr int32_t kHeight = 9;
// Interior cells (never row/col 0: the border is impassable).
constexpr int32_t kCell = 5 + 4 * kWidth;
constexpr int32_t kCell2 = 8 + 5 * kWidth;
// Far from kCell: outside ShockingBrew's distance-3 flood and GeyserTrap's
// neighbour scan.
constexpr int32_t kFarCell = 2 + 2 * kWidth;

spd::Ref<Wave30TestLevel> g_level;
spd::Ref<actors::hero::Hero> g_hero;

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::challenges = 0;
	g_level = nullptr;
	g_hero = nullptr;
}

void openLevel() {
	resetWorld();
	g_level = spd::makeRef<Wave30TestLevel>();
	g_level->open(kWidth, kHeight);
	spdn::Dungeon::level = g_level;
}

actors::Char* heroProvider() {
	return g_hero.get();
}

spd::Ref<actors::hero::Hero> makeHero(int32_t pos) {
	g_hero = spd::makeRef<actors::hero::Hero>();
	g_hero->pos = pos;
	// Dungeon::hero stays null (Item::identify()'s unported hero branch), the
	// standalone provider still answers Dungeon::heroChar() for the buffs.
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	return g_hero;
}

// Interior cells only, exactly like the game's placement.
void checkBlob(int32_t cell, const char* blobName, int32_t want,
               const char* what) {
	const spd::Class* const type = spd::findClass(blobName);
	check(type != nullptr, "blob class resolves");
	if (type == nullptr) return;
	checkEq(blobs::Blob::volumeAt(cell, type), want, what);
}

// ---------------------------------------------------------------------------
// Local accessors (protected members the tests need)
// ---------------------------------------------------------------------------

// Brew is abstract; this probe is the smallest concrete subclass. It does not
// override the identity seams, so javaClassName()/isInstanceOf() are Brew's.
const char* const kProbe = "com.spdtest.items.brews.BrewProbe";

class BrewProbe : public brews::Brew {
public:
	const char* javaClassName() const override { return kProbe; }
	void shatter(int32_t cell) override { (void)cell; }
};

class AquaBrewAccess : public brews::AquaBrew {
public:
	float talentChanceValue() const { return talentChance; }
	static void setCurUser(actors::hero::Hero* hero) { curUser = hero; }
};

class UnstableBrewAccess : public brews::UnstableBrew {
public:
	static void clearCurItem() { curItem = nullptr; }
};

static_assert(std::is_abstract<brews::Brew>::value,
              "Brew.java is abstract and so is the port");

// ---------------------------------------------------------------------------
// Identity, Messages and prices
// ---------------------------------------------------------------------------

struct BrewCase {
	const char* name;
	spd::Ref<brews::Brew> (*make)();
	const char* messageName;
	int actionCount;
	const char* defaultAction;
	int value;
	int energy;
};

const BrewCase kBrews[] = {
	{kAquaBrew,
	 []() -> spd::Ref<brews::Brew> { return spd::makeRef<brews::AquaBrew>(); },
	 "aqua brew", 2, "THROW", 7, 1},
	{kBlizzardBrew,
	 []() -> spd::Ref<brews::Brew> {
		 return spd::makeRef<brews::BlizzardBrew>();
	 },
	 "blizzard brew", 2, "THROW", 60, 12},
	{kCausticBrew,
	 []() -> spd::Ref<brews::Brew> {
		 return spd::makeRef<brews::CausticBrew>();
	 },
	 "caustic brew", 2, "THROW", 60, 12},
	{kInfernalBrew,
	 []() -> spd::Ref<brews::Brew> {
		 return spd::makeRef<brews::InfernalBrew>();
	 },
	 "infernal brew", 2, "THROW", 60, 12},
	{kShockingBrew,
	 []() -> spd::Ref<brews::Brew> {
		 return spd::makeRef<brews::ShockingBrew>();
	 },
	 "shocking brew", 2, "THROW", 60, 12},
	{kUnstableBrew,
	 []() -> spd::Ref<brews::Brew> {
		 return spd::makeRef<brews::UnstableBrew>();
	 },
	 "unstable brew", 3, "CHOOSE", 40, 8},
};

void testIdentityAndPrices() {
	for (const BrewCase& c : kBrews) {
		const spd::Ref<brews::Brew> b = c.make();

		checkStr(spd::String(b->javaClassName()), c.name, c.name);
		check(b->isInstanceOf(c.name), "isInstanceOf itself");
		check(b->isInstanceOf(kBrew), "isInstanceOf(Brew)");
		check(b->isInstanceOf(kPotion), "isInstanceOf(Potion)");
		check(b->isInstanceOf(kItem), "isInstanceOf(Item)");

		check(b->messageClass() != nullptr, "messageClass non-null");
		if (b->messageClass() != nullptr) {
			check(std::strcmp(b->messageClass()->name, c.name) == 0,
			      "messageClass name");
			checkStr(spdn::messages::Messages::get(b->messageClass(), "name"),
			         c.messageName, "Messages: the brew's name");
			checkStr(
				spdn::messages::Messages::get(b->messageClass(),
				                              "discover_hint"),
				kDiscoverHint, "Messages: Brew.discover_hint via the chain");
		}

		check(b->stackable, "stackable (Potion)");
		check(!b->bones, "bones stays false");
		check(!b->unique, "not unique");
		check(!b->isUpgradable(), "not upgradable (Potion)");
		check(b->isKnown(), "Brew is always known");

		const spd::ArrayList<spd::String> actions = b->actions(nullptr);
		checkEq(actions.size(), c.actionCount, "action count");
		if (actions.size() >= 2) {
			checkStr(actions.get(0), "DROP", "action 0 is DROP");
			checkStr(actions.get(1), "THROW", "action 1 is THROW");
		}
		if (c.actionCount == 3 && actions.size() == 3) {
			checkStr(actions.get(2), "DRINK", "Unstable adds DRINK back");
		}
		checkStr(b->defaultAction(), c.defaultAction, "default action");

		checkEq(b->value(), c.value, "value at quantity 1");
		checkEq(b->energyVal(), c.energy, "energy at quantity 1");
	}
}

void testBrewBase() {
	BrewProbe probe;

	check(probe.isKnown(), "Brew::isKnown is always true");

	const spd::ArrayList<spd::String> actions = probe.actions(nullptr);
	checkEq(actions.size(), 2, "Brew removes DRINK");
	if (actions.size() == 2) {
		checkStr(actions.get(0), "DROP", "base action 0");
		checkStr(actions.get(1), "THROW", "base action 1");
	}
	checkStr(probe.defaultAction(), "THROW", "Brew defaults to THROW");
	checkEq(probe.value(), 60, "Brew value is 60 per quantity");
	checkEq(probe.energyVal(), 12, "Brew energy is 12 per quantity");
	probe.quantity(3);
	checkEq(probe.value(), 180, "Brew value scales with quantity");
	checkEq(probe.energyVal(), 36, "Brew energy scales with quantity");

	// The MessageClass chain Brew -> Potion -> Item -> Object.
	const spdn::messages::MessageClass* chain = brews::Brew::staticMessageClass();
	check(chain != nullptr, "Brew chain non-null");
	if (chain != nullptr) {
		check(std::strcmp(chain->name, kBrew) == 0, "chain: Brew");
		chain = chain->superclass;
	}
	check(chain != nullptr, "chain: has a superclass");
	if (chain != nullptr) {
		check(std::strcmp(chain->name, kPotion) == 0, "chain: Potion");
		chain = chain->superclass;
	}
	if (chain != nullptr) {
		check(std::strcmp(chain->name, kItem) == 0, "chain: Item");
		chain = chain->superclass;
	}
	if (chain != nullptr) {
		check(std::strcmp(chain->name, "java.lang.Object") == 0,
		      "chain: Object");
		check(chain->superclass == nullptr, "chain: Object has no superclass");
	}

	check(probe.isInstanceOf(kBrew), "probe is a Brew");
	check(probe.isInstanceOf(kPotion), "probe is a Potion");
	check(probe.isInstanceOf(kItem), "probe is an Item");
}

// AquaBrew's initializer and its OUT_QUANTITY price scaling.
void testAquaInitializerAndPrices() {
	AquaBrewAccess a;
	check(a.talentChanceValue() > 0.1249f &&
	          a.talentChanceValue() < 0.1251f,
	      "talentChance is 1/8 (Recipe.OUT_QUANTITY)");

	a.quantity(1);
	checkEq(a.value(), 7, "value: (int)(60 * 1/8)");
	checkEq(a.energyVal(), 1, "energy: (int)(12 * 1/8)");
	a.quantity(8);
	checkEq(a.value(), 60, "value: 8/8 is the Brew base 60");
	checkEq(a.energyVal(), 12, "energy: 8/8 is the Brew base 12");
	a.quantity(4);
	checkEq(a.value(), 30, "value: (int)(60 * 4/8)");
	checkEq(a.energyVal(), 6, "energy: (int)(12 * 4/8)");
}

// ---------------------------------------------------------------------------
// shatter(): the headless blob/water/ooze effects
// ---------------------------------------------------------------------------

void testGasBrews() {
	// All eight neighbours open: 120 everywhere, centre stays 120.
	{
		openLevel();
		brews::BlizzardBrew b;
		b.shatter(kCell);
		checkBlob(kCell, kBlizzard, 120, "blizzard centre is 120");
		checkBlob(kCell + 1, kBlizzard, 120, "blizzard neighbour is 120");
	}
	// A solid neighbour folds its 120 into the centre (and gets no blob).
	{
		openLevel();
		spdn::levels::Level::set(kCell + 1, spdn::levels::Terrain::WALL);
		g_level->buildFlagMaps();
		brews::BlizzardBrew b;
		b.shatter(kCell);
		checkBlob(kCell, kBlizzard, 240, "blizzard centre folds the wall");
		checkBlob(kCell + 1, kBlizzard, 0, "blizzard seeds no wall cell");
	}
	{
		openLevel();
		brews::InfernalBrew b;
		b.shatter(kCell);
		checkBlob(kCell, kInferno, 120, "inferno centre is 120");
		checkBlob(kCell + 1, kInferno, 120, "inferno neighbour is 120");
	}
	{
		openLevel();
		spdn::levels::Level::set(kCell + 1, spdn::levels::Terrain::WALL);
		g_level->buildFlagMaps();
		brews::InfernalBrew b;
		b.shatter(kCell);
		checkBlob(kCell, kInferno, 240, "inferno centre folds the wall");
		checkBlob(kCell + 1, kInferno, 0, "inferno seeds no wall cell");
	}
	resetWorld();
}

void testShockingBrew() {
	openLevel();
	brews::ShockingBrew b;
	b.shatter(kCell);
	checkBlob(kCell, kElectricity, 20, "electricity at the centre");
	checkBlob(kCell + 1, kElectricity, 20, "electricity at distance 1");
	checkBlob(kCell + 3, kElectricity, 20, "electricity at distance 3");
	checkBlob(kCell + 4, kElectricity, 0, "no electricity past distance 3");
	resetWorld();
}

void testCausticBrew() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero(kCell + 1);
	// Actor.findChar() scans the scheduler, so the hero must be scheduled.
	actors::Actor::add(hero);
	// Keep Ooze.cpp (and its registration) in the link.
	const spd::Ref<buffs::Ooze> oozeAnchor = spd::makeRef<buffs::Ooze>();
	(void)oozeAnchor;

	brews::CausticBrew b;
	b.shatter(kCell);

	const spd::Ref<buffs::Buff> ooze = hero->buff(kOoze);
	check(ooze != nullptr, "caustic brew applies Ooze to a reachable char");
	if (ooze != nullptr) {
		checkStr(ooze->iconTextDisplay(), "20",
		         "Ooze is set to Ooze.DURATION (20 turns)");
	}
	resetWorld();
}

void testAquaBrew() {
	// No curUser: the geyser floods the centre and its neighbours.
	{
		openLevel();
		spd::game::com::watabou::utils::Random::pushGenerator(12345);
		brews::AquaBrew a;
		a.shatter(kCell);
		spd::game::com::watabou::utils::Random::popGenerator();
		check(g_level->water[static_cast<size_t>(kCell)] != 0,
		      "aqua brew floods the centre");
		check(g_level->water[static_cast<size_t>(kCell + 1)] != 0,
		      "aqua brew floods a neighbour");
	}
	// With a curUser elsewhere the Ballistica aim branch runs (the geyser is
	// far from the user, so no knock-back touches it).
	{
		openLevel();
		const spd::Ref<actors::hero::Hero> hero = makeHero(kFarCell);
		AquaBrewAccess::setCurUser(hero.get());
		spd::game::com::watabou::utils::Random::pushGenerator(6789);
		brews::AquaBrew a;
		a.shatter(kCell2);
		spd::game::com::watabou::utils::Random::popGenerator();
		AquaBrewAccess::setCurUser(nullptr);
		check(g_level->water[static_cast<size_t>(kCell2)] != 0,
		      "aqua brew floods the centre with a curUser");
	}
	resetWorld();
}

void testUnstableBrewShatter() {
	openLevel();
	spd::game::com::watabou::utils::Random::pushGenerator(0x5EED1234LL);
	brews::UnstableBrew b;
	b.shatter(kCell);
	spd::game::com::watabou::utils::Random::popGenerator();
	UnstableBrewAccess::clearCurItem();

	// The reroll loop only lets must-throw potions and levitation through;
	// every one of those seeds exactly one of these blobs at the cell.
	bool seeded = false;
	for (const char* const blobName :
	     {kFreezing, kFire, kToxicGas, kParalyticGas, kConfusionGas}) {
		const spd::Class* const type = spd::findClass(blobName);
		check(type != nullptr, "unstable's potion blob class resolves");
		if (type != nullptr && blobs::Blob::volumeAt(kCell, type) > 0) {
			seeded = true;
		}
	}
	check(seeded,
	      "UnstableBrew::shatter seeds a harmful/levitation potion's blob");
	resetWorld();
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------

void testBundleRoundTrips() {
	const std::vector<std::string> want = {
		"quantity", "level", "levelKnown", "cursed", "cursedKnown",
		"kept_lost"};

	for (const BrewCase& c : kBrews) {
		const spd::Ref<brews::Brew> b = c.make();
		b->quantity(2);
		b->level(1);
		b->levelKnown = true;
		b->cursed = true;
		b->cursedKnown = true;

		spd::Bundle bundle;
		b->storeInBundle(bundle);
		check(bundle.getKeys() == want, "save keys and order are Item's");

		// Direct restore (the class registry still holds unportedClass()
		// stubs for these names, so it is deliberately not used).
		const spd::Ref<brews::Brew> restored = c.make();
		restored->restoreFromBundle(bundle);
		checkStr(spd::String(restored->javaClassName()), c.name,
		         "restored class");
		checkEq(restored->quantity(), 2, "restored quantity");
		checkEq(restored->level(), 1, "restored level");
		check(restored->levelKnown, "restored levelKnown");
		check(restored->cursed, "restored cursed");
		check(restored->cursedKnown, "restored cursedKnown");
	}
}

}  // namespace

int main() {
	testIdentityAndPrices();
	testBrewBase();
	testAquaInitializerAndPrices();
	testGasBrews();
	testShockingBrew();
	testCausticBrew();
	testAquaBrew();
	testUnstableBrewShatter();
	testBundleRoundTrips();

	resetWorld();

	if (g_failures == 0) {
		std::printf("test_wave30_brews: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave30_brews: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
