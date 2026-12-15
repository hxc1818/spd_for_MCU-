// Unit tests for the Wave 30B exotic potion family, i.e. all 12 hand ports
// under src/game/.../items/potions/exotic/PotionOf*.{h,cpp}:
//   Cleansing, CorrosiveGas, DivineInspiration, DragonsBreath, EarthenArmor,
//   MagicalSight, Mastery, Shielding, ShroudingFog, SnapFreeze, Stamina,
//   StormClouds.
//
// WHAT THIS PINS:
//   * identity and price for every class: javaClassName + isInstanceOf chain +
//     Messages chain, stackable, and ExoticPotion's (regular.value + 20) /
//     (regular.energyVal + 4) formula on the unknown regular counterpart;
//   * the apply() buffs: Barkskin, Barrier (and the NO_HEALING Poison branch),
//     MagicalSight (through the Dungeon observe seam), Stamina, and Cleansing's
//     cleanse() -- negative buffs detached, AllyBuff/LostInventory/Hunger rules,
//     the Cleanse buff itself;
//   * the shatter() effects: CorrosiveGas/SmokeScreen/StormCloud seeding,
//     SnapFreeze's Frost + Roots on a char, Cleansing's char branch;
//   * the drink-driven helpers: PotionOfMastery's selector predicate and
//     callback, PotionOfDivineInspiration's tracker and boostTier(), and
//     PotionOfDragonsBreath's cone (Fire seeded, Burning + Cripple);
//   * a Bundle round trip for every potion and the tracker's extra key.
//
// Fixtures: a 13x9 open-floor Level, actors on INTERIOR cells only. Dungeon.hero
// is left null (Item::identify's hero branch is an unported refusal), and the
// hero-char provider is installed while a hero exists, then both are cleared.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barkskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LostInventory.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/generated_exotic_potions.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace exotic = spdn::items::potions::exotic;
namespace levels = spdn::levels;

const char* const kExoticPotion =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.ExoticPotion";
const char* const kPotionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.";

const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste";
const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
const char* const kLostInventory =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";
const char* const kCleanse =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfCleansing$Cleanse";
const char* const kTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfDivineInspiration$DivineInspirationTracker";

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

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: a w x h open floor. Same shape as the other
// suites' fixtures (duplicated because check_includes forbids `../` includes).
class Wave30TestLevel final : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave30TestLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) {
			tile = levels::Terrain::EMPTY;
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

spd::Ref<Wave30TestLevel> g_level;
spd::Ref<actors::hero::Hero> g_hero;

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
	g_level = spd::makeRef<Wave30TestLevel>();
	g_level->open(kWidth, kHeight);
	spdn::Dungeon::level = g_level;
}

actors::Char* heroProvider() {
	return g_hero.get();
}

spd::Ref<actors::hero::Hero> makeHero() {
	g_hero = spd::makeRef<actors::hero::Hero>();
	g_hero->pos = kCell;
	// Dungeon::hero stays null: Item::identify()'s hero branch is an
	// unported refusal. The provider still answers Dungeon::heroChar().
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	return g_hero;
}

// Buff::affect/prolong take a Ref<Char>; the fixtures are Ref-owned.
spd::Ref<actors::Char> charRef(const spd::Ref<actors::hero::Hero>& hero) {
	return hero;
}

// Item::curItem is protected (Java's `protected static Item curItem`). A
// test-only subclass reaches it the way any Java subclass could; the potion
// classes themselves keep it protected.
class MasteryProbe : public exotic::PotionOfMastery {
public:
	static void setCurItem(spd::Ref<spdn::items::Item> item) {
		curItem = item;
	}
	static spd::Ref<spdn::items::Item> curItemRef() { return curItem; }
};

class DivineProbe : public exotic::PotionOfDivineInspiration {
public:
	static void setCurItem(spd::Ref<spdn::items::Item> item) {
		curItem = item;
	}
	static spd::Ref<spdn::items::Item> curItemRef() { return curItem; }
};

// ---------------------------------------------------------------------------
// Identity and price
// ---------------------------------------------------------------------------

struct PotionCase {
	const char* name;
	spd::Ref<exotic::ExoticPotion> (*make)();
};

const PotionCase kPotions[] = {
	{"PotionOfCleansing",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfCleansing>();
	 }},
	{"PotionOfCorrosiveGas",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfCorrosiveGas>();
	 }},
	{"PotionOfDivineInspiration",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfDivineInspiration>();
	 }},
	{"PotionOfDragonsBreath",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfDragonsBreath>();
	 }},
	{"PotionOfEarthenArmor",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfEarthenArmor>();
	 }},
	{"PotionOfMagicalSight",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfMagicalSight>();
	 }},
	{"PotionOfMastery",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfMastery>();
	 }},
	{"PotionOfShielding",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfShielding>();
	 }},
	{"PotionOfShroudingFog",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfShroudingFog>();
	 }},
	{"PotionOfSnapFreeze",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfSnapFreeze>();
	 }},
	{"PotionOfStamina",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfStamina>();
	 }},
	{"PotionOfStormClouds",
	 []() -> spd::Ref<exotic::ExoticPotion> {
		 return spd::makeRef<exotic::PotionOfStormClouds>();
	 }},
};

constexpr int kPotionCount = 12;

// Runs FIRST: every regular counterpart is still unknown, so the ExoticPotion
// price formula is exactly (30 + 20) / (6 + 4).
void testIdentityAndPrices() {
	checkEq(static_cast<long long>(sizeof(kPotions) / sizeof(kPotions[0])),
	        kPotionCount, "the family table has all twelve potions");

	for (const PotionCase& c : kPotions) {
		const spd::Ref<exotic::ExoticPotion> p = c.make();
		const std::string binary = std::string(kPrefix) + c.name;

		check(spd::findClass(binary.c_str()) != nullptr,
		      "registry resolves the binary name");
		spd::Bundlable* const raw = spd::newInstance(binary.c_str());
		check(raw != nullptr, "newInstance");
		if (raw != nullptr) {
			const spd::Ref<exotic::ExoticPotion> made(
				static_cast<exotic::ExoticPotion*>(raw));
			check(std::string(made->javaClassName()) == binary,
			      "newInstance keeps the class");
		}

		check(std::string(p->javaClassName()) == binary, "javaClassName");
		check(p->isInstanceOf(binary.c_str()), "isInstanceOf itself");
		check(p->isInstanceOf(kExoticPotion), "isInstanceOf(ExoticPotion)");
		check(p->isInstanceOf(kPotionName), "isInstanceOf(Potion)");
		check(p->isInstanceOf(kItemName), "isInstanceOf(Item)");
		check(p->messageClass() != nullptr &&
		          std::string(p->messageClass()->name) == binary,
		      "messageClass name");
		check(p->stackable, "stackable (Potion)");
		check(!p->isUpgradable(), "not upgradable (Potion)");

		// The regular counterpart is unknown at this point in the run.
		checkEq(p->value(), 50, "unknown value = (30 + 20) * quantity");
		checkEq(p->energyVal(), 10, "unknown energy = (6 + 4) * quantity");
	}
}

// ---------------------------------------------------------------------------
// apply(): buffs
// ---------------------------------------------------------------------------

void testApplyEarthenArmor() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	hero->lvl = 4;  // 2 + 4/3 = 3
	const spd::Ref<exotic::PotionOfEarthenArmor> p =
		spd::makeRef<exotic::PotionOfEarthenArmor>();
	p->apply(hero.get());

	const spd::Ref<buffs::Buff> buff = hero->buff(
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barkskin");
	check(buff != nullptr, "earthen armor grants Barkskin");
	if (buff != nullptr) {
		checkEq(static_cast<buffs::Barkskin*>(buff.get())->level(), 3,
		        "Barkskin level = 2 + hero.lvl/3");
	}
	resetWorld();
}

void testApplyShielding() {
	{
		openLevel();
		const spd::Ref<actors::hero::Hero> hero = makeHero();
		hero->HT = 100;
		const spd::Ref<exotic::PotionOfShielding> p =
			spd::makeRef<exotic::PotionOfShielding>();
		p->apply(hero.get());

		const spd::Ref<buffs::Buff> buff = hero->buff(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier");
		check(buff != nullptr, "shielding grants Barrier");
		if (buff != nullptr) {
			checkEq(static_cast<buffs::Barrier*>(buff.get())->shielding(), 70,
			        "Barrier shield = (int)(0.6*HT + 10)");
		}
		resetWorld();
	}
	{
		// NO_HEALING: pharmacophobia poisons instead.
		openLevel();
		const spd::Ref<actors::hero::Hero> hero = makeHero();
		spdn::Dungeon::challenges = spdn::Challenges::NO_HEALING;
		const spd::Ref<exotic::PotionOfShielding> p =
			spd::makeRef<exotic::PotionOfShielding>();
		p->apply(hero.get());
		check(hero->buff(kPoison) != nullptr,
		      "NO_HEALING: shielding poisons instead");
		check(hero->buff(
		          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		          "Barrier") == nullptr,
		      "NO_HEALING: shielding grants no Barrier");
		resetWorld();
	}
}

void testApplyMagicalSight() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	g_observeCalls = 0;
	const spd::Ref<exotic::PotionOfMagicalSight> p =
		spd::makeRef<exotic::PotionOfMagicalSight>();
	p->apply(hero.get());

	const spd::Ref<buffs::Buff> buff = hero->buff(
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSight");
	check(buff != nullptr, "magical sight grants MagicalSight");
	if (buff != nullptr) {
		check(buff->visualcooldown() > 50.0f &&
		          buff->visualcooldown() <= 51.0f,
		      "MagicalSight lasts MagicalSight.DURATION");
	}
	checkEq(g_observeCalls, 1, "magical sight calls Dungeon.observe() once");
	resetWorld();
}

void testApplyStamina() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	const spd::Ref<exotic::PotionOfStamina> p =
		spd::makeRef<exotic::PotionOfStamina>();
	p->apply(hero.get());

	const spd::Ref<buffs::Buff> buff = hero->buff(
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Stamina");
	check(buff != nullptr, "stamina grants Stamina");
	if (buff != nullptr) {
		check(buff->visualcooldown() > 100.0f &&
		          buff->visualcooldown() <= 101.0f,
		      "Stamina lasts Stamina.DURATION");
	}
	resetWorld();
}

void testApplyCleansing() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	const spd::Ref<actors::Char> ch = charRef(hero);
	(void)buffs::Buff::affect<buffs::Poison>(ch, kPoison);
	(void)buffs::Buff::affect<buffs::Haste>(ch, kHaste);
	(void)buffs::Buff::affect<buffs::LostInventory>(ch, kLostInventory);
	const spd::Ref<buffs::Hunger> hunger =
		buffs::Buff::affect<buffs::Hunger>(ch, kHunger);
	hunger->affectHunger(-100.0f, true);  // push the meter to 100
	checkEq(hunger->hunger(), 100, "hunger meter starts at 100");

	const spd::Ref<exotic::PotionOfCleansing> p =
		spd::makeRef<exotic::PotionOfCleansing>();
	p->apply(hero.get());

	check(hero->buff(kPoison) == nullptr, "cleanse detaches Poison");
	check(hero->buff(kHaste) != nullptr, "cleanse keeps positive buffs");
	check(hero->buff(kLostInventory) != nullptr,
	      "cleanse keeps LostInventory (Java excludes it)");
	checkEq(hunger->hunger(), 0, "cleanse satisfies Hunger");
	const spd::Ref<buffs::Buff> cleanse = hero->buff(kCleanse);
	check(cleanse != nullptr, "cleanse attaches Cleanse");
	if (cleanse != nullptr) {
		checkEq(static_cast<exotic::PotionOfCleansing::Cleanse*>(cleanse.get())
		            ->icon(),
		        spdn::ui::BuffIndicator::IMMUNITY, "Cleanse icon is IMMUNITY");
		check(cleanse->visualcooldown() > 5.0f &&
		          cleanse->visualcooldown() <= 6.0f,
		      "Cleanse lasts Cleanse.DURATION");
	}
	resetWorld();
}

// ---------------------------------------------------------------------------
// shatter(): blobs and chars
// ---------------------------------------------------------------------------

void checkBlob(int32_t cell, const char* blobName, int32_t want,
               const char* what) {
	const spd::Class* const type = spd::findClass(blobName);
	check(type != nullptr, "blob class resolves");
	if (type == nullptr) return;
	checkEq(actors::blobs::Blob::volumeAt(cell, type), want, what);
}

void testShatterCorrosiveGas() {
	{
		openLevel();
		const spd::Ref<exotic::PotionOfCorrosiveGas> p =
			spd::makeRef<exotic::PotionOfCorrosiveGas>();
		p->shatter(kCell);
		checkBlob(kCell,
		          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
		          "CorrosiveGas",
		          25, "corrosive gas seeds 25 at the centre");
		checkBlob(kCell + 1,
		          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
		          "CorrosiveGas",
		          25, "corrosive gas seeds 25 on an open neighbour");
		resetWorld();
	}
	{
		// A solid neighbour moves its 25 into the centre.
		openLevel();
		g_level->solid[static_cast<size_t>(kCell + 1)] = 1;
		const spd::Ref<exotic::PotionOfCorrosiveGas> p =
			spd::makeRef<exotic::PotionOfCorrosiveGas>();
		p->shatter(kCell);
		checkBlob(kCell,
		          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
		          "CorrosiveGas",
		          50, "a solid neighbour adds its 25 to the centre");
		checkBlob(kCell + 1,
		          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
		          "CorrosiveGas",
		          0, "no gas is seeded into a solid neighbour");
		resetWorld();
	}
}

void testShatterShroudingFog() {
	openLevel();
	const spd::Ref<exotic::PotionOfShroudingFog> p =
		spd::makeRef<exotic::PotionOfShroudingFog>();
	p->shatter(kCell);
	checkBlob(kCell,
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	          "SmokeScreen",
	          180, "shrouding fog seeds 180 at the centre");
	checkBlob(kCell + 1,
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	          "SmokeScreen",
	          180, "shrouding fog seeds 180 on an open neighbour");
	resetWorld();
}

void testShatterStormClouds() {
	openLevel();
	const spd::Ref<exotic::PotionOfStormClouds> p =
		spd::makeRef<exotic::PotionOfStormClouds>();
	p->shatter(kCell);
	checkBlob(kCell,
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	          "StormCloud",
	          120, "storm clouds seeds 120 at the centre");
	checkBlob(kCell + 1,
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	          "StormCloud",
	          120, "storm clouds seeds 120 on an open neighbour");
	resetWorld();
}

void testShatterSnapFreeze() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	actors::Actor::add(hero);
	const spd::Ref<exotic::PotionOfSnapFreeze> p =
		spd::makeRef<exotic::PotionOfSnapFreeze>();
	p->shatter(kCell);

	check(hero->buff(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost") !=
	          nullptr,
	      "snap freeze applies Frost to the char");
	check(hero->buff(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots") !=
	          nullptr,
	      "snap freeze roots the char for 2x Roots.DURATION");
	resetWorld();
}

void testShatterCleansing() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	actors::Actor::add(hero);
	const spd::Ref<actors::Char> ch = charRef(hero);
	(void)buffs::Buff::affect<buffs::Poison>(ch, kPoison);

	const spd::Ref<exotic::PotionOfCleansing> p =
		spd::makeRef<exotic::PotionOfCleansing>();
	p->shatter(kCell);

	check(hero->buff(kPoison) == nullptr,
	      "cleansing shatter cleanses the char on the cell");
	check(hero->buff(kCleanse) != nullptr,
	      "cleansing shatter attaches Cleanse");
	resetWorld();
}

// ---------------------------------------------------------------------------
// The drink-driven callbacks
// ---------------------------------------------------------------------------

void testMastery() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	const spd::Ref<exotic::PotionOfMastery> p =
		spd::makeRef<exotic::PotionOfMastery>();
	check(p->unique, "mastery is unique (Java initializer)");

	const spd::Ref<spdn::items::weapon::melee::Dagger> dagger =
		spd::makeRef<spdn::items::weapon::melee::Dagger>();
	const spd::Ref<spdn::items::armor::ClothArmor> armor =
		spd::makeRef<spdn::items::armor::ClothArmor>();
	const spd::Ref<spdn::items::weapon::SpiritBow> bow =
		spd::makeRef<spdn::items::weapon::SpiritBow>();

	check(p->itemSelectable(*dagger), "mastery selects a plain weapon");
	check(p->itemSelectable(*armor), "mastery selects a plain armor");
	check(!p->itemSelectable(*bow), "mastery never selects the SpiritBow");
	dagger->masteryPotionBonus = true;
	check(!p->itemSelectable(*dagger),
	      "mastery skips an already-boosted weapon");
	dagger->masteryPotionBonus = false;

	// The selector callback: curItem is a stack of 2 so detach() can split.
	MasteryProbe::setCurItem(spd::makeRef<exotic::PotionOfMastery>());
	MasteryProbe::curItemRef()->quantity(2);
	p->useOn(*hero, *dagger);
	check(dagger->masteryPotionBonus,
	      "mastery callback sets Weapon.masteryPotionBonus");
	checkEq(MasteryProbe::curItemRef()->quantity(), 1,
	        "mastery callback detaches one potion");

	const spd::Ref<spdn::items::armor::ClothArmor> armor2 =
		spd::makeRef<spdn::items::armor::ClothArmor>();
	MasteryProbe::setCurItem(spd::makeRef<exotic::PotionOfMastery>());
	MasteryProbe::curItemRef()->quantity(2);
	p->useOn(*hero, *armor2);
	check(armor2->masteryPotionBonus,
	      "mastery callback sets Armor.masteryPotionBonus");
	MasteryProbe::setCurItem(nullptr);

	resetWorld();
}

void testDivineInspiration() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();

	// The tracker itself, including its save key.
	const spd::Ref<exotic::PotionOfDivineInspiration::DivineInspirationTracker>
		tracker = spd::makeRef<
			exotic::PotionOfDivineInspiration::DivineInspirationTracker>();
	check(std::string(tracker->javaClassName()) == kTracker, "tracker name");
	check(tracker->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff"),
	      "tracker is a Buff");
	tracker->setBoosted(2);
	check(tracker->isBoosted(2), "tracker tier 2 boosted");
	check(!tracker->isBoosted(1), "tracker tier 1 not boosted");

	spd::Bundle saved;
	tracker->storeInBundle(saved);
	const std::vector<std::string> keys = saved.getKeys();
	bool hasBoosted = false;
	for (const std::string& key : keys) {
		if (key == "boosted_tiers") hasBoosted = true;
	}
	check(hasBoosted, "tracker saves boosted_tiers");
	const spd::Ref<exotic::PotionOfDivineInspiration::DivineInspirationTracker>
		restored = spd::makeRef<
			exotic::PotionOfDivineInspiration::DivineInspirationTracker>();
	restored->restoreFromBundle(saved);
	check(restored->isBoosted(2), "tracker round-trips tier 2");
	check(!restored->isBoosted(3), "tracker round-trips unboosted tier 3");

	// boostTier(): the window callback.
	DivineProbe::setCurItem(spd::makeRef<exotic::PotionOfDivineInspiration>());
	DivineProbe::curItemRef()->quantity(2);
	const spd::Ref<exotic::PotionOfDivineInspiration> p =
		spd::makeRef<exotic::PotionOfDivineInspiration>();
	p->boostTier(*hero, 3);

	const spd::Ref<buffs::Buff> attached = hero->buff(kTracker);
	check(attached != nullptr, "boostTier attaches the tracker");
	if (attached != nullptr) {
		check(static_cast<exotic::PotionOfDivineInspiration::
		                   DivineInspirationTracker*>(attached.get())
		          ->isBoosted(3),
		      "boostTier boosts the chosen tier");
	}
	checkEq(DivineProbe::curItemRef()->quantity(), 1,
	        "boostTier detaches one potion");
	DivineProbe::setCurItem(nullptr);
	resetWorld();
}

void testDragonsBreath() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	actors::Actor::add(hero);

	const spd::Ref<spdn::actors::mobs::Rat> rat =
		spd::makeRef<spdn::actors::mobs::Rat>();
	rat->pos = kCell + 2;
	actors::Actor::add(rat);

	const spd::Ref<exotic::PotionOfDragonsBreath> p =
		spd::makeRef<exotic::PotionOfDragonsBreath>();
	p->breathe(*hero, kCell + 4);

	checkBlob(kCell + 2,
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire", 5,
	          "dragon's breath seeds Fire along the cone");
	check(rat->buff(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning") !=
	          nullptr,
	      "dragon's breath ignites the char in the cone");
	check(rat->buff(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple") !=
	          nullptr,
	      "dragon's breath cripples the char in the cone");
	resetWorld();
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------

void testBundleRoundTrips() {
	for (const PotionCase& c : kPotions) {
		const spd::Ref<exotic::ExoticPotion> p = c.make();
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
		check(b.getKeys() == want,
		      "save keys and order are Item's (ExoticPotion adds none)");

		const spd::Ref<exotic::ExoticPotion> restored = c.make();
		restored->restoreFromBundle(b);
		checkEq(restored->quantity(), 2, "restored quantity");
		checkEq(restored->level(), 1, "restored level");
		check(restored->levelKnown, "restored levelKnown");
		check(restored->cursed, "restored cursed");
		check(restored->cursedKnown, "restored cursedKnown");
	}
}

}  // namespace

int main() {
	// PotionOfMagicalSight::apply() and MagicalSight::detach() call
	// Dungeon.observe(), a loud stub without the test seam.
	spdn::Dungeon::setObserveHookForTest(&countingObserve);

	testIdentityAndPrices();
	testApplyEarthenArmor();
	testApplyShielding();
	testApplyMagicalSight();
	testApplyStamina();
	testApplyCleansing();
	testShatterCorrosiveGas();
	testShatterShroudingFog();
	testShatterStormClouds();
	testShatterSnapFreeze();
	testShatterCleansing();
	testMastery();
	testDivineInspiration();
	testDragonsBreath();
	testBundleRoundTrips();

	resetWorld();
	spdn::Dungeon::setObserveHookForTest(nullptr);

	if (g_failures == 0) {
		std::printf("test_wave30_exotic_potions: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave30_exotic_potions: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
