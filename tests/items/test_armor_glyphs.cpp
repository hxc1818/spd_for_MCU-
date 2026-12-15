// Behaviour tests for the 13 armor glyphs
// (src/game/.../items/armor/glyphs/).
//
// WHAT THIS PINS
//   * registry + identity seams: every glyph resolves by JVM binary name, its
//     Messages chain starts at that name, curse() is false and name()/desc()
//     find their baked text; the three nested Bundlables (Flow$FlowTracker,
//     Viscosity$ViscosityTracker, Viscosity$DeferedDamage) are registered too.
//   * a Bundle round trip through __className for every glyph.
//   * every proc that the current port can reach: the six no-op procs, the
//     proc bodies of the chance-based glyphs (with a test subclass fixing the
//     proc-chance multiplier to 1, because Armor.cpp's
//     genericProcChanceMultiplier is a loud stub for its unported factors),
//     Viscosity's tracker, Thorns' Bleeding and Affection's Charm.
//   * the static hooks at level -1 (the no-glyph contract): Flow::speedBoost
//     and Swiftness::speedBoost return 1, Obfuscation::stealthBoost returns 0,
//     AntiMagic::drRoll returns 0, Camouflage::activate does nothing; and
//     Swiftness' enemy-near path returns 1 without touching the multiplier.
//   * FlowTracker's bundle round trip and Viscosity$DeferedDamage's full
//     extend/act/store/restore/desc/detach behaviour.
//   * a subprocess pin for the procs that cannot run past the frozen
//     multiplier stub (Stone::proc, ViscosityTracker::deferDamage): the child
//     must abort. Re-exec plumbing copied from tests/items/test_items_fatal.cpp.
//
// No gtest: plain checks, a nonzero exit on failure, like every suite here.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "compat/Bundle.h"
#include "compat/compat.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Affection.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/AntiMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Brimstone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Camouflage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Entanglement.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Flow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Obfuscation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Potential.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Repulsion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Stone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Swiftness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Thorns.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Viscosity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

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
namespace armor_ns = spdn::items::armor;
namespace glyphs = armor_ns::glyphs;
namespace levels = spdn::levels;
namespace utils = spd::game::com::watabou::utils;

const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity$"
	"ViscosityTracker";
const char* const kDefered =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity$"
	"DeferedDamage";
const char* const kFlowTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Flow$"
	"FlowTracker";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkInt(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkFloat(float got, float want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Test doubles, in the real game namespaces (the port's convention, see
// tests/combat/CombatFixture.h).
// ---------------------------------------------------------------------------

class GlyphTestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.glyphs.GlyphTestLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int i = 0; i < w * h; i++) {
			map[static_cast<size_t>(i)] = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// The smallest concrete Char; the combat inputs the glyphs read are fields.
class GlyphTestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.glyphs.GlyphTestChar";
	}
	bool act() override { return false; }

	int32_t atkSkill = 0;
	int32_t defSkill = 0;

	int32_t attackSkill(Char* target) override {
		(void)target;
		return atkSkill;
	}
	int32_t defenseSkill(Char* enemy) override {
		(void)enemy;
		return defSkill;
	}
};

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	utils::Random::resetGenerators();
}

spd::Ref<GlyphTestLevel> openLevel() {
	const auto level = spd::makeRef<GlyphTestLevel>();
	level->open(8, 8);
	spdn::Dungeon::level = level;
	return level;
}

// Seeds the generator so that the NEXT Random.Float() is < p. The glyph procs
// draw their chance first, so the test can pick a seed deterministically
// instead of hoping the default one is lucky.
void seedFirstFloatBelow(float p) {
	for (int64_t seed = 1; seed < 100000; ++seed) {
		utils::Random::resetGenerators();
		utils::Random::pushGenerator(seed);
		if (utils::Random::Float() < p) {
			utils::Random::resetGenerators();
			utils::Random::pushGenerator(seed);
			return;
		}
	}
	check(false, "no seed found for the proc chance");
}

// The same, for the branch that must NOT proc.
void seedFirstFloatAtLeast(float p) {
	for (int64_t seed = 1; seed < 100000; ++seed) {
		utils::Random::resetGenerators();
		utils::Random::pushGenerator(seed);
		if (utils::Random::Float() >= p) {
			utils::Random::resetGenerators();
			utils::Random::pushGenerator(seed);
			return;
		}
	}
	check(false, "no seed found for the no-proc chance");
}

// The chance-based glyphs call the inherited procChanceMultiplier, which in
// Armor.cpp refuses loudly for its unported factors (RingOfArcana,
// AuraOfProtection, LifeLink, talent). With none of those in the world the
// Java value is exactly 1, so the test pins the rest of the proc with 1.
class AffectionFixedChance : public glyphs::Affection {
public:
	float procChanceMultiplier(actors::Char& defender) override {
		(void)defender;
		return 1.0f;
	}
};
class EntanglementFixedChance : public glyphs::Entanglement {
public:
	float procChanceMultiplier(actors::Char& defender) override {
		(void)defender;
		return 1.0f;
	}
};
class PotentialFixedChance : public glyphs::Potential {
public:
	float procChanceMultiplier(actors::Char& defender) override {
		(void)defender;
		return 1.0f;
	}
};
class RepulsionFixedChance : public glyphs::Repulsion {
public:
	float procChanceMultiplier(actors::Char& defender) override {
		(void)defender;
		return 1.0f;
	}
};
class ThornsFixedChance : public glyphs::Thorns {
public:
	float procChanceMultiplier(actors::Char& defender) override {
		(void)defender;
		return 1.0f;
	}
};

// ---------------------------------------------------------------------------
// Identity / Messages / registry.
// ---------------------------------------------------------------------------

const char* const kGlyphNames[] = {
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Affection",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.AntiMagic",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Brimstone",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Camouflage",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Entanglement",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Flow",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Obfuscation",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Potential",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Repulsion",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Stone",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Swiftness",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Thorns",
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity",
};

void testGlyphIdentityAndRegistry() {
	const std::vector<spd::Ref<armor_ns::Armor::Glyph>> all = {
		spd::makeRef<glyphs::Affection>(),
		spd::makeRef<glyphs::AntiMagic>(),
		spd::makeRef<glyphs::Brimstone>(),
		spd::makeRef<glyphs::Camouflage>(),
		spd::makeRef<glyphs::Entanglement>(),
		spd::makeRef<glyphs::Flow>(),
		spd::makeRef<glyphs::Obfuscation>(),
		spd::makeRef<glyphs::Potential>(),
		spd::makeRef<glyphs::Repulsion>(),
		spd::makeRef<glyphs::Stone>(),
		spd::makeRef<glyphs::Swiftness>(),
		spd::makeRef<glyphs::Thorns>(),
		spd::makeRef<glyphs::Viscosity>(),
	};

	check(static_cast<int>(all.size()) == 13, "13 glyphs instantiate");
	check(static_cast<int>(sizeof(kGlyphNames) / sizeof(kGlyphNames[0])) ==
	          static_cast<int>(all.size()),
	      "the name table covers the glyph list");

	for (int i = 0; i < static_cast<int>(all.size()); i++) {
		const spd::Ref<armor_ns::Armor::Glyph>& g = all[static_cast<size_t>(i)];
		const std::string name = kGlyphNames[i];
		const std::string ctx = name;

		check(name == g->javaClassName(),
		      (ctx + ": javaClassName").c_str());
		// Registry: the JVM binary name is the save identity.
		check(spd::findClass(name.c_str()) != nullptr,
		      (ctx + ": registry resolves the binary name").c_str());

		check(g->isInstanceOf(
		          "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor$"
		          "Glyph"),
		      (ctx + ": isInstanceOf(Glyph)").c_str());
		check(!g->curse(), (ctx + ": a good glyph is not a curse").c_str());

		const spdn::messages::MessageClass* const mc = g->messageClass();
		check(mc != nullptr && name == mc->name,
		      (ctx + ": messageClass starts at the glyph").c_str());

		const spd::String named = g->name(spd::String("cloth armor"));
		check(named.startsWith("cloth armor"),
		      (ctx + ": name(armor) keeps the armor name").c_str());
		check(!g->desc().equals(spdn::messages::Messages::NO_TEXT_FOUND),
		      (ctx + ": desc resolves").c_str());

		// Bundle round trip through the registry.
		spd::Bundle member;
		member.putString("__className", name.c_str());
		spd::Bundle parent;
		parent.putBundle("it", member);
		spd::Bundlable* const raw = parent.get("it");
		check(raw != nullptr, (ctx + ": Bundle.get restores").c_str());
		if (raw != nullptr) {
			const spd::Ref<spd::Bundlable> owned(raw);
			check(name == owned->javaClassName(),
			      (ctx + ": restored class identity").c_str());
		}
	}

	// The nested Bundlables are registered under their '$' names.
	check(spd::findClass(kFlowTracker) != nullptr,
	      "Flow$FlowTracker is registered");
	check(spd::findClass(kTracker) != nullptr,
	      "Viscosity$ViscosityTracker is registered");
	check(spd::findClass(kDefered) != nullptr,
	      "Viscosity$DeferedDamage is registered");
}

// ---------------------------------------------------------------------------
// The no-op procs (their effect triggers in Char, not here).
// ---------------------------------------------------------------------------

void testNoopProcs() {
	resetWorld();
	const auto armor = spd::makeRef<armor_ns::ClothArmor>();
	const auto attacker = spd::makeRef<GlyphTestChar>();
	const auto defender = spd::makeRef<GlyphTestChar>();

	glyphs::Brimstone brimstone;
	checkInt(brimstone.proc(*armor, *attacker, *defender, 9), 9,
	         "Brimstone::proc keeps the damage");

	glyphs::Camouflage camouflage;
	checkInt(camouflage.proc(*armor, *attacker, *defender, 8), 8,
	         "Camouflage::proc keeps the damage");

	glyphs::Flow flow;
	checkInt(flow.proc(*armor, *attacker, *defender, 7), 7,
	         "Flow::proc keeps the damage");

	glyphs::Obfuscation obfuscation;
	checkInt(obfuscation.proc(*armor, *attacker, *defender, 6), 6,
	         "Obfuscation::proc keeps the damage");

	glyphs::Swiftness swiftness;
	checkInt(swiftness.proc(*armor, *attacker, *defender, 5), 5,
	         "Swiftness::proc keeps the damage");

	glyphs::AntiMagic antiMagic;
	checkInt(antiMagic.proc(*armor, *attacker, *defender, 4), 4,
	         "AntiMagic::proc keeps the damage");
}

// ---------------------------------------------------------------------------
// AntiMagic.
// ---------------------------------------------------------------------------

void testAntiMagic() {
	resetWorld();
	const auto ch = spd::makeRef<GlyphTestChar>();

	checkInt(glyphs::AntiMagic::drRoll(*ch, -1), 0,
	         "AntiMagic::drRoll(-1) is 0 (no glyph)");

	// The Java HashSet's insertion order, pinned at the ends and the size.
	checkInt(glyphs::AntiMagic::RESISTS.size(), 46,
	         "AntiMagic::RESISTS has Java's 46 entries");
	check(glyphs::AntiMagic::RESISTS.get(0).equals(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "MagicalSleep"),
	      "AntiMagic::RESISTS[0] is MagicalSleep");
	check(glyphs::AntiMagic::RESISTS.get(45).equals(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	          "DarkFist$DarkBolt"),
	      "AntiMagic::RESISTS[45] is YogFist$DarkFist$DarkBolt");
}

// ---------------------------------------------------------------------------
// Affection / Thorns: procs that apply a ported buff.
// ---------------------------------------------------------------------------

void testAffection() {
	resetWorld();
	const auto armor = spd::makeRef<armor_ns::ClothArmor>();
	const auto attacker = spd::makeRef<GlyphTestChar>();
	const auto defender = spd::makeRef<GlyphTestChar>();
	AffectionFixedChance glyph;

	// (0+2)/(0+10) = 0.2 with the multiplier at 1.
	seedFirstFloatBelow(0.2f);
	checkInt(glyph.proc(*armor, *attacker, *defender, 7), 7,
	         "Affection::proc keeps the damage");

	const spd::Ref<buffs::Buff> charm = attacker->buff(kCharm);
	check(charm != nullptr, "Affection charms the attacker");
	if (charm != nullptr) {
		checkInt(charm->buffObject(), defender->id(),
		         "Charm.object is the defender's id");
		checkFloat(charm->cooldown(), buffs::Charm::DURATION,
		           "Charm lasts DURATION at chance 1");
	}
}

void testThorns() {
	resetWorld();
	const auto armor = spd::makeRef<armor_ns::ClothArmor>();
	const auto attacker = spd::makeRef<GlyphTestChar>();
	const auto defender = spd::makeRef<GlyphTestChar>();
	attacker->alignment = actors::Char::Alignment::ENEMY;
	defender->alignment = actors::Char::Alignment::ALLY;
	ThornsFixedChance glyph;

	// (0+2)/(0+12) = 1/6 with the multiplier at 1.
	seedFirstFloatBelow(1.0f / 6.0f);
	checkInt(glyph.proc(*armor, *attacker, *defender, 5), 5,
	         "Thorns::proc keeps the damage");
	check(attacker->buff(kBleeding) != nullptr,
	      "Thorns bleeds the attacker");
}

// ---------------------------------------------------------------------------
// The chance-based procs whose successful effect is guarded/unported.
// ---------------------------------------------------------------------------

void testEntanglement() {
	resetWorld();
	const auto armor = spd::makeRef<armor_ns::ClothArmor>();
	const auto attacker = spd::makeRef<GlyphTestChar>();
	const auto defender = spd::makeRef<GlyphTestChar>();
	EntanglementFixedChance glyph;

	// 1/4 with the multiplier at 1: a draw at or above it does not proc, so
	// the unported Earthroot$Armor line is never reached.
	seedFirstFloatAtLeast(0.25f);
	checkInt(glyph.proc(*armor, *attacker, *defender, 3), 3,
	         "Entanglement::proc keeps the damage when it does not proc");
}

void testPotential() {
	resetWorld();
	const auto armor = spd::makeRef<armor_ns::ClothArmor>();
	const auto attacker = spd::makeRef<GlyphTestChar>();
	const auto defender = spd::makeRef<GlyphTestChar>();
	PotentialFixedChance glyph;

	// (0+1)/(0+6) = 1/6; the defender is not a Hero, so the charged-wand
	// branch (Belongings::charge is unported) is not reached.
	seedFirstFloatBelow(1.0f / 6.0f);
	checkInt(glyph.proc(*armor, *attacker, *defender, 4), 4,
	         "Potential::proc keeps the damage on a non-hero defender");
}

void testRepulsion() {
	resetWorld();
	openLevel();
	const auto armor = spd::makeRef<armor_ns::ClothArmor>();
	const auto attacker = spd::makeRef<GlyphTestChar>();
	const auto defender = spd::makeRef<GlyphTestChar>();
	attacker->pos = 0;
	defender->pos = 40;  // not adjacent
	RepulsionFixedChance glyph;

	// (0+1)/(0+5) = 0.2 with the multiplier at 1.
	seedFirstFloatBelow(0.2f);
	checkInt(glyph.proc(*armor, *attacker, *defender, 6), 6,
	         "Repulsion::proc keeps the damage when the attacker is far");
}

// ---------------------------------------------------------------------------
// Static hooks, level -1 (the no-glyph contract).
// ---------------------------------------------------------------------------

void testStaticHooksAtMinusOne() {
	resetWorld();
	const auto ch = spd::makeRef<GlyphTestChar>();

	checkFloat(glyphs::Flow::speedBoost(*ch, -1), 1.0f,
	           "Flow::speedBoost(-1) is 1");
	checkFloat(glyphs::Swiftness::speedBoost(*ch, -1), 1.0f,
	           "Swiftness::speedBoost(-1) is 1");
	checkFloat(glyphs::Obfuscation::stealthBoost(*ch, -1), 0.0f,
	           "Obfuscation::stealthBoost(-1) is 0");
	checkInt(glyphs::AntiMagic::drRoll(*ch, -1), 0,
	         "AntiMagic::drRoll(-1) is 0");
	check(!glyphs::Stone::testingEvasion(),
	      "Stone is not measuring evasion outside its proc");

	// Camouflage::activate(-1) returns before touching the level or the char.
	spdn::Dungeon::level = nullptr;
	glyphs::Camouflage::activate(*ch, -1);
	check(true, "Camouflage::activate(-1) is a no-op");
}

void testSwiftnessEnemyNear() {
	resetWorld();
	openLevel();
	const auto owner = spd::makeRef<GlyphTestChar>();
	const auto enemy = spd::makeRef<GlyphTestChar>();
	// Level::buildFlagMaps makes the outer ring impassable, so stay inside it:
	// on the border the distance flood never leaves the owner's tile.
	owner->pos = 9;
	enemy->pos = 10;
	enemy->alignment = actors::Char::Alignment::ENEMY;
	actors::Actor::add(enemy);

	// An enemy within the 3-tile passable path means no boost -- and the
	// genericProcChanceMultiplier stub is never reached.
	checkFloat(glyphs::Swiftness::speedBoost(*owner, 0), 1.0f,
	           "Swiftness::speedBoost is 1 with an enemy near");
}

// ---------------------------------------------------------------------------
// Flow$FlowTracker and Viscosity's nested buffs.
// ---------------------------------------------------------------------------

void testFlowTracker() {
	resetWorld();
	const spd::Ref<buffs::Buff> tracker = spd::makeRef<glyphs::Flow::FlowTracker>();
	check(std::strcmp(tracker->javaClassName(), kFlowTracker) == 0,
	      "FlowTracker javaClassName");

	spd::Bundle member;
	member.putString("__className", kFlowTracker);
	spd::Bundle parent;
	parent.putBundle("it", member);
	spd::Bundlable* const raw = parent.get("it");
	check(raw != nullptr, "FlowTracker restores through the registry");
	if (raw != nullptr) {
		const spd::Ref<spd::Bundlable> owned(raw);
		check(std::strcmp(owned->javaClassName(), kFlowTracker) == 0,
		      "FlowTracker restored identity");
	}
}

void testViscosityProc() {
	resetWorld();
	const auto armor = spd::makeRef<armor_ns::ClothArmor>();
	armor->level(3);
	const auto attacker = spd::makeRef<GlyphTestChar>();
	const auto defender = spd::makeRef<GlyphTestChar>();
	glyphs::Viscosity glyph;

	checkInt(glyph.proc(*armor, *attacker, *defender, 9), 9,
	         "Viscosity::proc keeps the damage");

	const spd::Ref<buffs::Buff> tracker = defender->buff(kTracker);
	check(tracker != nullptr, "Viscosity attaches its tracker");
	if (tracker != nullptr) {
		auto* const visc =
			static_cast<glyphs::Viscosity::ViscosityTracker*>(tracker.get());
		checkInt(visc->level, 3, "the tracker stores the armor level");
		check(visc->act(), "the tracker's act returns true");
		check(defender->buff(kTracker) == nullptr,
		      "the tracker detaches when it acts");
	}
}

void testDeferedDamage() {
	resetWorld();
	const auto ch = spd::makeRef<GlyphTestChar>();
	ch->HP = ch->HT = 100;

	const auto deferred = spd::makeRef<glyphs::Viscosity::DeferedDamage>();
	deferred->attachTo(*ch);
	check(deferred->asDOTbuff() ==
	          static_cast<buffs::Buff::DOTbuff*>(deferred.get()),
	      "DeferedDamage is the DOTbuff it exposes");
	checkInt(deferred->icon(), 28, "DeferedDamage draws BuffIndicator.DEFERRED");

	deferred->extend(10.0f);
	checkInt(deferred->damage, 10, "extend accumulates the pool");
	checkInt(deferred->totalIncomingDMG(), 10,
	         "totalIncomingDMG is the pool");
	checkInt(ch->incomingDOT(), 10, "Char's incomingDOT sees the pool");

	// act(): one tick deals max(1, (int)(10*0.1f)) = 1.
	check(deferred->act(), "DeferedDamage::act returns true");
	checkInt(deferred->damage, 9, "act removes the tick from the pool");
	checkInt(ch->HP, 99, "the tick damaged the char");

	// desc() formats the remaining pool.
	check(deferred->desc().contains("9"), "desc shows the remaining damage");

	// Bundle round trip of the pool.
	spd::Bundle bundle;
	deferred->storeInBundle(bundle);
	check(bundle.contains("damage"), "the pool is saved under \"damage\"");
	const auto restored = spd::makeRef<glyphs::Viscosity::DeferedDamage>();
	restored->restoreFromBundle(bundle);
	checkInt(restored->damage, 9, "the pool restores");

	// Ticks of max(1, 10%) drain the rest one point at a time; the last one
	// detaches the buff.
	for (int i = 0; i < 9; ++i) {
		check(deferred->act(), "a draining act returns true");
	}
	checkInt(deferred->damage, 0, "the pool is empty");
	check(ch->buff(kDefered) == nullptr, "an empty pool detaches");
}

// ---------------------------------------------------------------------------
// Fatal-path pins: the procs that stop at Armor.cpp's frozen
// genericProcChanceMultiplier stub. Re-exec plumbing from
// tests/items/test_items_fatal.cpp (spd::throwJavaException aborts).
// ---------------------------------------------------------------------------

hero_ns::Hero* g_hero = nullptr;
actors::Char* heroProvider() {
	return g_hero;
}

void caseStoneProcMultiplier() {
	resetWorld();
	const auto hero = spd::makeRef<hero_ns::Hero>();
	// CLERIC short-circuits the talent clause, so the only refusal left is
	// the proc-chance multiplier at the end.
	hero->heroClass = hero_ns::HeroClass::CLERIC;
	spdn::Dungeon::hero = hero;
	g_hero = hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroProvider);

	const auto armor = spd::makeRef<armor_ns::ClothArmor>();
	const auto attacker = spd::makeRef<GlyphTestChar>();
	const auto defender = spd::makeRef<GlyphTestChar>();
	glyphs::Stone glyph;
	glyph.proc(*armor, *attacker, *defender, 5);
}

void caseViscosityDefer() {
	resetWorld();
	const auto ch = spd::makeRef<GlyphTestChar>();
	ch->HP = ch->HT = 100;
	const auto tracker =
		spd::makeRef<glyphs::Viscosity::ViscosityTracker>();
	tracker->attachTo(*ch);
	tracker->deferDamage(10);  // genericProcChanceMultiplier stub
}

struct FatalCase {
	const char* name;
	void (*fn)();
};

const FatalCase kFatalCases[] = {
	{"stone-proc-multiplier", caseStoneProcMultiplier},
	{"viscosity-defer", caseViscosityDefer},
};

const int kSurvived = 42;
const int kBadCase = 43;

int runChild(const char* name) {
	for (const FatalCase& c : kFatalCases) {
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

int runFatalCases(const std::string& exe) {
	int failures = 0;
	for (const FatalCase& c : kFatalCases) {
		std::string cmd = "\"" + exe + "\" " + c.name;
		int rc = std::system(cmd.c_str());
		bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-24s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) {
		return runChild(argv[1]);
	}

	testGlyphIdentityAndRegistry();
	testNoopProcs();
	testAntiMagic();
	testAffection();
	testThorns();
	testEntanglement();
	testPotential();
	testRepulsion();
	testStaticHooksAtMinusOne();
	testSwiftnessEnemyNear();
	testFlowTracker();
	testViscosityProc();
	testDeferedDamage();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		++g_failures;
	} else {
		g_failures += runFatalCases(exe);
	}

	if (g_failures == 0) {
		std::printf("test_armor_glyphs: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_armor_glyphs: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
