// Unit tests for items.armor.curses (the eight Armor.Glyph curses).
//
// WHAT THIS PINS:
//  1. Identity for all eight: the JVM binary name, the isInstanceOf chain
//     Curse -> Armor$Glyph, curse() == true, the Messages chain
//     Curse -> Armor$Glyph -> Object, and that name()/desc() resolve.
//  2. Registry: every curse is registered under its '$'-free binary name and
//     newInstance() builds the same C++ class.
//  3. Bundle round trips: putBundlable/get restores each curse through the
//     registry.
//  4. The ported proc behaviour, with a seeded Random:
//     AntiEntropy (ignite on dry land, nothing on water), Corrosion (Ooze on
//     every occupied neighbour), Displacement (teleport + zero damage),
//     Metabolism (non-hero is untouched), Multiplicity (spawns a duplicate,
//     duplicate() resets HP/pos and nulls a Thief's stolen item), Stench
//     (ToxicGas seeded for 250) and Bulk::speedBoost (the door multiplier).
//     Overgrowth's chance gate is exercised on its no-proc side only: the
//     random plant's activate() is outside this test's scope.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Thief.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/AntiEntropy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Bulk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Corrosion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Displacement.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Metabolism.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Multiplicity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Overgrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Stench.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace armor_ns = spdn::items::armor;
namespace curses = armor_ns::curses;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace buffs = actors::buffs;
namespace levels = spdn::levels;
namespace items = spdn::items;
namespace messages = spdn::messages;
using Random = spd::game::com::watabou::utils::Random;

const char* const kGlyph =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor$Glyph";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kRat =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat";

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
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n",
		             what.c_str(), got, want);
		++g_failures;
	}
}

// The smallest concrete Level: Level is abstract in Java too
// (build/createMobs/createItems are abstract).
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testarmorcurses.TestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Dungeon.hero as a Char: a live run installs this provider in
// Dungeon::newGame(), and code reached by the curses (Mob::onAdd and friends)
// asks for the hero through Dungeon::heroChar(). This test builds its hero
// directly, so it installs the same seam (test_game_scene.cpp's pattern).
actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// Dungeon.hero is the empty Hero the armour curses need for Java's
// genericProcChanceMultiplier (it dereferences Dungeon.hero.alignment);
// without a ring or aura its value is exactly 1, so the seeded proc draws
// below are unchanged. The hero-as-Char provider is installed with it and
// cleared in the destructor.
class TestEnv {
public:
	explicit TestEnv(int size = 8) : size_(size) {
		spdn::Dungeon::hero = spd::makeRef<actors::hero::Hero>();
		spdn::Dungeon::setHeroCharProvider(&heroAsChar);
		actors::Actor::clear();
		Random::resetGenerators();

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
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		Random::resetGenerators();
	}

	TestEnv(const TestEnv&) = delete;
	TestEnv& operator=(const TestEnv&) = delete;

	int cell(int x, int y) const { return y * size_ + x; }

	spd::Ref<TestLevel> level;

private:
	int size_;
};

spd::Ref<mobs::Rat> makeRat(int pos) {
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = pos;
	actors::Actor::add(rat);
	return rat;
}

// The first float Random produces from a generator seeded with `seed`. The
// search below re-pushes the same seed, so proc() sees exactly this draw.
bool firstFloatBelow(int64_t seed, float threshold) {
	Random::pushGenerator(seed);
	const float f = Random::Float();
	Random::popGenerator();
	return f < threshold;
}

int64_t findSeedFirstFloatBelow(float threshold) {
	for (int64_t seed = 0; seed < 200000; ++seed) {
		if (firstFloatBelow(seed, threshold)) return seed;
	}
	return -1;
}

int64_t findSeedFirstFloatAtLeast(float threshold) {
	for (int64_t seed = 0; seed < 200000; ++seed) {
		if (!firstFloatBelow(seed, threshold)) return seed;
	}
	return -1;
}

// ---------------------------------------------------------------------------
// Identity + Messages
// ---------------------------------------------------------------------------

struct GlyphCase {
	const char* name;
	const char* suffix;  // "... of <suffix>"
	spd::Ref<armor_ns::Armor::Glyph> glyph;
};

std::vector<GlyphCase> allCurses() {
	std::vector<GlyphCase> out;
	out.push_back({"com.shatteredpixel.shatteredpixeldungeon.items.armor."
	               "curses.AntiEntropy",
	               "anti-entropy", spd::makeRef<curses::AntiEntropy>()});
	out.push_back({"com.shatteredpixel.shatteredpixeldungeon.items.armor."
	               "curses.Bulk",
	               "bulk", spd::makeRef<curses::Bulk>()});
	out.push_back({"com.shatteredpixel.shatteredpixeldungeon.items.armor."
	               "curses.Corrosion",
	               "corrosion", spd::makeRef<curses::Corrosion>()});
	out.push_back({"com.shatteredpixel.shatteredpixeldungeon.items.armor."
	               "curses.Displacement",
	               "displacement", spd::makeRef<curses::Displacement>()});
	out.push_back({"com.shatteredpixel.shatteredpixeldungeon.items.armor."
	               "curses.Metabolism",
	               "metabolism", spd::makeRef<curses::Metabolism>()});
	out.push_back({"com.shatteredpixel.shatteredpixeldungeon.items.armor."
	               "curses.Multiplicity",
	               "multiplicity", spd::makeRef<curses::Multiplicity>()});
	out.push_back({"com.shatteredpixel.shatteredpixeldungeon.items.armor."
	               "curses.Overgrowth",
	               "overgrowth", spd::makeRef<curses::Overgrowth>()});
	out.push_back({"com.shatteredpixel.shatteredpixeldungeon.items.armor."
	               "curses.Stench",
	               "stench", spd::makeRef<curses::Stench>()});
	return out;
}

void testIdentity() {
	for (const GlyphCase& c : allCurses()) {
		const std::string ctx = c.name;
		check(std::strcmp(c.glyph->javaClassName(), c.name) == 0,
		      ctx + ": javaClassName");
		check(c.glyph->isInstanceOf(c.name), ctx + ": isInstanceOf itself");
		check(c.glyph->isInstanceOf(kGlyph), ctx + ": isInstanceOf Glyph");
		check(!c.glyph->isInstanceOf(
		          "com.shatteredpixel.shatteredpixeldungeon.items.Item"),
		      ctx + ": a Glyph is not an Item");
		check(c.glyph->curse(), ctx + ": curse() is true");

		const messages::MessageClass* mc = c.glyph->messageClass();
		check(mc != nullptr, ctx + ": messageClass non-null");
		if (mc != nullptr) {
			check(std::strcmp(mc->name, c.name) == 0, ctx + ": chain self");
			mc = mc->superclass;
		}
		if (mc != nullptr) {
			check(std::strcmp(mc->name, kGlyph) == 0, ctx + ": chain Glyph");
			mc = mc->superclass;
		}
		if (mc != nullptr) {
			check(std::strcmp(mc->name, "java.lang.Object") == 0,
			      ctx + ": chain Object");
			check(mc->superclass == nullptr, ctx + ": Object ends the chain");
		}

		const std::string named =
			c.glyph->name(spd::String("cloth armor")).str();
		check(named.find(c.suffix) != std::string::npos,
		      ctx + ": name() resolves (got \"" + named + "\")");
		const std::string desc = c.glyph->desc().str();
		check(!desc.empty() &&
		          desc != messages::Messages::NO_TEXT_FOUND,
		      ctx + ": desc() resolves");
	}
}

// ---------------------------------------------------------------------------
// Registry + Bundle round trips
// ---------------------------------------------------------------------------

void testRegistryAndBundle() {
	for (const GlyphCase& c : allCurses()) {
		const std::string ctx = c.name;
		check(spd::findClass(c.name) != nullptr,
		      ctx + ": registered in the class registry");

		const std::unique_ptr<spd::Bundlable> fresh(
			spd::newInstance(c.name));
		check(fresh != nullptr, ctx + ": newInstance");
		if (fresh != nullptr) {
			check(std::strcmp(fresh->javaClassName(), c.name) == 0,
			      ctx + ": newInstance class");
		}

		spd::Bundle bundle;
		bundle.putBundlable("glyph", c.glyph.get());
		const std::unique_ptr<spd::Bundlable> restored(bundle.get("glyph"));
		check(restored != nullptr, ctx + ": Bundle.get restores");
		if (restored != nullptr) {
			check(std::strcmp(restored->javaClassName(), c.name) == 0,
			      ctx + ": restored class");
		}
	}
}

// ---------------------------------------------------------------------------
// AntiEntropy
// ---------------------------------------------------------------------------

void testAntiEntropy() {
	TestEnv env;
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	const spd::Ref<curses::AntiEntropy> glyph =
		spd::makeRef<curses::AntiEntropy>();
	const spd::Ref<mobs::Rat> attacker = makeRat(env.cell(1, 1));
	const spd::Ref<mobs::Rat> defender = makeRat(env.cell(4, 4));

	const int64_t seed = findSeedFirstFloatBelow(1.0f / 8.0f);
	check(seed >= 0, "AntiEntropy: found a proc seed");
	if (seed < 0) return;

	Random::pushGenerator(seed);
	const int rc = glyph->proc(*armor, *attacker, *defender, 37);
	Random::popGenerator();

	checkEq(rc, 37, "AntiEntropy returns the damage unchanged");
	check(defender->buff(kBurning) != nullptr,
	      "AntiEntropy ignites the defender on dry land");

	// Water: the Burning branch is skipped.
	const spd::Ref<mobs::Rat> wet = makeRat(env.cell(3, 3));
	env.level->water[static_cast<size_t>(wet->pos)] = 1;
	Random::pushGenerator(seed);
	glyph->proc(*armor, *attacker, *wet, 37);
	Random::popGenerator();
	check(wet->buff(kBurning) == nullptr,
	      "AntiEntropy does not ignite on water");
}

// ---------------------------------------------------------------------------
// Bulk
// ---------------------------------------------------------------------------

void testBulk() {
	TestEnv env;
	const spd::Ref<mobs::Rat> owner = makeRat(env.cell(4, 4));

	check(std::fabs(curses::Bulk::speedBoost(*owner, -1) - 1.0f) < 1e-6f,
	      "Bulk: level -1 has no boost");

	env.level->map[static_cast<size_t>(owner->pos)] = levels::Terrain::EMPTY;
	check(std::fabs(curses::Bulk::speedBoost(*owner, 0) - 1.0f) < 1e-6f,
	      "Bulk: off a door has no boost");

	env.level->map[static_cast<size_t>(owner->pos)] = levels::Terrain::DOOR;
	check(std::fabs(curses::Bulk::speedBoost(*owner, 0) - 1.0f / 3.0f) <
	          1e-6f,
	      "Bulk: on a closed door slows to 1/3");

	env.level->map[static_cast<size_t>(owner->pos)] =
		levels::Terrain::OPEN_DOOR;
	check(std::fabs(curses::Bulk::speedBoost(*owner, 0) - 1.0f / 3.0f) <
	          1e-6f,
	      "Bulk: on an open door slows to 1/3");
}

// ---------------------------------------------------------------------------
// Corrosion
// ---------------------------------------------------------------------------

void testCorrosion() {
	TestEnv env;
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	const spd::Ref<curses::Corrosion> glyph =
		spd::makeRef<curses::Corrosion>();
	const spd::Ref<mobs::Rat> attacker = makeRat(env.cell(1, 1));
	const spd::Ref<mobs::Rat> defender = makeRat(env.cell(4, 4));
	const spd::Ref<mobs::Rat> neighbour = makeRat(env.cell(5, 4));
	const spd::Ref<mobs::Rat> farAway = makeRat(env.cell(1, 6));

	const int64_t seed = findSeedFirstFloatBelow(1.0f / 10.0f);
	check(seed >= 0, "Corrosion: found a proc seed");
	if (seed < 0) return;

	Random::pushGenerator(seed);
	const int rc = glyph->proc(*armor, *attacker, *defender, 12);
	Random::popGenerator();

	checkEq(rc, 12, "Corrosion returns the damage unchanged");
	check(defender->buff(kOoze) != nullptr,
	      "Corrosion oozes the defender's own cell");
	check(neighbour->buff(kOoze) != nullptr,
	      "Corrosion oozes an adjacent char");
	check(farAway->buff(kOoze) == nullptr,
	      "Corrosion leaves a non-neighbour alone");
}

// ---------------------------------------------------------------------------
// Displacement
// ---------------------------------------------------------------------------

void testDisplacement() {
	TestEnv env;
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	const spd::Ref<curses::Displacement> glyph =
		spd::makeRef<curses::Displacement>();
	const spd::Ref<mobs::Rat> attacker = makeRat(env.cell(1, 1));
	const spd::Ref<mobs::Rat> defender = makeRat(env.cell(4, 4));

	const int64_t seed = findSeedFirstFloatBelow(1.0f / 20.0f);
	check(seed >= 0, "Displacement: found a proc seed");
	if (seed < 0) return;

	const int oldPos = defender->pos;
	Random::pushGenerator(seed);
	const int rc = glyph->proc(*armor, *attacker, *defender, 44);
	Random::popGenerator();

	checkEq(rc, 0, "Displacement zeroes the damage when it procs");
	check(defender->pos != oldPos, "Displacement teleports the defender");
}

// ---------------------------------------------------------------------------
// Metabolism
// ---------------------------------------------------------------------------

void testMetabolism() {
	TestEnv env;
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	const spd::Ref<curses::Metabolism> glyph =
		spd::makeRef<curses::Metabolism>();
	const spd::Ref<mobs::Rat> attacker = makeRat(env.cell(1, 1));
	const spd::Ref<mobs::Rat> defender = makeRat(env.cell(4, 4));
	defender->HP = defender->HT - 5;

	const int64_t seed = findSeedFirstFloatBelow(1.0f / 6.0f);
	check(seed >= 0, "Metabolism: found a proc seed");
	if (seed < 0) return;

	Random::pushGenerator(seed);
	const int rc = glyph->proc(*armor, *attacker, *defender, 23);
	Random::popGenerator();

	checkEq(rc, 23, "Metabolism returns the damage unchanged");
	checkEq(defender->HP, defender->HT - 5,
	        "Metabolism does not heal a non-hero (Hunger is unported)");
}

// ---------------------------------------------------------------------------
// Multiplicity
// ---------------------------------------------------------------------------

void testMultiplicity() {
	TestEnv env;
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	const spd::Ref<curses::Multiplicity> glyph =
		spd::makeRef<curses::Multiplicity>();
	const spd::Ref<mobs::Rat> attacker = makeRat(env.cell(1, 1));
	const spd::Ref<mobs::Rat> defender = makeRat(env.cell(4, 4));

	const size_t before = actors::Actor::chars().size();
	const int64_t seed = findSeedFirstFloatBelow(1.0f / 20.0f);
	check(seed >= 0, "Multiplicity: found a proc seed");
	if (seed < 0) return;

	Random::pushGenerator(seed);
	const int rc = glyph->proc(*armor, *attacker, *defender, 61);
	Random::popGenerator();

	checkEq(rc, 61, "Multiplicity returns the damage unchanged");
	checkEq(static_cast<long long>(actors::Actor::chars().size()),
	        static_cast<long long>(before + 1),
	        "Multiplicity adds exactly one duplicate");

	// duplicate(Mob) directly: HP reset, pos reset, class preserved.
	TestEnv dupEnv;
	const spd::Ref<mobs::Rat> rat = makeRat(dupEnv.cell(2, 2));
	rat->HP = rat->HT - 3;
	const spd::Ref<mobs::Mob> clone =
		curses::Multiplicity::duplicate(*rat);
	check(clone != nullptr, "Multiplicity::duplicate returns a mob");
	if (clone != nullptr) {
		check(clone.get() != rat.get(), "duplicate is a new instance");
		check(std::strcmp(clone->javaClassName(), kRat) == 0,
		      "duplicate preserves the class");
		checkEq(clone->HP, clone->HT, "duplicate restores HP to HT");
		checkEq(clone->pos, 0, "duplicate resets pos to 0");
	}

	// A Thief's stolen item is not duplicated.
	const spd::Ref<mobs::Thief> thief = spd::makeRef<mobs::Thief>();
	thief->pos = dupEnv.cell(3, 3);
	thief->item = spd::makeRef<items::Gold>();
	const spd::Ref<mobs::Mob> thiefClone =
		curses::Multiplicity::duplicate(*thief);
	check(thiefClone != nullptr, "duplicate of a Thief");
	if (thiefClone != nullptr) {
		check(static_cast<mobs::Thief*>(thiefClone.get())->item == nullptr,
		      "duplicate drops a Thief's stolen item");
	}
}

// ---------------------------------------------------------------------------
// Overgrowth
// ---------------------------------------------------------------------------

void testOvergrowth() {
	TestEnv env;
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	const spd::Ref<curses::Overgrowth> glyph =
		spd::makeRef<curses::Overgrowth>();
	const spd::Ref<mobs::Rat> attacker = makeRat(env.cell(1, 1));
	const spd::Ref<mobs::Rat> defender = makeRat(env.cell(4, 4));

	// The no-proc side only: a triggered plant's activate() is outside this
	// test's scope (and many plants need buffs Wave 28A owns).
	const int64_t seed = findSeedFirstFloatAtLeast(1.0f / 20.0f);
	check(seed >= 0, "Overgrowth: found a no-proc seed");
	if (seed < 0) return;

	Random::pushGenerator(seed);
	const int rc = glyph->proc(*armor, *attacker, *defender, 8);
	Random::popGenerator();

	checkEq(rc, 8, "Overgrowth returns the damage unchanged");
}

// ---------------------------------------------------------------------------
// Stench
// ---------------------------------------------------------------------------

void testStench() {
	TestEnv env;
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	const spd::Ref<curses::Stench> glyph = spd::makeRef<curses::Stench>();
	const spd::Ref<mobs::Rat> attacker = makeRat(env.cell(1, 1));
	const spd::Ref<mobs::Rat> defender = makeRat(env.cell(4, 4));

	const int64_t seed = findSeedFirstFloatBelow(1.0f / 8.0f);
	check(seed >= 0, "Stench: found a proc seed");
	if (seed < 0) return;

	Random::pushGenerator(seed);
	const int rc = glyph->proc(*armor, *attacker, *defender, 99);
	Random::popGenerator();

	checkEq(rc, 99, "Stench returns the damage unchanged");
	const spd::Class* const toxic = spd::findClass(kToxicGas);
	check(toxic != nullptr, "Stench: ToxicGas is registered");
	if (toxic != nullptr) {
		check(env.level->blobs.get(toxic) != nullptr,
		      "Stench seeds a ToxicGas blob");
		checkEq(actors::blobs::Blob::volumeAt(defender->pos, toxic), 250,
		        "Stench seeds 250 volume");
	}
}

}  // namespace

int main() {
	testIdentity();
	testRegistryAndBundle();
	testAntiEntropy();
	testBulk();
	testCorrosion();
	testDisplacement();
	testMetabolism();
	testMultiplicity();
	testOvergrowth();
	testStench();

	if (g_failures == 0) {
		std::printf("test_armor_curses: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_armor_curses: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
