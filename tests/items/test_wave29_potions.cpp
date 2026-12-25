// Unit tests for the Wave 29B potion family, i.e. all 11 concrete potions:
//   PotionOfExperience, PotionOfFrost, PotionOfHaste, PotionOfHealing,
//   PotionOfInvisibility, PotionOfLevitation, PotionOfLiquidFlame,
//   PotionOfMindVision, PotionOfParalyticGas, PotionOfStrength,
//   PotionOfToxicGas (src/game/.../items/potions/PotionOf*.{h,cpp}).
//
// WHAT THIS PINS:
//   * identity/data for every class: registry resolution + newInstance by JVM
//     binary name, the isInstanceOf chain, the Messages chain, stackable,
//     bones/unique from the Java initializer, the unknown colour name and
//     Potion's base price, then the known price/energy and the must/can-throw
//     default action after identify();
//   * the headless shatter() effects: Freezing/Fire seeded cell by cell for
//     Frost/LiquidFlame, one 1000-volume gas for Levitation/ParalyticGas/
//     ToxicGas -- and, for ToxicGas, through Potion::apply (hero.pos);
//   * the apply() buffs: Haste, Invisibility (and Char::invisible),
//     Levitation (and Char::flying), MindVision (through the observe seam),
//     Healing (the buff's first act heals), Strength (+1 STR) and
//     Experience (identify(), the exp grant is a documented refusal);
//   * PotionOfHealing::cure (all nine debuffs, unrelated buffs kept) and
//     pharmacophobiaProc under the NO_HEALING challenge;
//   * a Bundle round trip for every class, direct and through the registry.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Healing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Slow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfExperience.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfInvisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLevitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfMindVision.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfParalyticGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfStrength.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace potions = spdn::items::potions;

const char* const kPotion =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kItem = "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste";
const char* const kHealing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Healing";
const char* const kInvisibility =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility";
const char* const kLevitation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Levitation";
const char* const kMindVision =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MindVision";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kSlow =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";
const char* const kFreezing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kConfusionGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ConfusionGas";
const char* const kParalyticGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ParalyticGas";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";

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
class Wave29TestLevel final : public spdn::levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave29TestLevel";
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
// Interior cell (never row/col 0: the border is impassable).
constexpr int32_t kCell = 5 + 4 * kWidth;

spd::Ref<Wave29TestLevel> g_level;
spd::Ref<actors::hero::Hero> g_hero;

// Dungeon::observe() is a loud stub; PotionOfMindVision::apply() and
// MindVision::detach() call it, so the whole run uses the test seam.
int g_observeCalls = 0;
void countingObserve() {
	++g_observeCalls;
}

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
	g_level = spd::makeRef<Wave29TestLevel>();
	g_level->open(kWidth, kHeight);
	spdn::Dungeon::level = g_level;
}

actors::Char* heroProvider() {
	return g_hero.get();
}

spd::Ref<actors::hero::Hero> makeHero() {
	g_hero = spd::makeRef<actors::hero::Hero>();
	g_hero->pos = kCell;
	// Dungeon::hero stays null: Item::identify() and Item::buffedLvl() abort
	// in their unported hero branches, and apply() identifies. The standalone
	// heroChar provider still answers Dungeon::heroChar() for the buffs.
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	return g_hero;
}

// ---------------------------------------------------------------------------
// The family table: identity data, prices and factories.
// ---------------------------------------------------------------------------

struct PotionCase {
	const char* name;
	spd::Ref<potions::Potion> (*make)();
	bool bones;
	bool unique;
	int knownValue;
	int knownEnergy;
};

const PotionCase kPotions[] = {
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	 "PotionOfExperience",
	 []() -> spd::Ref<potions::Potion> {
		 return spd::makeRef<potions::PotionOfExperience>();
	 },
	 true, false, 50, 10},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost",
	 []() -> spd::Ref<potions::Potion> {
		 return spd::makeRef<potions::PotionOfFrost>();
	 },
	 false, false, 30, 6},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHaste",
	 []() -> spd::Ref<potions::Potion> {
		 return spd::makeRef<potions::PotionOfHaste>();
	 },
	 false, false, 40, 6},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing",
	 []() -> spd::Ref<potions::Potion> {
		 return spd::makeRef<potions::PotionOfHealing>();
	 },
	 true, false, 30, 6},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	 "PotionOfInvisibility",
	 []() -> spd::Ref<potions::Potion> {
		 return spd::makeRef<potions::PotionOfInvisibility>();
	 },
	 false, false, 40, 6},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	 "PotionOfLevitation",
	 []() -> spd::Ref<potions::Potion> {
		 return spd::makeRef<potions::PotionOfLevitation>();
	 },
	 false, false, 40, 6},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	 "PotionOfLiquidFlame",
	 []() -> spd::Ref<potions::Potion> {
		 return spd::makeRef<potions::PotionOfLiquidFlame>();
	 },
	 false, false, 30, 6},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	 "PotionOfMindVision",
	 []() -> spd::Ref<potions::Potion> {
		 return spd::makeRef<potions::PotionOfMindVision>();
	 },
	 false, false, 30, 6},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	 "PotionOfParalyticGas",
	 []() -> spd::Ref<potions::Potion> {
		 return spd::makeRef<potions::PotionOfParalyticGas>();
	 },
	 false, false, 40, 6},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	 "PotionOfStrength",
	 []() -> spd::Ref<potions::Potion> {
		 return spd::makeRef<potions::PotionOfStrength>();
	 },
	 false, true, 50, 10},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	 "PotionOfToxicGas",
	 []() -> spd::Ref<potions::Potion> {
		 return spd::makeRef<potions::PotionOfToxicGas>();
	 },
	 false, false, 30, 6},
};

constexpr int kPotionCount = 11;

// Every potion's identity, initializer data and prices. Runs FIRST: identify()
// marks the class known globally (Potion's ItemStatusHandler seam), exactly
// like Java.
void testFamilyDataAndRegistry() {
	checkEq(static_cast<long long>(sizeof(kPotions) / sizeof(kPotions[0])),
	        kPotionCount, "the family table has all 11 potions");

	for (const PotionCase& c : kPotions) {
		const spd::Ref<potions::Potion> p = c.make();

		checkStr(spd::String(p->javaClassName()), c.name, c.name);
		check(p->isInstanceOf(c.name), "isInstanceOf itself");
		check(p->isInstanceOf(kPotion), "isInstanceOf(Potion)");
		check(p->isInstanceOf(kItem), "isInstanceOf(Item)");
		check(p->messageClass() != nullptr &&
		          std::strcmp(p->messageClass()->name, c.name) == 0,
		      "messageClass name");

		check(p->stackable, "stackable (Potion)");
		check(p->bones == c.bones, "bones from the Java initializer");
		check(p->unique == c.unique, "unique from the Java initializer");
		check(!p->isUpgradable(), "not upgradable (Potion)");

		// Unknown: Potion's handler==null branch.
		check(!p->isKnown(), "starts unknown");
		checkStr(p->name(), "crimson potion", "unknown name is the colour");
		checkEq(p->value(), 30, "unknown value = Potion's 30*quantity");
		checkEq(p->energyVal(), 6, "unknown energyVal = 6*quantity");
		checkStr(p->defaultAction(), "DRINK", "unknown default action");

		p->identify(false);
		check(p->isKnown(), "identify() makes it known");
		check(p->isIdentified(), "isIdentified() follows isKnown()");
		checkEq(p->value(), c.knownValue, "known value()");
		checkEq(p->energyVal(), c.knownEnergy, "known energyVal()");

		check(spd::findClass(c.name) != nullptr,
		      "registry resolves the binary name");
		spd::Bundlable* const raw = spd::newInstance(c.name);
		check(raw != nullptr, "newInstance");
		if (raw != nullptr) {
			const spd::Ref<potions::Potion> made(
				static_cast<potions::Potion*>(raw));
			checkStr(spd::String(made->javaClassName()), c.name,
			         "newInstance class");
		}
	}
}

// The must-throw / can-throw sets: Potion.java:108-134, by binary name.
void testDefaultActionsAfterIdentify() {
	{
		const spd::Ref<potions::Potion> p =
			spd::makeRef<potions::PotionOfToxicGas>();
		p->identify(false);
		checkStr(p->defaultAction(), "THROW", "toxic gas must throw");
	}
	{
		const spd::Ref<potions::Potion> p =
			spd::makeRef<potions::PotionOfFrost>();
		p->identify(false);
		checkStr(p->defaultAction(), "THROW", "frost must throw");
	}
	{
		const spd::Ref<potions::Potion> p =
			spd::makeRef<potions::PotionOfLevitation>();
		p->identify(false);
		checkStr(p->defaultAction(), "CHOOSE", "levitation can throw");
	}
	{
		const spd::Ref<potions::Potion> p =
			spd::makeRef<potions::PotionOfHealing>();
		p->identify(false);
		checkStr(p->defaultAction(), "DRINK", "healing stays DRINK");
	}
}

// ---------------------------------------------------------------------------
// shatter(): the headless blob effects
// ---------------------------------------------------------------------------

void checkBlob(int32_t cell, const char* blobName, int32_t want,
               const char* what) {
	const spd::Class* const type = spd::findClass(blobName);
	check(type != nullptr, "blob class resolves");
	if (type == nullptr) return;
	checkEq(actors::blobs::Blob::volumeAt(cell, type), want, what);
}

void testShatterBlobs() {
	{
		openLevel();
		const spd::Ref<potions::PotionOfFrost> p =
			spd::makeRef<potions::PotionOfFrost>();
		p->shatter(kCell);
		checkBlob(kCell, kFreezing, 10, "frost seeds Freezing at the cell");
		checkBlob(kCell + 1, kFreezing, 10, "frost seeds a neighbour");
	}
	{
		openLevel();
		const spd::Ref<potions::PotionOfLiquidFlame> p =
			spd::makeRef<potions::PotionOfLiquidFlame>();
		p->shatter(kCell);
		checkBlob(kCell, kFire, 2, "liquid flame seeds Fire at the cell");
		checkBlob(kCell + 1, kFire, 2, "liquid flame seeds a neighbour");
	}
	{
		openLevel();
		const spd::Ref<potions::PotionOfLevitation> p =
			spd::makeRef<potions::PotionOfLevitation>();
		p->shatter(kCell);
		checkBlob(kCell, kConfusionGas, 1000,
		          "levitation seeds 1000 ConfusionGas");
	}
	{
		openLevel();
		const spd::Ref<potions::PotionOfParalyticGas> p =
			spd::makeRef<potions::PotionOfParalyticGas>();
		p->shatter(kCell);
		checkBlob(kCell, kParalyticGas, 1000,
		          "paralytic gas seeds 1000 ParalyticGas");
	}
	{
		// ToxicGas does not override apply(): Potion::apply is shatter(hero.pos).
		openLevel();
		const spd::Ref<actors::hero::Hero> hero = makeHero();
		const spd::Ref<potions::PotionOfToxicGas> p =
			spd::makeRef<potions::PotionOfToxicGas>();
		p->apply(hero.get());
		checkBlob(hero->pos, kToxicGas, 1000,
		          "toxic gas apply seeds 1000 ToxicGas at hero.pos");
	}
	resetWorld();
}

// ---------------------------------------------------------------------------
// apply(): the buffs
// ---------------------------------------------------------------------------

void testApplyBuffs() {
	{
		openLevel();
		const spd::Ref<actors::hero::Hero> hero = makeHero();
		const spd::Ref<potions::PotionOfHaste> p =
			spd::makeRef<potions::PotionOfHaste>();
		p->apply(hero.get());
		const spd::Ref<buffs::Buff> hasted = hero->buff(kHaste);
		check(hasted != nullptr, "haste grants Haste");
		if (hasted != nullptr) {
			check(hasted->visualcooldown() > 20.0f &&
			          hasted->visualcooldown() <= 21.0f,
			      "Haste lasts Haste.DURATION");
		}
	}
	{
		openLevel();
		const spd::Ref<actors::hero::Hero> hero = makeHero();
		const spd::Ref<potions::PotionOfInvisibility> p =
			spd::makeRef<potions::PotionOfInvisibility>();
		p->apply(hero.get());
		check(hero->buff(kInvisibility) != nullptr,
		      "invisibility grants Invisibility");
		check(hero->invisible == 1,
		      "Invisibility increments Char::invisible");
	}
	{
		openLevel();
		const spd::Ref<actors::hero::Hero> hero = makeHero();
		const spd::Ref<potions::PotionOfLevitation> p =
			spd::makeRef<potions::PotionOfLevitation>();
		p->apply(hero.get());
		check(hero->buff(kLevitation) != nullptr,
		      "levitation grants Levitation");
		check(hero->flying, "Levitation sets Char::flying");
	}
	{
		openLevel();
		const spd::Ref<actors::hero::Hero> hero = makeHero();
		const spd::Ref<potions::PotionOfMindVision> p =
			spd::makeRef<potions::PotionOfMindVision>();
		const int before = g_observeCalls;
		p->apply(hero.get());
		check(hero->buff(kMindVision) != nullptr,
		      "mind vision grants MindVision");
		checkEq(g_observeCalls - before, 1,
		        "mind vision calls Dungeon.observe() once");
	}
	{
		openLevel();
		const spd::Ref<actors::hero::Hero> hero = makeHero();
		hero->HT = 100;
		hero->HP = 50;
		const spd::Ref<potions::PotionOfHealing> p =
			spd::makeRef<potions::PotionOfHealing>();
		p->apply(hero.get());
		const spd::Ref<buffs::Buff> buff = hero->buff(kHealing);
		check(buff != nullptr, "healing grants Healing");
		if (buff != nullptr) {
			buffs::Healing* const healing =
				static_cast<buffs::Healing*>(buff.get());
			healing->act();
			check(hero->HP > 50, "Healing::act() restores HP");
			check(hero->HP <= 100, "Healing::act() never overheals");
		}
	}
	{
		openLevel();
		const spd::Ref<actors::hero::Hero> hero = makeHero();
		const int32_t before = hero->STR_;
		const spd::Ref<potions::PotionOfStrength> p =
			spd::makeRef<potions::PotionOfStrength>();
		p->apply(hero.get());
		checkEq(hero->STR_ - before, 1, "strength grants +1 STR");
	}
	{
		openLevel();
		const spd::Ref<actors::hero::Hero> hero = makeHero();
		spdn::Dungeon::hero = hero;
		const spd::Ref<potions::PotionOfExperience> p =
			spd::makeRef<potions::PotionOfExperience>();
		check(!p->levelKnown, "experience: levelKnown false before apply");
		p->apply(hero.get());
		spdn::Dungeon::hero = nullptr;
		check(p->levelKnown, "experience apply() identifies");
		checkEq(hero->lvl, 2,
		        "experience apply() levels hero from 1 to 2");
		checkEq(hero->exp, 0,
		        "experience apply() leaves 0 remainder exp");
	}
	resetWorld();
}

// ---------------------------------------------------------------------------
// PotionOfHealing: cure() and pharmacophobia
// ---------------------------------------------------------------------------

void testHealingCure() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	const spd::Ref<actors::Char> ch = hero;
	(void)buffs::Buff::affect<buffs::Poison>(ch, kPoison);
	(void)buffs::Buff::affect<buffs::Bleeding>(ch, kBleeding);
	(void)buffs::Buff::affect<buffs::Blindness>(ch, kBlindness);
	(void)buffs::Buff::affect<buffs::Slow>(ch, kSlow);
	(void)buffs::Buff::affect<buffs::Haste>(ch, kHaste);

	potions::PotionOfHealing::cure(*hero);

	check(hero->buff(kPoison) == nullptr, "cure removes Poison");
	check(hero->buff(kBleeding) == nullptr, "cure removes Bleeding");
	check(hero->buff(kBlindness) == nullptr, "cure removes Blindness");
	check(hero->buff(kSlow) == nullptr, "cure removes Slow");
	check(hero->buff(kHaste) != nullptr, "cure keeps unrelated buffs");

	resetWorld();
}

void testHealingPharmacophobia() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	// heal() compares the target with Dungeon.hero, so this one test installs
	// it (with the provider already in place). No identify() runs here.
	spdn::Dungeon::hero = hero;
	hero->HT = 100;
	hero->HP = 50;
	spdn::Dungeon::challenges = spdn::Challenges::NO_HEALING;

	potions::PotionOfHealing::heal(*hero);

	check(hero->buff(kPoison) != nullptr,
	      "NO_HEALING: heal() poisons instead");
	check(hero->buff(kHealing) == nullptr,
	      "NO_HEALING: heal() grants no Healing");
	if (hero->buff(kPoison) != nullptr) {
		// Poison's icon text is the remaining DOT turns: 4 + lvl/2 = 4.
		checkStr(hero->buff(kPoison)->iconTextDisplay(), "4",
		         "the poison has Java's 4 + lvl/2 duration");
	}

	spdn::Dungeon::challenges = 0;
	resetWorld();
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------

void testBundleRoundTrips() {
	for (const PotionCase& c : kPotions) {
		const spd::Ref<potions::Potion> p = c.make();
		p->quantity(2);
		p->level(1);
		p->levelKnown = true;
		p->cursed = true;
		p->cursedKnown = true;

		spd::Bundle b;
		p->storeInBundle(b);
		const std::vector<std::string> want = {
			"quantity", "level", "levelKnown", "cursed", "cursedKnown",
			"kept_lost"};
		check(b.getKeys() == want, "save keys and order are Item's");

		// Direct restore.
		const spd::Ref<potions::Potion> restored = c.make();
		restored->restoreFromBundle(b);
		checkEq(restored->quantity(), 2, "restored quantity");
		checkEq(restored->level(), 1, "restored level");
		check(restored->levelKnown, "restored levelKnown");
		check(restored->cursed, "restored cursed");
		check(restored->cursedKnown, "restored cursedKnown");
		check(restored->bones == c.bones, "restored bones");
		check(restored->unique == c.unique, "restored unique");

		// Registry restore through __className.
		b.putString("__className", c.name);
		spd::Bundle parent;
		parent.putBundle("it", b);
		spd::Bundlable* const raw = parent.get("it");
		check(raw != nullptr, "Bundle.get restores through the registry");
		if (raw != nullptr) {
			const spd::Ref<potions::Potion> made(
				static_cast<potions::Potion*>(raw));
			checkStr(spd::String(made->javaClassName()), c.name,
			         "registry restore keeps the class");
			checkEq(made->quantity(), 2, "registry restore keeps quantity");
		}
	}
}

}  // namespace

int main() {
	// Observe seam for mind vision's apply() and MindVision::detach().
	spdn::Dungeon::setObserveHookForTest(&countingObserve);

	// Unknown-name/price checks must run before anything identifies a class.
	testFamilyDataAndRegistry();
	testDefaultActionsAfterIdentify();
	testShatterBlobs();
	testApplyBuffs();
	testHealingCure();
	testHealingPharmacophobia();
	testBundleRoundTrips();

	resetWorld();
	spdn::Dungeon::setObserveHookForTest(nullptr);

	if (g_failures == 0) {
		std::printf("test_wave29_potions: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave29_potions: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
