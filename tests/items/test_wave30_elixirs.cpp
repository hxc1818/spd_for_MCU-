// Unit tests for the Wave 30A elixir family
// (src/game/.../items/potions/elixirs/Elixir*.{h,cpp}).
//
// WHAT THIS PINS:
//   * identity for all 8 concrete elixirs: the JVM binary name, the
//     isInstanceOf chain Elixir -> Potion -> Item, stackable/bones/unique from
//     the Java initializer, and the always-known Elixir::isKnown shadow;
//   * Elixir's prices (60/12 per quantity) and ElixirOfHoneyedHealing's cheaper
//     overrides (40/8);
//   * the Messages chain (own name -> Elixir -> Potion -> Item -> Object) with
//     the real English name for every elixir;
//   * the three nested buffs (AquaHealing, FeatherBuff, HTBoost): their JVM
//     names, isInstanceOf chains through Buff/FlavourBuff, POSITIVE type,
//     BuffIndicator icons and real Messages text;
//   * the instance initializers ElixirOfMight (unique, talentFactor 2f) and
//     ElixirOfFeatherFall (talentChance 1f) carry;
//   * AquaHealing's healing math (gate, min, fractional rounding, HP and pool
//     drain), set()/extend(), the no-water/flying/at-full-HP pauses and the
//     detach at zero;
//   * HTBoost's boost math (instance and static), onLevelUp countdown and
//     detach, plus ElixirOfMight's STR+1 and HT/HP update;
//   * every apply()'s representable buff effect (ArcaneArmor, FireImbue,
//     FeatherBuff, Hunger+Healing, FrostImbue, HTBoost, ToxicImbue);
//   * ElixirOfHoneyedHealing::shatter's cure/heal and Bee pacification;
//   * direct Bundle round trips (NOT the class registry): Item's key order for
//     every elixir, and Actor's "time"/"id" + the class's own key for every
//     nested buff.
//
// The generated registry still maps the classes this file ports to aborting
// unportedClass() stubs, and duplicate names keep the FIRST registration.
// Buff::affect/append construct through that registry, so the effect tests
// install the real factories through the documented test seam
// (clearClassRegistryForTest + registerClassWithFactory) for the duration of
// the run. Nothing here restores a saved object through the registry.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstddef>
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArcaneArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FireImbue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FrostImbue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Healing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ToxicImbue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bee.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/Elixir.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfAquaticRejuvenation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfArcaneArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfDragonsBlood.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfFeatherFall.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfHoneyedHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfIcyTouch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfToxicEssence.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace items = spdn::items;
namespace potions = items::potions;
namespace elixirs = potions::elixirs;
namespace levels = spdn::levels;
namespace messages = spdn::messages;
namespace ui = spdn::ui;
namespace noosa = spd::game::com::watabou::noosa;
namespace utils = spd::game::com::watabou::utils;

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
		std::fprintf(stderr, "FAIL: %s\n  got  \"%s\"\n  want \"%s\"\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

void checkNear(float got, float want, float eps, const char* what) {
	++g_checks;
	if (!(std::fabs(got - want) <= eps)) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Names (JVM binary spelling; nested classes use '$').
// ---------------------------------------------------------------------------

const char* const kElixir =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.Elixir";
const char* const kPotion =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kItem = "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";
const char* const kFlavourBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";
const char* const kActor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor";
const char* const kObject = "java.lang.Object";
const char* const kDagger =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";

const char* const kArcaneArmor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArcaneArmor";
const char* const kFireImbue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FireImbue";
const char* const kFrostImbue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FrostImbue";
const char* const kHealing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Healing";
const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kToxicImbue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ToxicImbue";
const char* const kBee =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee";

const char* const kAquaHealing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfAquaticRejuvenation$AquaHealing";
const char* const kFeatherBuff =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfFeatherFall$FeatherBuff";
const char* const kHTBoost =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	"ElixirOfMight$HTBoost";

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: a w x h open floor. Same shape as the other
// suites' fixtures (duplicated because check_includes forbids cross-suite
// includes).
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
spd::Ref<hero::Hero> g_hero;

actors::Char* heroProvider() {
	return g_hero.get();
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

spd::Ref<hero::Hero> makeHero() {
	g_hero = spd::makeRef<hero::Hero>();
	g_hero->pos = kCell;
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	return g_hero;
}

// Registry scope: see the file header. Installs exactly the real factories
// the elixirs construct through Buff::affect/append.
template <class T>
spd::Bundlable* makeBundlable() {
	return new T();
}

class RegistryScope {
public:
	RegistryScope() {
		spd::clearClassRegistryForTest();
		spd::registerClassWithFactory(
			kArcaneArmor, &makeBundlable<buffs::ArcaneArmor>);
		spd::registerClassWithFactory(kFireImbue,
		                              &makeBundlable<buffs::FireImbue>);
		spd::registerClassWithFactory(kFrostImbue,
		                              &makeBundlable<buffs::FrostImbue>);
		spd::registerClassWithFactory(kHealing,
		                              &makeBundlable<buffs::Healing>);
		spd::registerClassWithFactory(kHunger,
		                              &makeBundlable<buffs::Hunger>);
		spd::registerClassWithFactory(kPoison,
		                              &makeBundlable<buffs::Poison>);
		spd::registerClassWithFactory(kToxicImbue,
		                              &makeBundlable<buffs::ToxicImbue>);
		spd::registerClassWithFactory(
			kAquaHealing,
			&makeBundlable<elixirs::ElixirOfAquaticRejuvenation::AquaHealing>);
		spd::registerClassWithFactory(
			kFeatherBuff,
			&makeBundlable<elixirs::ElixirOfFeatherFall::FeatherBuff>);
		spd::registerClassWithFactory(
			kHTBoost, &makeBundlable<elixirs::ElixirOfMight::HTBoost>);
	}
	~RegistryScope() { spd::clearClassRegistryForTest(); }

	RegistryScope(const RegistryScope&) = delete;
	RegistryScope& operator=(const RegistryScope&) = delete;
};

// A shatter test needs to install Item.curUser (protected), exactly the field
// Java's shatter reads for the Bee alignment check.
class HoneyedProbe : public elixirs::ElixirOfHoneyedHealing {
public:
	static void setCurUser(hero::Hero* user) { curUser = user; }
};

// Protected Java fields read by the initializer tests.
class FeatherFallProbe : public elixirs::ElixirOfFeatherFall {
public:
	float talentChanceValue() const { return talentChance; }
};

class MightProbe : public elixirs::ElixirOfMight {
public:
	float talentFactorValue() const { return talentFactor; }
};

// ---------------------------------------------------------------------------
// Identity: the family table
// ---------------------------------------------------------------------------

struct ElixirCase {
	const char* name;
	spd::Ref<elixirs::Elixir> (*make)();
	const char* messageName;
	int value;
	int energy;
	bool unique;
};

const ElixirCase kElixirs[] = {
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	 "ElixirOfAquaticRejuvenation",
	 []() -> spd::Ref<elixirs::Elixir> {
		 return spd::makeRef<elixirs::ElixirOfAquaticRejuvenation>();
	 },
	 "elixir of aquatic rejuvenation", 60, 12, false},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	 "ElixirOfArcaneArmor",
	 []() -> spd::Ref<elixirs::Elixir> {
		 return spd::makeRef<elixirs::ElixirOfArcaneArmor>();
	 },
	 "elixir of arcane armor", 60, 12, false},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	 "ElixirOfDragonsBlood",
	 []() -> spd::Ref<elixirs::Elixir> {
		 return spd::makeRef<elixirs::ElixirOfDragonsBlood>();
	 },
	 "elixir of dragon's blood", 60, 12, false},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	 "ElixirOfFeatherFall",
	 []() -> spd::Ref<elixirs::Elixir> {
		 return spd::makeRef<elixirs::ElixirOfFeatherFall>();
	 },
	 "elixir of feather fall", 60, 12, false},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	 "ElixirOfHoneyedHealing",
	 []() -> spd::Ref<elixirs::Elixir> {
		 return spd::makeRef<elixirs::ElixirOfHoneyedHealing>();
	 },
	 "elixir of honeyed healing", 40, 8, false},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	 "ElixirOfIcyTouch",
	 []() -> spd::Ref<elixirs::Elixir> {
		 return spd::makeRef<elixirs::ElixirOfIcyTouch>();
	 },
	 "elixir of icy touch", 60, 12, false},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	 "ElixirOfMight",
	 []() -> spd::Ref<elixirs::Elixir> {
		 return spd::makeRef<elixirs::ElixirOfMight>();
	 },
	 "elixir of might", 60, 12, true},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
	 "ElixirOfToxicEssence",
	 []() -> spd::Ref<elixirs::Elixir> {
		 return spd::makeRef<elixirs::ElixirOfToxicEssence>();
	 },
	 "elixir of toxic essence", 60, 12, false},
};

constexpr int kElixirCount = 8;

// Walks a MessageClass chain to java.lang.Object and returns the names in
// order, so a test can pin the whole superclass chain.
std::vector<std::string> messageChain(const messages::MessageClass* c) {
	std::vector<std::string> names;
	while (c != nullptr) {
		names.push_back(c->name);
		c = c->superclass;
	}
	return names;
}

void testElixirIdentity() {
	checkEq(static_cast<long long>(sizeof(kElixirs) / sizeof(kElixirs[0])),
	        kElixirCount, "the family table has all 8 elixirs");

	for (const ElixirCase& c : kElixirs) {
		const spd::Ref<elixirs::Elixir> e = c.make();

		checkStr(spd::String(e->javaClassName()), c.name, c.name);
		check(e->isInstanceOf(c.name), "isInstanceOf itself");
		check(e->isInstanceOf(kElixir), "isInstanceOf(Elixir)");
		check(e->isInstanceOf(kPotion), "isInstanceOf(Potion)");
		check(e->isInstanceOf(kItem), "isInstanceOf(Item)");
		check(!e->isInstanceOf(kDagger), "not a Dagger");

		check(e->stackable, "stackable (Potion)");
		check(!e->isUpgradable(), "not upgradable (Potion)");
		check(!e->bones, "bones stays false (no initializer)");
		check(e->unique == c.unique, "unique from the Java initializer");
		// Java's Elixir.isKnown() is always true (the port shadows the
		// non-virtual Potion::isKnown, see Elixir.h).
		check(e->isKnown(), "an elixir is always known");

		e->quantity(2);
		checkEq(e->value(), static_cast<long long>(c.value) * 2,
		        "value() per quantity");
		checkEq(e->energyVal(), static_cast<long long>(c.energy) * 2,
		        "energyVal() per quantity");

		const std::vector<std::string> chain =
			messageChain(e->messageClass());
		const std::vector<std::string> want = {
			c.name, kElixir, kPotion, kItem, kObject};
		check(chain == want, "Messages chain: elixir -> Elixir -> Potion -> "
		                     "Item -> Object");
		checkStr(messages::Messages::get(e->messageClass(), "name"),
		         c.messageName, "the real English name");
	}
}

void testNestedBuffIdentity() {
	{
		const spd::Ref<buffs::Buff> b =
			spd::makeRef<elixirs::ElixirOfAquaticRejuvenation::AquaHealing>();
		checkStr(spd::String(b->javaClassName()), kAquaHealing,
		         "AquaHealing name");
		check(b->isInstanceOf(kAquaHealing), "AquaHealing is itself");
		check(b->isInstanceOf(kBuff), "AquaHealing is a Buff");
		check(!b->isInstanceOf(kFlavourBuff),
		      "AquaHealing is not a FlavourBuff");
		check(b->type == buffs::Buff::buffType::POSITIVE,
		      "AquaHealing is POSITIVE");
		check(b->announced, "AquaHealing is announced");
		checkEq(b->icon(), ui::BuffIndicator::HEALING,
		        "AquaHealing icon is HEALING");
		check(messageChain(b->messageClass()) ==
		          std::vector<std::string>{kAquaHealing, kBuff, kActor,
		                                   kObject},
		      "AquaHealing Messages chain");
		checkStr(messages::Messages::get(b->messageClass(), "name"),
		         "aquatic healing", "AquaHealing English name");
	}
	{
		const spd::Ref<buffs::Buff> b =
			spd::makeRef<elixirs::ElixirOfFeatherFall::FeatherBuff>();
		checkStr(spd::String(b->javaClassName()), kFeatherBuff,
		         "FeatherBuff name");
		check(b->isInstanceOf(kFeatherBuff), "FeatherBuff is itself");
		check(b->isInstanceOf(kFlavourBuff),
		      "FeatherBuff is a FlavourBuff");
		check(b->isInstanceOf(kBuff), "FeatherBuff is a Buff");
		check(b->type == buffs::Buff::buffType::POSITIVE,
		      "FeatherBuff is POSITIVE");
		check(!b->announced, "FeatherBuff is not announced");
		checkEq(b->icon(), ui::BuffIndicator::LEVITATION,
		        "FeatherBuff icon is LEVITATION");
		check(messageChain(b->messageClass()) ==
		          std::vector<std::string>{kFeatherBuff, kFlavourBuff, kBuff,
		                                   kActor, kObject},
		      "FeatherBuff Messages chain");
		checkStr(messages::Messages::get(b->messageClass(), "name"),
		         "feather fall", "FeatherBuff English name");
		check(elixirs::ElixirOfFeatherFall::FeatherBuff::DURATION == 50.0f,
		      "FeatherBuff.DURATION is 50f");
	}
	{
		const spd::Ref<buffs::Buff> b =
			spd::makeRef<elixirs::ElixirOfMight::HTBoost>();
		checkStr(spd::String(b->javaClassName()), kHTBoost, "HTBoost name");
		check(b->isInstanceOf(kHTBoost), "HTBoost is itself");
		check(b->isInstanceOf(kBuff), "HTBoost is a Buff");
		check(!b->isInstanceOf(kFlavourBuff), "HTBoost is not a FlavourBuff");
		check(b->type == buffs::Buff::buffType::POSITIVE,
		      "HTBoost is POSITIVE");
		checkEq(b->icon(), ui::BuffIndicator::HEALING,
		        "HTBoost icon is HEALING");
		check(messageChain(b->messageClass()) ==
		          std::vector<std::string>{kHTBoost, kBuff, kActor, kObject},
		      "HTBoost Messages chain");
		checkStr(messages::Messages::get(b->messageClass(), "name"),
		         "max health boost", "HTBoost English name");
	}
}

// The Java instance initializers that carry data.
void testInitializers() {
	{
		const spd::Ref<MightProbe> e = spd::makeRef<MightProbe>();
		check(e->unique, "ElixirOfMight is unique");
		checkNear(e->talentFactorValue(), 2.0f, 0.0f,
		          "ElixirOfMight talentFactor is 2f");
	}
	{
		const spd::Ref<FeatherFallProbe> e = spd::makeRef<FeatherFallProbe>();
		checkNear(e->talentChanceValue(), 1.0f, 0.0f,
		          "ElixirOfFeatherFall talentChance is 1/(float)OUT_QUANTITY");
	}
	{
		// No initializer beyond the unported image: Potion's defaults hold.
		const spd::Ref<elixirs::ElixirOfIcyTouch> e =
			spd::makeRef<elixirs::ElixirOfIcyTouch>();
		check(!e->unique, "ElixirOfIcyTouch is not unique");
		check(!e->bones, "ElixirOfIcyTouch is not bones");
	}
}

// ---------------------------------------------------------------------------
// apply(): the buff effects
// ---------------------------------------------------------------------------

void testApplyBuffs() {
	{
		openLevel();
		const spd::Ref<hero::Hero> h = makeHero();
		h->HT = 100;
		const spd::Ref<elixirs::ElixirOfAquaticRejuvenation> e =
			spd::makeRef<elixirs::ElixirOfAquaticRejuvenation>();
		e->apply(h.get());
		const spd::Ref<buffs::Buff> b = h->buff(kAquaHealing);
		check(b != nullptr, "aquatic rejuvenation grants AquaHealing");
		if (b != nullptr) {
			checkStr(b->iconTextDisplay(), "150",
			         "the pool is round(HT * 1.5) = 150");
			check(b->desc().contains("Healing left: 150."),
			      "AquaHealing desc carries the pool");
		}
	}
	{
		openLevel();
		const spd::Ref<hero::Hero> h = makeHero();
		h->HT = 100;
		spdn::Dungeon::challenges = spdn::Challenges::NO_HEALING;
		const spd::Ref<elixirs::ElixirOfAquaticRejuvenation> e =
			spd::makeRef<elixirs::ElixirOfAquaticRejuvenation>();
		e->apply(h.get());
		check(h->buff(kAquaHealing) == nullptr,
		      "NO_HEALING: no AquaHealing");
		check(h->buff(kPoison) != nullptr,
		      "NO_HEALING: aquatic rejuvenation poisons instead");
	}
	{
		openLevel();
		const spd::Ref<hero::Hero> h = makeHero();
		h->lvl = 5;
		const spd::Ref<elixirs::ElixirOfArcaneArmor> e =
			spd::makeRef<elixirs::ElixirOfArcaneArmor>();
		e->apply(h.get());
		const spd::Ref<buffs::Buff> b = h->buff(kArcaneArmor);
		check(b != nullptr, "arcane armor grants ArcaneArmor");
		if (b != nullptr) {
			checkEq(static_cast<buffs::ArcaneArmor*>(b.get())->level(),
			        5 + 5 / 2, "ArcaneArmor level is 5 + lvl/2");
		}
	}
	{
		openLevel();
		const spd::Ref<hero::Hero> h = makeHero();
		const spd::Ref<elixirs::ElixirOfDragonsBlood> e =
			spd::makeRef<elixirs::ElixirOfDragonsBlood>();
		e->apply(h.get());
		const spd::Ref<buffs::Buff> b = h->buff(kFireImbue);
		check(b != nullptr, "dragon's blood grants FireImbue");
		if (b != nullptr) {
			checkStr(b->iconTextDisplay(), "50",
			         "FireImbue has FireImbue.DURATION");
		}
	}
	{
		openLevel();
		const spd::Ref<hero::Hero> h = makeHero();
		const spd::Ref<elixirs::ElixirOfFeatherFall> e =
			spd::makeRef<elixirs::ElixirOfFeatherFall>();
		e->apply(h.get());
		const spd::Ref<buffs::Buff> b = h->buff(kFeatherBuff);
		check(b != nullptr, "feather fall grants FeatherBuff");
		if (b != nullptr) {
			check(b->visualcooldown() > 50.0f &&
			          b->visualcooldown() <= 51.0f,
			      "FeatherBuff lasts FeatherBuff.DURATION");
		}
		checkStr(messages::Messages::get(e->messageClass(), "light"),
		         "You feel light as a feather!",
		         "the GLog line's real text");
	}
	{
		openLevel();
		const spd::Ref<hero::Hero> h = makeHero();
		h->HT = 100;
		h->HP = 50;
		const spd::Ref<buffs::Poison> poison = spd::makeRef<buffs::Poison>();
		// Poison::attachTo keeps Java's null-sprite quirk: the buff attaches,
		// but the method returns false because only the particle burst is
		// skipped (Poison.java:94-100). Check the attached buff, not the bool.
		poison->attachTo(*h);
		check(h->buff(kPoison) != nullptr, "seed Poison");
		const spd::Ref<elixirs::ElixirOfHoneyedHealing> e =
			spd::makeRef<elixirs::ElixirOfHoneyedHealing>();
		e->apply(h.get());
		check(h->buff(kPoison) == nullptr, "honeyed healing cures Poison");
		const spd::Ref<buffs::Buff> healing = h->buff(kHealing);
		check(healing != nullptr, "honeyed healing grants Healing");
		check(h->buff(kHunger) != nullptr,
		      "honeyed healing grants Hunger satisfaction");
		if (healing != nullptr) {
			static_cast<buffs::Healing*>(healing.get())->act();
			check(h->HP > 50, "Healing::act restores HP");
			check(h->HP <= 100, "Healing never overheals");
		}
	}
	{
		openLevel();
		const spd::Ref<hero::Hero> h = makeHero();
		const spd::Ref<elixirs::ElixirOfIcyTouch> e =
			spd::makeRef<elixirs::ElixirOfIcyTouch>();
		e->apply(h.get());
		const spd::Ref<buffs::Buff> b = h->buff(kFrostImbue);
		check(b != nullptr, "icy touch grants FrostImbue");
		if (b != nullptr) {
			check(b->visualcooldown() > 50.0f &&
			          b->visualcooldown() <= 51.0f,
			      "FrostImbue lasts FrostImbue.DURATION");
		}
	}
	{
		openLevel();
		spdn::Badges::loadGlobal();
		spdn::Badges::reset();
		const spd::Ref<hero::Hero> h = makeHero();
		spdn::Dungeon::hero = h;
		h->STR_ = 10;
		const spd::Ref<elixirs::ElixirOfMight> e =
			spd::makeRef<elixirs::ElixirOfMight>();
		e->apply(h.get());
		spdn::Dungeon::hero = nullptr;
		checkEq(h->STR_ - 10, 1, "might grants +1 STR");
		const spd::Ref<buffs::Buff> b = h->buff(kHTBoost);
		check(b != nullptr, "might grants HTBoost");
		if (b != nullptr) {
			checkStr(b->iconTextDisplay(), "5", "HTBoost starts at 5 levels");
		}
		checkEq(h->HT, 25, "HT = 20 + 5*(lvl-1) + HTBoost + buff boost");
		checkEq(h->HP, 25, "HP grows by the HT increase");
		check(e->desc().contains("5"), "desc uses HTBoost.boost(HT)");
	}
	{
		openLevel();
		const spd::Ref<hero::Hero> h = makeHero();
		const spd::Ref<elixirs::ElixirOfToxicEssence> e =
			spd::makeRef<elixirs::ElixirOfToxicEssence>();
		e->apply(h.get());
		const spd::Ref<buffs::Buff> b = h->buff(kToxicImbue);
		check(b != nullptr, "toxic essence grants ToxicImbue");
		if (b != nullptr) {
			checkStr(b->iconTextDisplay(), "50",
			         "ToxicImbue has ToxicImbue.DURATION");
		}
	}
	resetWorld();
}

// ---------------------------------------------------------------------------
// AquaHealing: the healing math
// ---------------------------------------------------------------------------

void testAquaHealing() {
	openLevel();
	const spd::Ref<hero::Hero> h = makeHero();
	h->HT = 100;
	h->HP = 90;
	g_level->water[static_cast<size_t>(kCell)] = 1;

	const spd::Ref<elixirs::ElixirOfAquaticRejuvenation::AquaHealing> b =
		spd::makeRef<elixirs::ElixirOfAquaticRejuvenation::AquaHealing>();
	check(b->attachTo(*h), "AquaHealing attaches");
	b->set(150);
	checkStr(b->iconTextDisplay(), "150", "set() raises the pool");
	b->set(100);
	checkStr(b->iconTextDisplay(), "150", "set() never lowers the pool");

	// HT/50 = 2, so the pool drains by exactly 2 -- the fractional branch
	// (Random.Float() < healAmt % 1) is 0 here, but the draw still happens.
	utils::Random::pushGenerator(1234);
	check(b->act(), "AquaHealing::act returns true");
	utils::Random::popGenerator();
	checkEq(h->HP, 92, "act heals gate(1, HT/50, left) = 2");
	checkStr(b->iconTextDisplay(), "148", "act drains the pool by the heal");
	checkNear(b->iconFadePercent(), (150.0f - 148.0f) / 150.0f, 1e-5f,
	          "the fade is (round(1.5*HT) - left) / round(1.5*HT)");

	// extend() is int += float (truncating).
	b->extend(10.5f);
	checkStr(b->iconTextDisplay(), "158", "extend() adds and truncates");

	// No water: the heal block is skipped, but the buff still spends a tick.
	g_level->water[static_cast<size_t>(kCell)] = 0;
	h->HP = 50;
	b->act();
	checkEq(h->HP, 50, "no water: no healing");
	checkStr(b->iconTextDisplay(), "158", "no water: the pool is untouched");

	// Flying: same pause.
	g_level->water[static_cast<size_t>(kCell)] = 1;
	h->flying = true;
	b->act();
	checkEq(h->HP, 50, "flying: no healing");
	h->flying = false;

	// At full HP: same pause.
	h->HP = h->HT;
	b->act();
	checkEq(h->HP, 100, "at full HP: no healing");

	// Zero pool: the next act detaches.
	b->detach();
	check(h->buff(kAquaHealing) == nullptr, "AquaHealing detaches");
	const spd::Ref<elixirs::ElixirOfAquaticRejuvenation::AquaHealing> zero =
		spd::makeRef<elixirs::ElixirOfAquaticRejuvenation::AquaHealing>();
	check(zero->attachTo(*h), "the zero-pool buff attaches");
	zero->act();
	check(h->buff(kAquaHealing) == nullptr, "left <= 0 detaches the buff");

	resetWorld();
}

// ---------------------------------------------------------------------------
// HTBoost: boost math and level countdown
// ---------------------------------------------------------------------------

void testHTBoost() {
	openLevel();
	const spd::Ref<hero::Hero> h = makeHero();
	h->lvl = 10;

	checkEq(elixirs::ElixirOfMight::HTBoost::boost(20), 5,
	        "static boost(20) = round(4 + 1)");
	checkEq(elixirs::ElixirOfMight::HTBoost::boost(100), 9,
	        "static boost(100) = round(4 + 5)");

	const spd::Ref<elixirs::ElixirOfMight::HTBoost> b =
		spd::makeRef<elixirs::ElixirOfMight::HTBoost>();
	check(b->attachTo(*h), "HTBoost attaches");
	b->reset();
	// lvl 10 -> boost(65) = round(4 + 3.25) = 7; round(5 * 7 / 5) = 7.
	checkEq(b->boost(), 7, "instance boost is round(left*boost(15+5*lvl)/5)");
	checkNear(b->iconFadePercent(), 0.0f, 0.0f, "a fresh boost has no fade");
	check(b->desc().contains("Current boost amount: 7."),
	      "desc carries the boost");
	check(b->desc().contains("Levels remaining: 5."),
	      "desc carries the levels left");

	b->onLevelUp();
	checkStr(b->iconTextDisplay(), "4", "onLevelUp decrements");
	// round(4 * 7 / 5) = round(5.6) = 6.
	checkEq(b->boost(), 6, "the boost scales with the levels left");
	checkNear(b->iconFadePercent(), 1.0f / 5.0f, 1e-6f, "one level spent");

	for (int i = 0; i < 4; ++i) b->onLevelUp();
	check(h->buff(kHTBoost) == nullptr,
	      "the fifth onLevelUp detaches the boost");

	// desc() prefers Dungeon.hero's HT, else 20.
	const spd::Ref<elixirs::ElixirOfMight> e =
		spd::makeRef<elixirs::ElixirOfMight>();
	check(e->desc().contains("5"), "desc with no hero uses HT 20");
	spdn::Dungeon::hero = h;
	h->HT = 100;
	check(e->desc().contains("9"), "desc with a hero uses its HT");
	spdn::Dungeon::hero = nullptr;

	resetWorld();
}

// ---------------------------------------------------------------------------
// HoneyedHealing::shatter
// ---------------------------------------------------------------------------

void testHoneyedShatter() {
	{
		// The healing part: the hero on the cell is cured and healed.
		openLevel();
		const spd::Ref<hero::Hero> h = makeHero();
		h->HT = 100;
		h->HP = 50;
		actors::Actor::add(h);
		const spd::Ref<buffs::Poison> poison = spd::makeRef<buffs::Poison>();
		// Same null-sprite quirk as above: attached despite the false return.
		poison->attachTo(*h);
		check(h->buff(kPoison) != nullptr, "seed Poison for shatter");

		const spd::Ref<elixirs::ElixirOfHoneyedHealing> e =
			spd::makeRef<elixirs::ElixirOfHoneyedHealing>();
		e->shatter(kCell);
		check(h->buff(kPoison) == nullptr, "shatter cures the char on the cell");
		check(h->buff(kHealing) != nullptr, "shatter heals the char");
	}
	{
		// The Bee part: an enemy bee is pacified when curUser differs.
		openLevel();
		const spd::Ref<hero::Hero> h = makeHero();
		h->pos = kCell - 1;
		h->alignment = actors::Char::Alignment::NEUTRAL;
		actors::Actor::add(h);

		const spd::Ref<actors::mobs::Bee> bee =
			spd::makeRef<actors::mobs::Bee>();
		bee->pos = kCell;
		bee->alignment = actors::Char::Alignment::ENEMY;
		bee->setPotInfo(kCell, h.get());
		actors::Actor::add(bee);
		check(std::strcmp(actors::Actor::findChar(kCell)->javaClassName(),
		                  kBee) == 0,
		      "the Bee occupies the cell");

		HoneyedProbe::setCurUser(h.get());
		const spd::Ref<elixirs::ElixirOfHoneyedHealing> e =
			spd::makeRef<elixirs::ElixirOfHoneyedHealing>();
		e->shatter(kCell);
		check(bee->alignment == actors::Char::Alignment::ALLY,
		      "shatter pacifies an enemy Bee");
		checkEq(bee->potPos(), -1, "the pacified Bee loses its pot position");
		checkEq(bee->potHolderID(), -1, "the pacified Bee loses its holder");

		// Same alignment: the Bee is left alone.
		bee->alignment = actors::Char::Alignment::ENEMY;
		bee->setPotInfo(kCell, h.get());
		h->alignment = actors::Char::Alignment::ENEMY;
		e->shatter(kCell);
		check(bee->alignment == actors::Char::Alignment::ENEMY,
		      "an already-matching Bee is not pacified");
		checkEq(bee->potPos(), kCell, "and keeps its pot position");

		HoneyedProbe::setCurUser(nullptr);
	}
	resetWorld();
}

// ---------------------------------------------------------------------------
// FeatherBuff::processFall
// ---------------------------------------------------------------------------

void testFeatherProcessFall() {
	openLevel();
	const spd::Ref<hero::Hero> h = makeHero();
	const spd::Ref<elixirs::ElixirOfFeatherFall::FeatherBuff> b =
		actors::buffs::Buff::append<elixirs::ElixirOfFeatherFall::FeatherBuff>(
			h, kFeatherBuff,
			elixirs::ElixirOfFeatherFall::FeatherBuff::DURATION);
	check(h->buff(kFeatherBuff) != nullptr, "FeatherBuff is attached");

	// processFall spends -10: 50 -> 40, so the buff survives and its fade
	// moves from 0 to (50 - 41)/50.
	b->processFall();
	check(h->buff(kFeatherBuff) != nullptr,
	      "processFall keeps the buff while cooldown > 0");
	checkNear(b->iconFadePercent(), (50.0f - 41.0f) / 50.0f, 1e-5f,
	          "the fade follows visualcooldown");

	// 40 -> 30 -> 20 -> 10 -> 0: the fifth fall detaches it.
	for (int i = 0; i < 4; ++i) b->processFall();
	check(h->buff(kFeatherBuff) == nullptr,
	      "processFall detaches at zero cooldown");

	resetWorld();
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------

void testElixirBundles() {
	for (const ElixirCase& c : kElixirs) {
		const spd::Ref<elixirs::Elixir> e = c.make();
		e->quantity(2);
		e->level(1);
		e->levelKnown = true;
		e->cursed = true;
		e->cursedKnown = true;

		spd::Bundle b;
		e->storeInBundle(b);
		const std::vector<std::string> want = {
			"quantity", "level", "levelKnown", "cursed", "cursedKnown",
			"kept_lost"};
		check(b.getKeys() == want, "save keys and order are Item's");

		const spd::Ref<elixirs::Elixir> restored = c.make();
		restored->restoreFromBundle(b);
		checkEq(restored->quantity(), 2, "restored quantity");
		checkEq(restored->level(), 1, "restored level");
		check(restored->levelKnown, "restored levelKnown");
		check(restored->cursed, "restored cursed");
		check(restored->cursedKnown, "restored cursedKnown");
		check(restored->unique == c.unique, "restored unique");
	}
}

void testNestedBuffBundles() {
	{
		const spd::Ref<elixirs::ElixirOfAquaticRejuvenation::AquaHealing> b =
			spd::makeRef<elixirs::ElixirOfAquaticRejuvenation::AquaHealing>();
		b->set(120);
		spd::Bundle saved;
		b->storeInBundle(saved);
		const std::vector<std::string> want = {"time", "id", "left"};
		check(saved.getKeys() == want,
		      "AquaHealing keys: Actor's time/id then left");

		const spd::Ref<elixirs::ElixirOfAquaticRejuvenation::AquaHealing> r =
			spd::makeRef<elixirs::ElixirOfAquaticRejuvenation::AquaHealing>();
		r->restoreFromBundle(saved);
		checkStr(r->iconTextDisplay(), "120", "AquaHealing restores left");
	}
	{
		const spd::Ref<elixirs::ElixirOfMight::HTBoost> b =
			spd::makeRef<elixirs::ElixirOfMight::HTBoost>();
		b->reset();
		b->mnemonicExtended = true;
		spd::Bundle saved;
		b->storeInBundle(saved);
		const std::vector<std::string> want = {
			"time", "id", "mnemonic_extended", "left"};
		check(saved.getKeys() == want,
		      "HTBoost keys: time/id, the mnemonic flag, then left");

		const spd::Ref<elixirs::ElixirOfMight::HTBoost> r =
			spd::makeRef<elixirs::ElixirOfMight::HTBoost>();
		r->restoreFromBundle(saved);
		checkStr(r->iconTextDisplay(), "5", "HTBoost restores left");
		check(r->mnemonicExtended, "HTBoost restores the mnemonic flag");
	}
	{
		const spd::Ref<elixirs::ElixirOfFeatherFall::FeatherBuff> b =
			spd::makeRef<elixirs::ElixirOfFeatherFall::FeatherBuff>();
		spd::Bundle saved;
		b->storeInBundle(saved);
		const std::vector<std::string> want = {"time", "id"};
		check(saved.getKeys() == want,
		      "FeatherBuff has no keys beyond Actor's");

		const spd::Ref<elixirs::ElixirOfFeatherFall::FeatherBuff> r =
			spd::makeRef<elixirs::ElixirOfFeatherFall::FeatherBuff>();
		r->restoreFromBundle(saved);
		checkStr(spd::String(r->javaClassName()), kFeatherBuff,
		         "FeatherBuff restores its class");
	}
}

}  // namespace

int main() {
	// The generated registry is stale for this batch; see the file header.
	RegistryScope registry;

	testElixirIdentity();
	testNestedBuffIdentity();
	testInitializers();
	testApplyBuffs();
	testAquaHealing();
	testHTBoost();
	testHoneyedShatter();
	testFeatherProcessFall();
	testElixirBundles();
	testNestedBuffBundles();

	resetWorld();

	if (g_failures == 0) {
		std::printf("test_wave30_elixirs: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave30_elixirs: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
