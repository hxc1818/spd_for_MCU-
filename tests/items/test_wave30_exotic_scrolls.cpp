// Unit tests for the Wave 30B exotic-scroll batch
// (src/game/.../items/scrolls/exotic/ScrollOf*.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity + registry for all twelve ports: JVM binary name, newInstance(),
//     isInstanceOf chain ExoticScroll -> Scroll -> Item, Messages chain.
//  2. ScrollOfAntiMagic: reading puts MagicImmune on the reader.
//  3. ScrollOfChallenge + ChallengeArena: the mob beckon, the arena cell set,
//     left = 100, extend()'s int narrowing, act()'s countdown/detach, and the
//     arena_positions/left Bundle keys.
//  4. ScrollOfDivination: the weighted identify loop over the test seam's
//     unknown pools (a potion, a scroll and a ring become known).
//  5. ScrollOfDread: FOV non-allies get Dread(object=reader); Dread-immune
//     ones get Terror instead; allies and out-of-FOV mobs get nothing.
//  6. ScrollOfEnchantment: unique/talentFactor, enchantable(), the
//     identify-on-use bookkeeping through the selector hook.
//  7. ScrollOfForesight: reading puts Foresight on the reader.
//  8. ScrollOfMetamorphosis: talentFactor, the choose hook bookkeeping, and
//     onMetamorph's talent tail with Dungeon.hero installed (provider too).
//  9. ScrollOfMysticalEnergy: ArtifactRecharge 30 turns on the reader.
// 10. ScrollOfPassage: a locked level closes the interfloor gate (no abort).
// 11. ScrollOfPsionicBlast: FOV mobs take the blast, survivors are blinded,
//     the reader is damaged/blinded/weak, Dungeon.observe() runs.
// 12. ScrollOfSirensSong + Enthralled: the cell targeter's charm fan-out, the
//     immune-target Charm branch, the cancel paths, and Enthralled identity.
// 13. Fatal paths (subprocess, like tests/items/test_exotic_scroll.cpp): the
//     documented loud refusals abort instead of silently doing nothing.
//
// All actors stand on INTERIOR cells of a 9x9 map (x,y in [1..7]). Items are
// constructed with spd::makeRef<T>() whenever setCurrent() may run (Item's
// selfRef requires shared ownership). Plain checks and a nonzero exit: no
// gtest, no exceptions, no RTTI.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArtifactRecharge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Dread.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Foresight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicImmune.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfAntiMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfDivination.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfDread.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfEnchantment.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfForesight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMetamorphosis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMysticalEnergy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfPassage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfPrismaticImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfPsionicBlast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfSirensSong.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

// Ring.h declares its nested RingBuff twice (an upstream header defect); keep
// this TU warning-free without touching the unowned header.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wredeclared-class-member"
#endif
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/generated_rings.generated.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace hero_ns = actors::hero;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace mobs = actors::mobs;
namespace potions = items::potions;
namespace rings = items::rings;
namespace scrolls = items::scrolls;
namespace exotic = scrolls::exotic;
namespace weapon = items::weapon;

const char* const kExoticScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ExoticScroll";
const char* const kScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.";

const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kForesight =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Foresight";
const char* const kDread =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
const char* const kArtifactRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArtifactRecharge";
const char* const kChallengeArena =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfChallenge$ChallengeArena";
const char* const kEnthralled =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfSirensSong$Enthralled";

const char* const kPotionOfFrost =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost";
const char* const kScrollOfRemoveCurse =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRemoveCurse";
const char* const kRingOfAccuracy =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfAccuracy";

const char* const kExpected[] = {
	"ScrollOfAntiMagic",      "ScrollOfChallenge",
	"ScrollOfDivination",     "ScrollOfDread",
	"ScrollOfEnchantment",    "ScrollOfForesight",
	"ScrollOfMetamorphosis",  "ScrollOfMysticalEnergy",
	"ScrollOfPassage",        "ScrollOfPrismaticImage",
	"ScrollOfPsionicBlast",    "ScrollOfSirensSong",
};
const int kExpectedCount =
	static_cast<int>(sizeof(kExpected) / sizeof(kExpected[0]));

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

void checkEq(long long got, long long want, const std::string& what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what.c_str(),
		             got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, const std::string& what) {
	++g_checks;
	const float diff = got > want ? got - want : want - got;
	if (diff > 0.0001f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what.c_str(),
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level (Level is abstract in Java too).
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.Wave30ExoticTestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A concrete Mob. target is exposed for the beckon checks.
class TestMob : public mobs::Mob {
public:
	using mobs::Mob::target;

	const char* javaClassName() const override {
		return "com.spdtest.Wave30ExoticTestMob";
	}
};

// Item::curUser/curItem are protected statics; this subclass is the only
// place a test can clear them (the same shape wave29 uses).
class CurrentHelper : public scrolls::Scroll {
public:
	static void clear() {
		curUser = nullptr;
		curItem = nullptr;
	}
};

// The probe base for each port's protected identifiedByUse.
class ProbeEnchantment : public exotic::ScrollOfEnchantment {
public:
	static bool identifiedByUseNow() { return identifiedByUse; }
	static void setIdentifiedByUse(bool value) { identifiedByUse = value; }
};

class ProbeMetamorphosis : public exotic::ScrollOfMetamorphosis {
public:
	static bool identifiedByUseNow() { return identifiedByUse; }
	static void setIdentifiedByUse(bool value) { identifiedByUse = value; }
};

class ProbeSirensSong : public exotic::ScrollOfSirensSong {
public:
	static bool identifiedByUseNow() { return identifiedByUse; }
	static void setIdentifiedByUse(bool value) { identifiedByUse = value; }
};

actors::Char* heroCharProvider() {
	return spdn::Dungeon::hero.get();
}

// Installs Dungeon.hero + the char provider for one scope, as the task's
// rules require, and clears both afterwards.
class HeroScope {
public:
	explicit HeroScope(const spd::Ref<hero_ns::Hero>& hero) {
		spdn::Dungeon::hero = hero;
		spdn::Dungeon::setHeroCharProvider(&heroCharProvider);
	}
	~HeroScope() {
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
	}
	HeroScope(const HeroScope&) = delete;
	HeroScope& operator=(const HeroScope&) = delete;
};

int g_observes = 0;
void countObserve() {
	++g_observes;
}

// A Buff whose immunity list the test chooses: Char::immunities is protected,
// so this is how a test makes a mob immune to one class (the same mechanism a
// real buff's immunity initializer uses).
class ImmunityProbe : public buffs::Buff {
public:
	explicit ImmunityProbe(const char* immuneTo) : immuneTo_(immuneTo) {}

	spd::ArrayList<spd::String> immunities() const override {
		spd::ArrayList<spd::String> out;
		out.add(spd::String(immuneTo_));
		return out;
	}

	const char* javaClassName() const override {
		return "com.spdtest.Wave30ImmunityProbe";
	}
	bool isInstanceOf(const char* javaClassName) const override {
		return std::strcmp(javaClassName,
		                   "com.spdtest.Wave30ImmunityProbe") == 0 ||
		       buffs::Buff::isInstanceOf(javaClassName);
	}
	const spdn::messages::MessageClass* messageClass() const override {
		static const spdn::messages::MessageClass kChain{
			"com.spdtest.Wave30ImmunityProbe", buffs::Buff::messageClass()};
		return &kChain;
	}

private:
	const char* immuneTo_;
};

void makeImmune(TestMob& mob, const char* immuneTo) {
	const spd::Ref<ImmunityProbe> probe =
		spd::makeRef<ImmunityProbe>(immuneTo);
	probe->attachTo(mob);
}

int g_selectorCalls = 0;
void countSelectItem(exotic::ScrollOfEnchantment&) {
	++g_selectorCalls;
}

exotic::ScrollOfMetamorphosis* g_chosenScroll = nullptr;
void recordChoose(exotic::ScrollOfMetamorphosis& scroll) {
	g_chosenScroll = &scroll;
}

exotic::ScrollOfSirensSong* g_cellScroll = nullptr;
void recordSelectCell(exotic::ScrollOfSirensSong& scroll) {
	g_cellScroll = &scroll;
}

// A square level of EMPTY terrain with every flag map built. Border cells stay
// solid (Level::buildFlagMaps), so tests use interior cells only.
class TestEnv {
public:
	explicit TestEnv(int size = 9) : size_(size) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::setObserveHookForTest(nullptr);
		spdn::Dungeon::depth = 0;
		CurrentHelper::clear();

		level = spd::makeRef<TestLevel>();
		level->setSize(size_, size_);
		level->map.assign(static_cast<size_t>(size_ * size_),
		                  levels::Terrain::EMPTY);
		level->buildFlagMaps();
		level->heroFOV.assign(static_cast<size_t>(size_ * size_), 0);
		level->visited.assign(static_cast<size_t>(size_ * size_), 0);
		spdn::Dungeon::level = level;
	}

	~TestEnv() {
		CurrentHelper::clear();
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::setObserveHookForTest(nullptr);
		spdn::Dungeon::depth = 0;
	}

	TestEnv(const TestEnv&) = delete;
	TestEnv& operator=(const TestEnv&) = delete;

	int cell(int x, int y) const { return y * size_ + x; }

	void reveal(int pos) {
		level->heroFOV[static_cast<size_t>(pos)] = 1;
	}

	spd::Ref<TestLevel> level;

private:
	int size_;
};

spd::Ref<hero_ns::Hero> makeHero(TestEnv& env, int x, int y) {
	const spd::Ref<hero_ns::Hero> hero = spd::makeRef<hero_ns::Hero>();
	hero->pos = env.cell(x, y);
	return hero;
}

spd::Ref<TestMob> makeMob(TestEnv& env, int x, int y,
                         actors::Char::Alignment alignment) {
	const spd::Ref<TestMob> mob = spd::makeRef<TestMob>();
	mob->pos = env.cell(x, y);
	mob->HP = mob->HT = 100;
	mob->alignment = alignment;
	env.level->mobs.add(mob);
	return mob;
}

// ---------------------------------------------------------------------------
// 1. Identity + registry, all twelve
// ---------------------------------------------------------------------------
void testIdentity() {
	for (const char* name : kExpected) {
		const std::string binary = std::string(kPrefix) + name;
		const std::string ctx = binary;

		check(spd::findClass(binary.c_str()) != nullptr,
		      ctx + ": registry resolves the binary name");
		spd::Bundlable* const raw = spd::newInstance(binary.c_str());
		check(raw != nullptr, ctx + ": newInstance");
		if (raw == nullptr) continue;
		const spd::Ref<exotic::ExoticScroll> scroll(
			static_cast<exotic::ExoticScroll*>(raw));

		check(std::string(scroll->javaClassName()) == binary,
		      ctx + ": javaClassName");
		check(scroll->isInstanceOf(binary.c_str()),
		      ctx + ": isInstanceOf itself");
		check(scroll->isInstanceOf(kExoticScroll),
		      ctx + ": isInstanceOf(ExoticScroll)");
		check(scroll->isInstanceOf(kScroll), ctx + ": isInstanceOf(Scroll)");
		check(scroll->isInstanceOf(kItem), ctx + ": isInstanceOf(Item)");

		const spdn::messages::MessageClass* c = scroll->messageClass();
		check(c != nullptr && std::string(c->name) == binary,
		      ctx + ": Messages chain starts here");
		if (c != nullptr) c = c->superclass;
		check(c != nullptr && std::string(c->name) == kExoticScroll,
		      ctx + ": Messages chain reaches ExoticScroll");
		if (c != nullptr) c = c->superclass;
		check(c != nullptr && std::string(c->name) == kScroll,
		      ctx + ": Messages chain reaches Scroll");
		if (c != nullptr) c = c->superclass;
		check(c != nullptr && std::string(c->name) == kItem,
		      ctx + ": Messages chain reaches Item");
		if (c != nullptr) c = c->superclass;
		check(c != nullptr && std::string(c->name) == "java.lang.Object",
		      ctx + ": Messages chain reaches Object");
	}
}

// ---------------------------------------------------------------------------
// 2. ScrollOfAntiMagic
// ---------------------------------------------------------------------------
void testAntiMagic() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<exotic::ScrollOfAntiMagic> scroll =
		spd::makeRef<exotic::ScrollOfAntiMagic>();
	scroll->setCurrent(hero.get());
	scroll->doRead();

	check(hero->buff(kMagicImmune) != nullptr,
	      "AntiMagic puts MagicImmune on the reader");
	check(scroll->isIdentified(), "AntiMagic identifies itself");
}

// ---------------------------------------------------------------------------
// 3. ScrollOfChallenge + ChallengeArena
// ---------------------------------------------------------------------------
void testChallenge() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 4, 4);
	const spd::Ref<TestMob> mob =
		makeMob(env, 2, 2, actors::Char::Alignment::ENEMY);

	const spd::Ref<exotic::ScrollOfChallenge> scroll =
		spd::makeRef<exotic::ScrollOfChallenge>();
	scroll->setCurrent(hero.get());
	scroll->doRead();

	checkEq(mob->target, hero->pos, "Challenge beckons every mob to the reader");
	check(scroll->isIdentified(), "Challenge identifies itself");

	const spd::Ref<buffs::Buff> arenaBuff = hero->buff(kChallengeArena);
	check(arenaBuff != nullptr, "Challenge attaches ChallengeArena");
	if (arenaBuff == nullptr) return;
	const spd::Ref<exotic::ScrollOfChallenge::ChallengeArena> arena =
		std::static_pointer_cast<exotic::ScrollOfChallenge::ChallengeArena>(
			arenaBuff);

	checkEq(arena->left, 100, "ChallengeArena starts at DURATION");
	check(arena->arenaPositions.contains(hero->pos),
	      "the arena contains the reader's cell");
	check(arena->icon() == 20, "ChallengeArena icon is BuffIndicator.ARMOR");
	check(arena->iconTextDisplay().equals("100"),
	      "ChallengeArena icon text is the remaining turns");
	check(arena->desc().indexOf("100") >= 0,
	      "ChallengeArena desc formats the remaining turns");
	checkNear(arena->iconFadePercent(), 0.0f,
	          "ChallengeArena fade is 0 at full duration");

	arena->extend(2.5f);
	checkEq(arena->left, 102,
	        "extend(2.5) truncates like Java's int += float");

	// Save format: Buff/Actor keys plus the two arena keys.
	spd::Bundle saved;
	arena->storeInBundle(saved);
	check(saved.contains("arena_positions"),
	      "ChallengeArena saves arena_positions");
	check(saved.contains("left"), "ChallengeArena saves left");
	const spd::Ref<exotic::ScrollOfChallenge::ChallengeArena> restored =
		spd::makeRef<exotic::ScrollOfChallenge::ChallengeArena>();
	restored->restoreFromBundle(saved);
	checkEq(restored->left, arena->left, "ChallengeArena left round trips");
	checkEq(restored->arenaPositions.size(), arena->arenaPositions.size(),
	        "ChallengeArena arena_positions round trips");

	// act(): one tick off, then a reader outside the arena detaches it.
	arena->act();
	checkEq(arena->left, 101, "act() ticks the arena down");
	int outside = -1;
	for (int i = 0; i < env.level->length(); ++i) {
		if (!arena->arenaPositions.contains(i)) {
			outside = i;
			break;
		}
	}
	check(outside >= 0, "the arena does not cover the whole level");
	if (outside >= 0) {
		hero->pos = outside;
		arena->act();
		check(hero->buff(kChallengeArena) == nullptr,
		      "act() detaches when the reader leaves the arena");
	}
}

// ---------------------------------------------------------------------------
// 4. ScrollOfDivination
// ---------------------------------------------------------------------------
void testDivination() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);

	exotic::ScrollOfDivination::UnknownPools pools;
	pools.potions.add(kPotionOfFrost);
	pools.scrolls.add(kScrollOfRemoveCurse);
	pools.rings.add(kRingOfAccuracy);

	exotic::ScrollOfDivination::setUnknownPoolsForTest(&pools);
	const spd::Ref<exotic::ScrollOfDivination> scroll =
		spd::makeRef<exotic::ScrollOfDivination>();
	scroll->setCurrent(hero.get());
	scroll->doRead();
	exotic::ScrollOfDivination::setUnknownPoolsForTest(nullptr);

	check(spd::makeRef<potions::PotionOfFrost>()->isKnown(),
	      "Divination identifies the unknown potion");
	check(static_cast<scrolls::Scroll*>(
	          spd::makeRef<scrolls::ScrollOfRemoveCurse>().get())
	          ->isKnown(),
	      "Divination identifies the unknown scroll");
	check(spd::makeRef<rings::RingOfAccuracy>()->isKnown(),
	      "Divination identifies the unknown ring");
	check(scroll->isIdentified(), "Divination identifies itself");
}

// ---------------------------------------------------------------------------
// 5. ScrollOfDread
// ---------------------------------------------------------------------------
void testDread() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<TestMob> seen =
		makeMob(env, 4, 4, actors::Char::Alignment::ENEMY);
	const spd::Ref<TestMob> ally =
		makeMob(env, 5, 5, actors::Char::Alignment::ALLY);
	const spd::Ref<TestMob> unseen =
		makeMob(env, 6, 6, actors::Char::Alignment::ENEMY);
	const spd::Ref<TestMob> immune =
		makeMob(env, 3, 3, actors::Char::Alignment::ENEMY);
	env.reveal(seen->pos);
	env.reveal(ally->pos);
	env.reveal(immune->pos);
	makeImmune(*immune, kDread);

	const spd::Ref<exotic::ScrollOfDread> scroll =
		spd::makeRef<exotic::ScrollOfDread>();
	scroll->setCurrent(hero.get());
	scroll->doRead();

	const spd::Ref<buffs::Buff> dread = seen->buff(kDread);
	check(dread != nullptr, "Dread afflicts a visible non-ally mob");
	if (dread != nullptr) {
		checkEq(static_cast<buffs::Dread*>(dread.get())->object, hero->id(),
		        "Dread points at the reader");
	}
	check(ally->buff(kDread) == nullptr, "Dread leaves allies alone");
	check(unseen->buff(kDread) == nullptr,
	      "Dread skips a mob outside the hero's FOV");

	check(immune->buff(kDread) == nullptr,
	      "a Dread-immune mob is not given Dread");
	const spd::Ref<buffs::Buff> terror = immune->buff(kTerror);
	check(terror != nullptr, "a Dread-immune mob gets Terror instead");
	if (terror != nullptr) {
		checkEq(static_cast<buffs::Terror*>(terror.get())->object,
		        hero->id(), "Terror points at the reader");
	}
	check(scroll->isIdentified(), "Dread identifies itself");
}

// ---------------------------------------------------------------------------
// 6. ScrollOfEnchantment
// ---------------------------------------------------------------------------
void testEnchantment() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);

	const spd::Ref<exotic::ScrollOfEnchantment> scroll =
		spd::makeRef<exotic::ScrollOfEnchantment>();
	check(scroll->unique, "ScrollOfEnchantment is unique");
	checkNear(scroll->talentFactor, 2.0f,
	          "ScrollOfEnchantment talentFactor = 2");

	const spd::Ref<weapon::melee::Dagger> dagger =
		spd::makeRef<weapon::melee::Dagger>();
	const spd::Ref<weapon::SpiritBow> bow = spd::makeRef<weapon::SpiritBow>();
	const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();
	const spd::Ref<scrolls::ScrollOfRemoveCurse> otherScroll =
		spd::makeRef<scrolls::ScrollOfRemoveCurse>();
	check(exotic::ScrollOfEnchantment::enchantable(*dagger),
	      "a weapon is enchantable");
	check(exotic::ScrollOfEnchantment::enchantable(*bow),
	      "a SpiritBow is enchantable even when not upgradable");
	check(!exotic::ScrollOfEnchantment::enchantable(*plain),
	      "a plain item is not enchantable");
	check(!exotic::ScrollOfEnchantment::enchantable(*otherScroll),
	      "a scroll is not enchantable");

	check(scroll->itemSelectable(*dagger),
	      "the selector offers what enchantable() accepts");

	g_selectorCalls = 0;
	exotic::ScrollOfEnchantment::setSelectItemHookForTest(&countSelectItem);
	scroll->setCurrent(hero.get());

	const bool wasKnown = scroll->isKnown();
	scroll->doRead();
	checkEq(g_selectorCalls, 1, "doRead opens the selector once");
	checkEq(ProbeEnchantment::identifiedByUseNow(), wasKnown ? 0 : 1,
	        "doRead sets identifiedByUse exactly when unknown");

	scroll->doRead();
	checkEq(g_selectorCalls, 2, "the second doRead opens it again");

	exotic::ScrollOfEnchantment::setSelectItemHookForTest(nullptr);
	ProbeEnchantment::setIdentifiedByUse(false);
	// A null selection with nothing identified by use is Java's no-op.
	scroll->onSelect(nullptr);
	// Index 2 is outside WndConfirmCancel's switch.
	scroll->onCancelSelected(2);
	check(true, "onSelect(null)/onCancelSelected(2) do not abort");
}

// ---------------------------------------------------------------------------
// 7. ScrollOfForesight
// ---------------------------------------------------------------------------
void testForesight() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<exotic::ScrollOfForesight> scroll =
		spd::makeRef<exotic::ScrollOfForesight>();
	scroll->setCurrent(hero.get());
	scroll->doRead();

	check(hero->buff(kForesight) != nullptr,
	      "Foresight puts Foresight on the reader");
	check(scroll->isIdentified(), "Foresight identifies itself");
}

// ---------------------------------------------------------------------------
// 8. ScrollOfMetamorphosis
// ---------------------------------------------------------------------------
void testMetamorphosis() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);

	const spd::Ref<exotic::ScrollOfMetamorphosis> scroll =
		spd::makeRef<exotic::ScrollOfMetamorphosis>();
	checkNear(scroll->talentFactor, 2.0f,
	          "ScrollOfMetamorphosis talentFactor = 2");

	exotic::ScrollOfMetamorphosis::setChooseHookForTest(&recordChoose);
	g_chosenScroll = nullptr;
	scroll->setCurrent(hero.get());
	const bool wasKnown = scroll->isKnown();
	scroll->doRead();
	check(g_chosenScroll == scroll.get(),
	      "doRead opens the choose window (hook) once");
	checkEq(ProbeMetamorphosis::identifiedByUseNow(), wasKnown ? 0 : 1,
	        "doRead sets identifiedByUse exactly when unknown");
	exotic::ScrollOfMetamorphosis::setChooseHookForTest(nullptr);

	// onMetamorph's talent tail: Dungeon.hero installed (provider too), no
	// points in the talent, so onTalentUpgraded is not called and nothing
	// aborts.
	{
		const HeroScope scope(hero);
		exotic::ScrollOfMetamorphosis::onMetamorph(
			hero_ns::Talent::IRON_WILL, hero_ns::Talent::IRON_WILL);
		checkEq(hero->pointsInTalent(hero_ns::Talent::IRON_WILL), 0,
		        "onMetamorph leaves an unlearned talent alone");
	}
	ProbeMetamorphosis::setIdentifiedByUse(true);
	scroll->onCancelSelected(1);
	check(ProbeMetamorphosis::identifiedByUseNow(),
	      "cancel index 1 keeps identifiedByUse");
	ProbeMetamorphosis::setIdentifiedByUse(false);
}

// ---------------------------------------------------------------------------
// 9. ScrollOfMysticalEnergy
// ---------------------------------------------------------------------------
void testMysticalEnergy() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<exotic::ScrollOfMysticalEnergy> scroll =
		spd::makeRef<exotic::ScrollOfMysticalEnergy>();
	scroll->setCurrent(hero.get());
	scroll->doRead();

	const spd::Ref<buffs::Buff> recharge = hero->buff(kArtifactRecharge);
	check(recharge != nullptr, "MysticalEnergy attaches ArtifactRecharge");
	if (recharge != nullptr) {
		const buffs::ArtifactRecharge* const ar =
			static_cast<buffs::ArtifactRecharge*>(recharge.get());
		checkNear(ar->left(), 30.0f, "ArtifactRecharge is set to 30 turns");
		check(!ar->ignoreHornOfPlenty,
		      "ignoreHornOfPlenty is false, like Java");
	}
	check(scroll->isIdentified(), "MysticalEnergy identifies itself");
}

// ---------------------------------------------------------------------------
// 10. ScrollOfPassage
// ---------------------------------------------------------------------------
void testPassage() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	env.level->locked = true;
	const int32_t depthBefore = spdn::Dungeon::depth;

	const spd::Ref<exotic::ScrollOfPassage> scroll =
		spd::makeRef<exotic::ScrollOfPassage>();
	scroll->setCurrent(hero.get());
	scroll->doRead();

	check(scroll->isIdentified(), "Passage identifies itself on a locked level");
	checkEq(spdn::Dungeon::depth, depthBefore,
	        "a locked level does not change depth");
}

// ---------------------------------------------------------------------------
// 11. ScrollOfPsionicBlast
// ---------------------------------------------------------------------------
void testPsionicBlast() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 1, 1);
	hero->HT = hero->HP = 1000;

	struct Cell {
		int x;
		int y;
	};
	const Cell cells[] = {{2, 2}, {3, 3}, {4, 4}, {5, 5},
	                      {6, 6}, {2, 5}, {5, 2}, {6, 3}};
	std::vector<spd::Ref<TestMob>> mobs;
	for (const Cell& cell : cells) {
		const spd::Ref<TestMob> mob =
			makeMob(env, cell.x, cell.y, actors::Char::Alignment::ENEMY);
		mob->HT = 200;
		mob->HP = 400;
		env.reveal(mob->pos);
		mobs.push_back(mob);
	}

	spdn::Dungeon::setObserveHookForTest(&countObserve);
	g_observes = 0;

	const spd::Ref<exotic::ScrollOfPsionicBlast> scroll =
		spd::makeRef<exotic::ScrollOfPsionicBlast>();
	scroll->setCurrent(hero.get());
	scroll->doRead();

	checkEq(g_observes, 1, "PsionicBlast observes the level once");
	for (const spd::Ref<TestMob>& mob : mobs) {
		check(mob->HP < 400, "PsionicBlast damages a visible mob");
		check(mob->buff(kBlindness) != nullptr,
		      "PsionicBlast blinds a surviving mob");
	}
	check(hero->HP < 1000, "PsionicBlast damages the reader");
	check(hero->buff(kBlindness) != nullptr,
	      "PsionicBlast blinds the reader");
	check(hero->buff(kWeakness) != nullptr,
	      "PsionicBlast weakens the reader");
	check(scroll->isIdentified(), "PsionicBlast identifies itself");
}

// ---------------------------------------------------------------------------
// 12. ScrollOfSirensSong + Enthralled
// ---------------------------------------------------------------------------
void testSirensSong() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<TestMob> first =
		makeMob(env, 4, 4, actors::Char::Alignment::ENEMY);
	const spd::Ref<TestMob> second =
		makeMob(env, 5, 5, actors::Char::Alignment::ENEMY);
	const spd::Ref<TestMob> immune =
		makeMob(env, 3, 4, actors::Char::Alignment::ENEMY);
	env.reveal(first->pos);
	env.reveal(second->pos);
	env.reveal(immune->pos);
	makeImmune(*immune, kEnthralled);
	actors::Actor::add(std::static_pointer_cast<actors::Actor>(first));
	actors::Actor::add(std::static_pointer_cast<actors::Actor>(second));
	actors::Actor::add(std::static_pointer_cast<actors::Actor>(immune));

	const spd::Ref<exotic::ScrollOfSirensSong> scroll =
		spd::makeRef<exotic::ScrollOfSirensSong>();
	scroll->setCurrent(hero.get());

	exotic::ScrollOfSirensSong::setSelectCellHookForTest(&recordSelectCell);
	g_cellScroll = nullptr;
	scroll->doRead();
	check(g_cellScroll == scroll.get(), "doRead opens the cell selector once");
	exotic::ScrollOfSirensSong::setSelectCellHookForTest(nullptr);

	// Enthralled-immune target: Java takes the Charm branch instead.
	ProbeSirensSong::setIdentifiedByUse(true);
	scroll->onCellSelected(std::optional<int32_t>(immune->pos));
	check(immune->buff(kCharm) != nullptr,
	      "an Enthralled-immune target is charmed");
	check(first->buff(kCharm) != nullptr,
	      "other FOV non-allies are charmed");
	check(second->buff(kCharm) != nullptr,
	      "every FOV non-ally is charmed");
	check(!ProbeSirensSong::identifiedByUseNow(),
	      "the targeter clears identifiedByUse");

	// Cancel path: a null cell with a known scroll returns immediately.
	const spd::Ref<TestMob> untouched =
		makeMob(env, 6, 6, actors::Char::Alignment::ENEMY);
	env.reveal(untouched->pos);
	scroll->setKnown();
	scroll->onCellSelected(std::nullopt);
	check(untouched->buff(kCharm) == nullptr,
	      "a null cell on a known scroll does nothing");

	// Enthralled itself: identity + AllyBuff attach flips alignment.
	const spd::Ref<exotic::ScrollOfSirensSong::Enthralled> enthralled =
		spd::makeRef<exotic::ScrollOfSirensSong::Enthralled>();
	check(std::string(enthralled->javaClassName()) == kEnthralled,
	      "Enthralled javaClassName");
	check(enthralled->isInstanceOf(kEnthralled),
	      "Enthralled isInstanceOf itself");
	check(enthralled->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff"),
	      "Enthralled is an AllyBuff");
	check(enthralled->icon() == 21, "Enthralled icon is BuffIndicator.HEART");
	check(enthralled->messageClass() != nullptr,
	      "Enthralled has a Messages chain");

	const spd::Ref<TestMob> victim =
		makeMob(env, 1, 6, actors::Char::Alignment::ENEMY);
	enthralled->attachTo(*victim);
	check(victim->alignment == actors::Char::Alignment::ALLY,
	      "Enthralled turns its target into an ally");
}

// ---------------------------------------------------------------------------
// 13. Fatal paths (subprocess)
// ---------------------------------------------------------------------------
void casePrismaticImageNoPort() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<exotic::ScrollOfPrismaticImage> scroll =
		spd::makeRef<exotic::ScrollOfPrismaticImage>();
	scroll->setCurrent(hero.get());
	scroll->doRead();
}

void caseDivinationNoPools() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<exotic::ScrollOfDivination> scroll =
		spd::makeRef<exotic::ScrollOfDivination>();
	scroll->setCurrent(hero.get());
	scroll->doRead();
}

void casePassageUnlocked() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<exotic::ScrollOfPassage> scroll =
		spd::makeRef<exotic::ScrollOfPassage>();
	scroll->setCurrent(hero.get());
	scroll->doRead();
}

void caseMetamorphosisWindow() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<exotic::ScrollOfMetamorphosis> scroll =
		spd::makeRef<exotic::ScrollOfMetamorphosis>();
	scroll->setCurrent(hero.get());
	scroll->doRead();
}

void caseEnchantmentSelector() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<exotic::ScrollOfEnchantment> scroll =
		spd::makeRef<exotic::ScrollOfEnchantment>();
	scroll->setCurrent(hero.get());
	scroll->doRead();
}

void caseSirensSelector() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<exotic::ScrollOfSirensSong> scroll =
		spd::makeRef<exotic::ScrollOfSirensSong>();
	scroll->setCurrent(hero.get());
	scroll->doRead();
}

void caseSirensEnthrall() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<TestMob> target =
		makeMob(env, 4, 4, actors::Char::Alignment::ENEMY);
	actors::Actor::add(std::static_pointer_cast<actors::Actor>(target));
	const spd::Ref<exotic::ScrollOfSirensSong> scroll =
		spd::makeRef<exotic::ScrollOfSirensSong>();
	scroll->setCurrent(hero.get());
	ProbeSirensSong::setIdentifiedByUse(true);
	scroll->onCellSelected(std::optional<int32_t>(target->pos));
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"prismatic-image", casePrismaticImageNoPort},
	{"divination-no-pools", caseDivinationNoPools},
	{"passage-unlocked", casePassageUnlocked},
	{"metamorphosis-window", caseMetamorphosisWindow},
	{"enchantment-selector", caseEnchantmentSelector},
	{"sirens-selector", caseSirensSelector},
	{"sirens-enthrall", caseSirensEnthrall},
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
		std::string cmd = "\"" + exe + "\" " + c.name;
		int rc = std::system(cmd.c_str());
		bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-24s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	// spd_core is a STATIC library: constructing one object of each class
	// pulls its TU (and registration) into the link. The regular scroll and
	// the potion/ring are the Divination pools' runtime names.
	{
		exotic::ScrollOfAntiMagic antiMagic;
		exotic::ScrollOfChallenge challenge;
		exotic::ScrollOfDivination divination;
		exotic::ScrollOfDread dread;
		exotic::ScrollOfEnchantment enchantment;
		exotic::ScrollOfForesight foresight;
		exotic::ScrollOfMetamorphosis metamorphosis;
		exotic::ScrollOfMysticalEnergy mysticalEnergy;
		exotic::ScrollOfPassage passage;
		exotic::ScrollOfPrismaticImage prismaticImage;
		exotic::ScrollOfPsionicBlast psionicBlast;
		exotic::ScrollOfSirensSong sirensSong;
		scrolls::ScrollOfRemoveCurse removeCurse;
		potions::PotionOfFrost frost;
		rings::RingOfAccuracy accuracy;
		weapon::melee::Dagger dagger;
		(void)antiMagic;
		(void)challenge;
		(void)divination;
		(void)dread;
		(void)enchantment;
		(void)foresight;
		(void)metamorphosis;
		(void)mysticalEnergy;
		(void)passage;
		(void)prismaticImage;
		(void)psionicBlast;
		(void)sirensSong;
		(void)removeCurse;
		(void)frost;
		(void)accuracy;
		(void)dagger;
	}

	checkEq(kExpectedCount, 12, "the family has twelve scrolls");
	testIdentity();
	testAntiMagic();
	testChallenge();
	testDivination();
	testDread();
	testEnchantment();
	testForesight();
	testMetamorphosis();
	testMysticalEnergy();
	testPassage();
	testPsionicBlast();
	testSirensSong();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	const int fatalFailures = runParent(exe);

	if (g_failures == 0 && fatalFailures == 0) {
		std::printf("test_wave30_exotic_scrolls: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave30_exotic_scrolls: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
