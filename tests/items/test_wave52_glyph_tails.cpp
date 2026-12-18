// Wave 52 lane C: armor-glyph tails.
//
// WHAT THIS PINS
//  1. Stone::testingEvasion and Armor::evasionFactor's Stone branch
//     (Armor.java:416-418): a Stone glyph forces the owner's evasion to 0 (a
//     guaranteed hit) -- except while Stone::proc is measuring that evasion,
//     where the real value reaches the accuracy/evasion snapshot.
//  2. GlyphCurseSupport::procChanceMultiplier delegates to the real
//     Armor$Glyph::genericProcChanceMultiplier instead of returning 1.
//  3. The glyph header contract: the inherited Armor$Glyph::procChanceMultiplier
//     is exactly genericProcChanceMultiplier for a concrete glyph.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/AuraOfProtection.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/GlyphCurseSupport.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Flow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Stone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace heroes = actors::hero;
namespace spells = heroes::spells;
namespace armor_ns = spdn::items::armor;
namespace glyphs = armor_ns::glyphs;
namespace curses = armor_ns::curses;
namespace levels = spdn::levels;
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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got > want ? got - want : want - got;
	if (diff > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// The smallest concrete Char; the fields the glyph reads are public.
class TestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave52.TestChar";
	}
	bool act() override { return false; }

	int32_t atkSkill = 10;
	int32_t defSkill = 10;

	int32_t attackSkill(Char* target) override {
		(void)target;
		return atkSkill;
	}
	int32_t defenseSkill(Char* enemy) override {
		(void)enemy;
		return defSkill;
	}
};

// defenseSkill is where a Char asks its armor for the evasion factor; the
// probe records what Armor::evasionFactor returns for the Stone glyph.
class EvasionProbeChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave52.EvasionProbeChar";
	}
	bool act() override { return false; }

	armor_ns::Armor* armor = nullptr;
	float lastFactor = -1.0f;

	int32_t attackSkill(Char* target) override {
		(void)target;
		return 10;
	}
	int32_t defenseSkill(Char* enemy) override {
		(void)enemy;
		if (armor != nullptr) {
			lastFactor = armor->evasionFactor(*this, 10.0f);
		}
		return 10;
	}
};

class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave52.TestLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int i = 0; i < w * h; ++i) {
			map[static_cast<size_t>(i)] = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	utils::Random::resetGenerators();
}

spd::Ref<TestLevel> openLevel() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->open(8, 8);
	spdn::Dungeon::level = level;
	return level;
}

// ---------------------------------------------------------------------------
// 1. Stone::testingEvasion + Armor::evasionFactor's Stone branch.
// ---------------------------------------------------------------------------

void testStoneEvasion() {
	resetWorld();
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	armor->glyph = spd::makeRef<glyphs::Stone>();
	const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();
	const spd::Ref<EvasionProbeChar> defender =
		spd::makeRef<EvasionProbeChar>();
	defender->armor = armor.get();

	check(!glyphs::Stone::testingEvasion(),
	      "Stone is not measuring evasion outside its proc");
	// Not a Hero: evasion 10 survives to the augment tail (NONE -> 0), but
	// the Stone branch returns Java's 0 first.
	checkNear(armor->evasionFactor(*defender, 10.0f), 0.0f,
	          "a Stone glyph forces evasion to 0 (guaranteed hit)");

	openLevel();
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	// CLERIC short-circuits Java's BLESS talent clause.
	hero->heroClass = heroes::HeroClass::CLERIC;
	spdn::Dungeon::hero = hero;

	defender->lastFactor = -1.0f;
	glyphs::Stone glyph;
	(void)glyph.proc(*armor, *attacker, *defender, 5);
	checkNear(defender->lastFactor, 10.0f,
	          "during Stone::proc the real evasion reaches the snapshot");
	check(!glyphs::Stone::testingEvasion(),
	      "Stone::proc restores testing = false");
}

// ---------------------------------------------------------------------------
// 2. GlyphCurseSupport::procChanceMultiplier.
// ---------------------------------------------------------------------------

// A world where genericProcChanceMultiplier's Aura of Protection source can
// apply: a Hero on the level, an ally defender within 2 tiles, no ring.
spd::Ref<heroes::Hero> installHeroWorld(actors::Char& defender) {
	openLevel();
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	spdn::Dungeon::hero = hero;
	defender.alignment = actors::Char::Alignment::ALLY;
	defender.pos = 9;
	hero->pos = 10;
	return hero;
}

void testCurseSupportMultiplier() {
	resetWorld();
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();
	const spd::Ref<heroes::Hero> hero = installHeroWorld(*defender);

	checkNear(curses::support::procChanceMultiplier(*defender), 1.0f,
	          "no ring or aura: the curse support multiplier is 1");

	const spd::Ref<spells::AuraOfProtection::AuraBuff> aura =
		spd::makeRef<spells::AuraOfProtection::AuraBuff>();
	aura->attachTo(*hero);
	checkNear(curses::support::procChanceMultiplier(*defender), 1.25f,
	          "the curse support multiplier delegates to the glyph one");
}

// ---------------------------------------------------------------------------
// 3. Glyph header contract: the inherited procChanceMultiplier.
// ---------------------------------------------------------------------------

void testGlyphProcChanceContract() {
	resetWorld();
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();
	const spd::Ref<heroes::Hero> hero = installHeroWorld(*defender);
	const spd::Ref<spells::AuraOfProtection::AuraBuff> aura =
		spd::makeRef<spells::AuraOfProtection::AuraBuff>();
	aura->attachTo(*hero);

	glyphs::Flow flow;
	checkNear(flow.procChanceMultiplier(*defender),
	          armor_ns::Armor::Glyph::genericProcChanceMultiplier(*defender),
	          "Glyph::procChanceMultiplier is genericProcChanceMultiplier");
	checkNear(flow.procChanceMultiplier(*defender), 1.25f,
	          "the inherited glyph multiplier sees the aura");
}

}  // namespace

int main() {
	testStoneEvasion();
	testCurseSupportMultiplier();
	testGlyphProcChanceContract();

	if (g_failures == 0) {
		std::printf("test_wave52_glyph_tails: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave52_glyph_tails: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
