// Unit tests for the Wave 27A wands:
//   * WandOfCorruption
//     (src/game/.../items/wands/WandOfCorruption.{h,cpp});
//   * WandOfLivingEarth with its nested RockArmor buff and EarthGuardian NPC
//     (src/game/.../items/wands/WandOfLivingEarth.{h,cpp}).
//
// WHAT THIS PINS
//   1. construction/identity/stats of both wands;
//   2. the Corruption debuff tables: every Java row, its weight and the 0f
//      rows that exist only for the resistance scaling;
//   3. enemyResist(): the health-ratio factor, the minor/major/other-negative
//      reductions, and the Mimic/Statue, Piranha/Bee, Wraith and Swarm bases;
//   4. corrupt(): the cannot-re-corrupt override and the debuff fallback,
//      debuffEnemy(): immunity filtering, the weighted apply with its 6+3*lvl
//      duration, and the tier escalation, corruptEnemy(): the already-affected
//      early return;
//   5. Corruption's onHit(): the Amok prolong when the proc fires;
//   6. RockArmor: accumulation, the 2*armorToGuardian() cap, the icon surface,
//      absorb() and detach, and the bundle round-trip;
//   7. EarthGuardian: identity/alignment/priority/immunity, setInfo()'s
//      HP/HT/defense, attackSkill/attackProc aggro, damageRoll/drRoll,
//      description() with the actor registered, the bundle round-trip and the
//      Wandering state that feeds the hero's RockArmor then destroys itself;
//   8. the LivingEarth armor-gain decision, guardian placement (free cell,
//      nearest cell, and the no-cell early return) and the MagesStaff onHit
//      proc (the RockArmor path and the guardian path);
//   9. bundle round-trips for both wands.
//
// Things that abort in this build are not driven: Wand::wandProc(), the
// DamageWand damage stub (the probe overrides damageRoll(int)), the
// registry-backed Buff::affect() when the target does not already carry the
// buff (the checked-in registry is regenerated at integration), and every
// unported visual/audio tail. Where a test needs a buff on a char it attaches
// it directly with makeRef + attachTo.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// Rule order: java_string/java_list before java_math.
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Amok.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corruption.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfCorruption.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfLivingEarth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace wands = spdn::items::wands;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace levels = spdn::levels;
namespace mechanics = spdn::mechanics;
namespace watabou = spd::game::com::watabou::utils;

const char* const kCorruptionWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorruption";
const char* const kLivingEarthWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLivingEarth";
const char* const kRockArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfLivingEarth$RockArmor";
const char* const kEarthGuardian =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfLivingEarth$EarthGuardian";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kDamageWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.DamageWand";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";

const char* const kCorruption =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";
const char* const kDoom =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom";
const char* const kAmok =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
const char* const kSlow =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";
const char* const kDrowsy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Drowsy";

const char* const kMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
const char* const kStatue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue";
const char* const kPiranha =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Piranha";
const char* const kBee =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee";
const char* const kWraith =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith";
const char* const kSwarm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Swarm";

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
	if (diff > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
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

// The smallest concrete Level: a w x h open floor (duplicated in every suite
// because check_includes forbids `../` includes).
class Wave27TestLevel final : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave27TestLevel";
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

// A plain concrete Mob.
class TestMob : public mobs::Mob {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave27TestMob";
	}

	// Char's protected immunities list (:1374), for the immunity filter.
	void addImmunity(const char* name) { immunities.add(spd::String(name)); }
};

// A Mob whose runtime class name is chosen by the test, so the
// `instanceof Mimic/Statue/...` name checks can be driven without building
// the real (heavier) mobs.
class NamedMob : public TestMob {
public:
	explicit NamedMob(const char* name) : name_(name) {}
	const char* javaClassName() const override { return name_; }

private:
	const char* name_;
};

// A NEGATIVE buff that is in neither Corruption table.
class NegativeProbeBuff : public buffs::Buff {
public:
	NegativeProbeBuff() { type = buffType::NEGATIVE; }
	const char* javaClassName() const override {
		return "com.spdtest.items.NegativeProbeBuff";
	}
};

class CorruptionProbe : public wands::WandOfCorruption {
public:
	using wands::WandOfCorruption::corrupt;
	using wands::WandOfCorruption::corruptEnemy;
	using wands::WandOfCorruption::corruptingPower;
	using wands::WandOfCorruption::debuffEnemy;
	using wands::WandOfCorruption::enemyResist;

	// Item::buffedLvl() refuses once Dungeon.hero exists (Item.cpp); the wand
	// level is the whole answer when no charger is attached.
	int buffedLvl() override { return level(); }

	// Force the onHit proc so the Amok prolong is observable.
	float onHitProcChance(int32_t lvl, actors::Char& attacker) override {
		(void)lvl;
		(void)attacker;
		return 1.0f;
	}
};

class LivingEarthProbe : public wands::WandOfLivingEarth {
public:
	using wands::WandOfLivingEarth::applyArmorGain;
	using wands::WandOfLivingEarth::findGuardian;
	using wands::WandOfLivingEarth::placeGuardian;

	int buffedLvl() override { return level(); }

	static constexpr int32_t kDamage = 10;
	int damageRoll(int32_t lvl) override {
		(void)lvl;
		return kDamage;
	}

	static void setCurUser(actors::hero::Hero* hero) { curUser = hero; }
	static void clearCurUser() { curUser = nullptr; }
};

spd::Ref<Wave27TestLevel> g_level;
actors::Char* g_heroChar = nullptr;

actors::Char* heroProvider() { return g_heroChar; }

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::depth = 0;
	spdn::Statistics::qualifiedForBossChallengeBadge = true;
	LivingEarthProbe::clearCurUser();
	g_heroChar = nullptr;
	g_level = nullptr;
	watabou::Random::resetGenerators();
}

void openLevel() {
	resetWorld();
	g_level = spd::makeRef<Wave27TestLevel>();
	g_level->open(13, 9);
	spdn::Dungeon::level = g_level;
}

int cell(int x, int y) { return x + y * 13; }

spd::Ref<actors::hero::Hero> installHero(int lvl = 1) {
	const spd::Ref<actors::hero::Hero> hero =
		spd::makeRef<actors::hero::Hero>();
	hero->lvl = lvl;
	spdn::Dungeon::hero = hero;
	g_heroChar = hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	return hero;
}

float weightOf(const wands::WandOfCorruption::DebuffTable& table,
               const char* name) {
	for (const wands::WandOfCorruption::DebuffEntry& e : table) {
		if (std::strcmp(e.name, name) == 0) {
			return e.weight;
		}
	}
	return -1.0f;
}

// ---------------------------------------------------------------------------
// Construction and identity
// ---------------------------------------------------------------------------

void testConstruction() {
	resetWorld();

	wands::WandOfCorruption corruption;
	check(std::strcmp(corruption.javaClassName(), kCorruptionWand) == 0,
	      "WandOfCorruption javaClassName");
	check(corruption.isInstanceOf(kCorruptionWand),
	      "WandOfCorruption isInstanceOf itself");
	check(corruption.isInstanceOf(kWand), "WandOfCorruption is a Wand");
	check(corruption.isInstanceOf(kItem), "WandOfCorruption is an Item");
	checkEq(corruption.collisionProperties(0), mechanics::Ballistica::MAGIC_BOLT,
	        "WandOfCorruption keeps Wand's MAGIC_BOLT");
	checkStr(corruption.upgradeStat1(0), "3", "corruption upgradeStat1(0)");
	checkStr(corruption.upgradeStat1(3), "4", "corruption upgradeStat1(3)");
	checkStr(corruption.upgradeStat2(0), "6", "corruption upgradeStat2(0)");
	checkStr(corruption.upgradeStat2(2), "12", "corruption upgradeStat2(2)");

	wands::WandOfLivingEarth earth;
	check(std::strcmp(earth.javaClassName(), kLivingEarthWand) == 0,
	      "WandOfLivingEarth javaClassName");
	check(earth.isInstanceOf(kLivingEarthWand),
	      "WandOfLivingEarth isInstanceOf itself");
	check(earth.isInstanceOf(kDamageWand), "WandOfLivingEarth is DamageWand");
	check(earth.isInstanceOf(kWand), "WandOfLivingEarth is a Wand");
	checkEq(earth.min(0), 4, "living earth min is flat 4");
	checkEq(earth.min(9), 4, "living earth min ignores level");
	checkEq(earth.max(0), 6, "living earth max(0)");
	checkEq(earth.max(3), 12, "living earth max(3)");
	checkStr(earth.upgradeStat2(0), "16", "living earth upgradeStat2(0)");
	checkStr(earth.upgradeStat2(2), "32", "living earth upgradeStat2(2)");
	checkStr(earth.upgradeStat3(0), "0-3", "living earth upgradeStat3(0)");
	checkStr(earth.upgradeStat3(2), "2-9", "living earth upgradeStat3(2)");

	spdn::Dungeon::challenges = 0;
	checkStr(earth.upgradeStat3(1), "1-6",
	         "upgradeStat3 without challenges");

	spdn::Dungeon::challenges = spdn::Challenges::NO_ARMOR;
	checkStr(earth.upgradeStat3(1), "1-3",
	         "upgradeStat3 with the NO_ARMOR challenge");
	spdn::Dungeon::challenges = 0;
}

// ---------------------------------------------------------------------------
// WandOfCorruption: the debuff tables
// ---------------------------------------------------------------------------

void testCorruptionTables() {
	const wands::WandOfCorruption::DebuffTable& minor =
		wands::WandOfCorruption::minorDebuffs();
	const wands::WandOfCorruption::DebuffTable& major =
		wands::WandOfCorruption::majorDebuffs();

	checkEq(static_cast<long long>(minor.size()), 13, "minor table has 13 rows");
	checkEq(static_cast<long long>(major.size()), 12, "major table has 12 rows");

	checkNear(weightOf(minor, kWeakness), 2.0f, "minor Weakness weight");
	checkNear(weightOf(minor, kDrowsy), 0.0f,
	          "minor Drowsy is a 0-weight row");
	checkNear(weightOf(major, kAmok), 3.0f, "major Amok weight");
	checkNear(weightOf(major, kSlow), 2.0f, "major Slow weight");
	checkNear(weightOf(major, kDoom), 0.0f, "major Doom is a 0-weight row");

	// Drowsy is the only unported class: name kept, no factory.
	for (const wands::WandOfCorruption::DebuffEntry& e : minor) {
		if (std::strcmp(e.name, kDrowsy) == 0) {
			check(e.create == nullptr, "Drowsy has no factory");
			check(e.apply == nullptr, "Drowsy has no applier");
			checkNear(e.weight, 0.0f, "Drowsy keeps weight 0");
		} else {
			check(e.create != nullptr, "every ported minor row has a factory");
		}
	}
	for (const wands::WandOfCorruption::DebuffEntry& e : major) {
		check(e.create != nullptr, "every major row has a factory");
	}

	checkNear(wands::WandOfCorruption::MINOR_DEBUFF_WEAKEN, 0.25f,
	          "MINOR_DEBUFF_WEAKEN is 1/4");
	checkNear(wands::WandOfCorruption::MAJOR_DEBUFF_WEAKEN, 0.5f,
	          "MAJOR_DEBUFF_WEAKEN is 1/2");
}

// ---------------------------------------------------------------------------
// WandOfCorruption: resistance scaling
// ---------------------------------------------------------------------------

void testCorruptionResistance() {
	openLevel();
	installHero();
	spdn::Dungeon::depth = 5;

	CorruptionProbe probe;
	probe.level(0);

	const spd::Ref<TestMob> plain = spd::makeRef<TestMob>();
	plain->HT = 100;
	plain->HP = 100;
	plain->EXP = 0;
	// 1 + 0 (no ascension), times 1+4*1^2.
	checkNear(probe.enemyResist(*plain), 5.0f, "full health is 5x resist");

	plain->HP = 50;
	// 1 * (1 + 4*0.25) = 2.
	checkNear(probe.enemyResist(*plain), 2.0f, "half health is 2x resist");

	// A minor debuff multiplies by 3/4.
	const spd::Ref<buffs::Weakness> weak = spd::makeRef<buffs::Weakness>();
	weak->attachTo(*plain);
	checkNear(probe.enemyResist(*plain), 2.0f * 0.75f,
	          "a minor-table buff reduces resist by 1/4");

	// A major debuff multiplies by 1/2.
	const spd::Ref<buffs::Amok> amok = spd::makeRef<buffs::Amok>();
	amok->attachTo(*plain);
	checkNear(probe.enemyResist(*plain), 2.0f * 0.75f * 0.5f,
	          "a major-table buff reduces resist by 1/2");

	// Any other NEGATIVE buff is treated as minor.
	const spd::Ref<NegativeProbeBuff> negative =
		spd::makeRef<NegativeProbeBuff>();
	negative->attachTo(*plain);
	checkNear(probe.enemyResist(*plain), 2.0f * 0.75f * 0.5f * 0.75f,
	          "another negative buff reduces resist by 1/4");

	// The special base classes.
	const spd::Ref<NamedMob> mimic = spd::makeRef<NamedMob>(kMimic);
	mimic->HT = 100;
	mimic->HP = 100;
	checkNear(probe.enemyResist(*mimic), 30.0f, "a Mimic resists by depth");

	const spd::Ref<NamedMob> statue = spd::makeRef<NamedMob>(kStatue);
	statue->HT = 100;
	statue->HP = 100;
	checkNear(probe.enemyResist(*statue), 30.0f, "a Statue resists by depth");

	const spd::Ref<NamedMob> piranha = spd::makeRef<NamedMob>(kPiranha);
	piranha->HT = 100;
	piranha->HP = 100;
	checkNear(probe.enemyResist(*piranha), 3.5f * 5.0f,
	          "a Piranha resists by half depth");

	const spd::Ref<NamedMob> bee = spd::makeRef<NamedMob>(kBee);
	bee->HT = 100;
	bee->HP = 100;
	checkNear(probe.enemyResist(*bee), 3.5f * 5.0f, "a Bee resists by half depth");

	const spd::Ref<NamedMob> wraith = spd::makeRef<NamedMob>(kWraith);
	wraith->HT = 100;
	wraith->HP = 100;
	// (1 + 5/4)/5 = 0.45, times 5.
	checkNear(probe.enemyResist(*wraith), 0.45f * 5.0f,
	          "a Wraith divides by 5");

	const spd::Ref<NamedMob> swarm = spd::makeRef<NamedMob>(kSwarm);
	swarm->HT = 100;
	swarm->HP = 100;
	swarm->EXP = 0;
	// 1 -> forced to 4, times 5.
	checkNear(probe.enemyResist(*swarm), 20.0f,
	          "a Swarm is forced to at least 4");

	// corruptingPower = 3 + level/3.
	probe.level(3);
	checkNear(probe.corruptingPower(), 4.0f, "corruptingPower at +3");
}

// ---------------------------------------------------------------------------
// WandOfCorruption: debuffEnemy / corruptEnemy / corrupt
// ---------------------------------------------------------------------------

void testCorruptionDebuffEnemy() {
	openLevel();
	installHero();

	CorruptionProbe probe;
	probe.level(0);

	// Immune to every minor entry except Weakness: the weighted pick can only
	// land on Weakness.
	const spd::Ref<TestMob> mob = spd::makeRef<TestMob>();
	mob->HT = 100;
	mob->HP = 100;
	for (const wands::WandOfCorruption::DebuffEntry& e :
	     wands::WandOfCorruption::minorDebuffs()) {
		if (std::strcmp(e.name, kWeakness) != 0) {
			mob->addImmunity(e.name);
		}
	}

	watabou::Random::pushGenerator(0x5eed27a);
	probe.debuffEnemy(*mob, wands::WandOfCorruption::minorDebuffs());
	watabou::Random::popGenerator();

	const spd::Ref<buffs::Buff> applied = mob->buff(kWeakness);
	check(applied != nullptr, "the only non-immune entry is applied");
	if (applied != nullptr) {
		// 6 + 3*level turns, times the target's resistance (1).
		checkNear(applied->cooldown(), 6.0f, "duration is 6 at level 0");
	}

	// Immune to every minor entry: the call escalates to the major table.
	const spd::Ref<TestMob> mob2 = spd::makeRef<TestMob>();
	mob2->HT = 100;
	mob2->HP = 100;
	for (const wands::WandOfCorruption::DebuffEntry& e :
	     wands::WandOfCorruption::minorDebuffs()) {
		mob2->addImmunity(e.name);
	}

	watabou::Random::pushGenerator(0x5eed27b);
	probe.debuffEnemy(*mob2, wands::WandOfCorruption::minorDebuffs());
	watabou::Random::popGenerator();

	bool foundMajor = false;
	for (const spd::Ref<buffs::Buff>& b : mob2->buffs()) {
		for (const wands::WandOfCorruption::DebuffEntry& e :
		     wands::WandOfCorruption::majorDebuffs()) {
			if (std::strcmp(b->javaClassName(), e.name) == 0) {
				foundMajor = true;
			}
		}
	}
	check(foundMajor, "an all-immune minor table escalates to a major buff");
}

void testCorruptionCorrupt() {
	openLevel();
	installHero();

	CorruptionProbe probe;
	probe.level(0);

	// A doomed enemy can never be corrupted again: the override turns the
	// power into resist-0.001, so the debuff tier always runs.
	const spd::Ref<TestMob> mob = spd::makeRef<TestMob>();
	mob->HT = 100;
	mob->HP = 100;
	const spd::Ref<buffs::Doom> doom = spd::makeRef<buffs::Doom>();
	doom->attachTo(*mob);

	watabou::Random::pushGenerator(0x5eed27c);
	probe.corrupt(*mob);
	watabou::Random::popGenerator();

	check(mob->buff(kCorruption) == nullptr, "a doomed enemy is not corrupted");
	int extraBuffs = 0;
	for (const spd::Ref<buffs::Buff>& b : mob->buffs()) {
		if (std::strcmp(b->javaClassName(), kDoom) != 0) {
			++extraBuffs;
		}
	}
	checkEq(extraBuffs, 1, "the doomed enemy gets exactly one debuff");

	// corruptEnemy() early-returns on an already doomed enemy.
	const spd::Ref<TestMob> mob2 = spd::makeRef<TestMob>();
	mob2->HT = 100;
	mob2->HP = 100;
	const spd::Ref<buffs::Doom> doom2 = spd::makeRef<buffs::Doom>();
	doom2->attachTo(*mob2);
	probe.corruptEnemy(*mob2);
	check(mob2->buff(kCorruption) == nullptr,
	      "corruptEnemy does not re-corrupt a doomed enemy");
}

// ---------------------------------------------------------------------------
// WandOfCorruption: onHit
// ---------------------------------------------------------------------------

void testCorruptionOnHit() {
	openLevel();

	CorruptionProbe probe;
	probe.level(0);

	const spd::Ref<TestMob> attacker = spd::makeRef<TestMob>();
	const spd::Ref<TestMob> defender = spd::makeRef<TestMob>();
	const spd::Ref<buffs::Amok> amok = spd::makeRef<buffs::Amok>();
	amok->attachTo(*defender);

	// The probe forces the proc. powerMulti = max(1, 1) = 1, so
	// round((4 + 0*2) * 1) = 4 turns.
	probe.onHit(attacker.get(), defender.get(), 0);
	checkNear(amok->cooldown(), 4.0f, "the Amok proc prolongs by 4 turns");
}

// ---------------------------------------------------------------------------
// WandOfLivingEarth: RockArmor
// ---------------------------------------------------------------------------

void testRockArmor() {
	openLevel();

	wands::WandOfLivingEarth::RockArmor armor;
	check(armor.type == buffs::Buff::buffType::POSITIVE, "RockArmor is positive");
	checkEq(armor.icon(), spdn::ui::BuffIndicator::ARMOR, "RockArmor icon");
	check(!armor.isEmpowered(), "not empowered by default");

	armor.addArmor(2, 10);
	checkEq(armor.wandLevel, 2, "wandLevel is raised");
	checkEq(armor.armor, 10, "armor accumulates");
	checkEq(armor.armorToGuardian(), 16, "armorToGuardian = 8 + 4*lvl");

	armor.addArmor(1, 5);  // lower level does not lower wandLevel
	checkEq(armor.wandLevel, 2, "wandLevel never decreases");
	checkEq(armor.armor, 15, "armor keeps accumulating");

	armor.addArmor(3, 100);  // capped at 2*armorToGuardian = 40
	checkEq(armor.wandLevel, 3, "wandLevel rises to 3");
	checkEq(armor.armor, 40, "armor is capped at 2*armorToGuardian");
	checkEq(armor.armorToGuardian(), 20, "armorToGuardian at +3");

	checkStr(armor.iconTextDisplay(), "40", "iconTextDisplay is the armor");
	checkNear(armor.iconFadePercent(), 0.0f, "a full cap has no fade");
	check(!armor.desc().isEmpty(), "desc has text");

	// absorb(): half of the damage is blocked while armor remains.
	const spd::Ref<TestMob> carrier = spd::makeRef<TestMob>();
	const spd::Ref<wands::WandOfLivingEarth::RockArmor> attached =
		spd::makeRef<wands::WandOfLivingEarth::RockArmor>();
	attached->attachTo(*carrier);
	attached->addArmor(3, 40);

	checkEq(attached->absorb(10), 5, "absorb blocks half of 10");
	checkEq(attached->armor, 35, "armor drops by the blocked half");
	checkEq(attached->absorb(100), 100 - 35,
	        "a killing absorb returns the leftover");
	check(carrier->buff(kRockArmor) == nullptr,
	      "RockArmor detaches when the armor runs out");

	// The bundle round-trip.
	armor.wandLevel = 3;
	armor.armor = 17;
	armor.powerOfManyTurns = 2.5f;
	spd::Bundle saved;
	armor.storeInBundle(saved);

	wands::WandOfLivingEarth::RockArmor restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.wandLevel, 3, "restored wand_level");
	checkEq(restored.armor, 17, "restored armor");
	checkNear(restored.powerOfManyTurns, 2.5f, "restored power_turns");
}

// ---------------------------------------------------------------------------
// WandOfLivingEarth: EarthGuardian
// ---------------------------------------------------------------------------

void testEarthGuardian() {
	openLevel();

	const spd::Ref<wands::WandOfLivingEarth::EarthGuardian> guardian =
		spd::makeRef<wands::WandOfLivingEarth::EarthGuardian>();

	check(std::strcmp(guardian->javaClassName(), kEarthGuardian) == 0,
	      "EarthGuardian javaClassName");
	check(guardian->alignment == actors::Char::Alignment::ALLY,
	      "EarthGuardian is an ally");
	check(guardian->state == guardian->HUNTING, "EarthGuardian hunts");
	check(guardian->intelligentAlly, "EarthGuardian is intelligent");
	checkEq(guardian->actPriority(), actors::Actor::MOB_PRIO + 1,
	        "EarthGuardian acts before other mobs");
	check(guardian->properties().contains(actors::Char::Property::INORGANIC),
	      "EarthGuardian is inorganic");
	checkEq(guardian->HP, 0, "EarthGuardian starts at 0 HP");
	checkEq(guardian->HT, 0, "EarthGuardian starts at 0 HT");

	const spd::Ref<actors::hero::Hero> hero = installHero(6);
	guardian->setInfo(*hero, 3, 5);
	checkEq(guardian->wandLevel, 3, "setInfo records the wand level");
	checkEq(guardian->HT, 16 + 8 * 3, "HT = 16 + 8*wandLevel");
	checkEq(guardian->HP, 5, "HP = min(HT, HP + healthToAdd)");
	checkEq(guardian->defenseSkill_, (6 + 4) / 2, "defenseSkill = (lvl+4)/2");
	checkEq(guardian->attackSkill(nullptr), 2 * guardian->defenseSkill_ + 5,
	        "attackSkill = 2*defenseSkill + 5");

	guardian->setInfo(*hero, 2, 100);
	checkEq(guardian->wandLevel, 3, "a lower wand level is ignored");
	checkEq(guardian->HP, 40, "HP is capped at HT");

	// attackProc aggros a Mob enemy.
	const spd::Ref<TestMob> enemy = spd::makeRef<TestMob>();
	guardian->attackProc(enemy.get(), 1);
	check(enemy->isTargeting(guardian.get()),
	      "attackProc aggros the enemy");

	// damageRoll needs no hero (scalingDepth would refuse with one).
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	g_heroChar = nullptr;
	spdn::Dungeon::depth = 5;
	for (int i = 0; i < 8; i++) {
		const int32_t roll = guardian->damageRoll();
		check(roll >= 2 && roll <= 4 + 5 / 2, "damageRoll in [2, 4+depth/2]");
	}
	for (int i = 0; i < 8; i++) {
		const int32_t dr = guardian->drRoll();
		check(dr >= 3 && dr <= 3 + 3 * 3 + 0,
		      "drRoll in [wandLevel, 3+3*wandLevel]");
	}

	// description(): the wand_info tail only when the actor is scheduled.
	const spd::String plain = guardian->description();
	actors::Actor::add(guardian);
	const spd::String scheduled = guardian->description();
	check(scheduled.length() > plain.length(),
	      "description adds wand_info while scheduled");

	// The bundle round-trip.
	spdn::Dungeon::hero = hero;
	g_heroChar = hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	guardian->setInfo(*hero, 4, 9);
	guardian->defenseSkill_ = 11;

	spd::Bundle saved;
	guardian->storeInBundle(saved);
	const spd::Ref<wands::WandOfLivingEarth::EarthGuardian> restored =
		spd::makeRef<wands::WandOfLivingEarth::EarthGuardian>();
	restored->restoreFromBundle(saved);
	checkEq(restored->wandLevel, 4, "restored wand_level");
	checkEq(restored->defenseSkill_, 11, "restored defense");
	checkEq(restored->HT, 16 + 8 * 4, "Mob saves HT");
	checkEq(restored->HP, guardian->HP, "Mob saves HP");
}

// ---------------------------------------------------------------------------
// WandOfLivingEarth: the Wandering state
// ---------------------------------------------------------------------------

void testEarthGuardianWandering() {
	openLevel();

	const spd::Ref<actors::hero::Hero> hero = installHero(4);
	hero->HT = 100;
	hero->HP = 100;

	// Pre-attach RockArmor so Buff.affect() reuses it instead of going through
	// the registry (which is regenerated at integration).
	const spd::Ref<wands::WandOfLivingEarth::RockArmor> armor =
		spd::makeRef<wands::WandOfLivingEarth::RockArmor>();
	armor->attachTo(*hero);

	const spd::Ref<wands::WandOfLivingEarth::EarthGuardian> guardian =
		spd::makeRef<wands::WandOfLivingEarth::EarthGuardian>();
	guardian->setInfo(*hero, 2, 10);  // HT 32, HP 10
	spdn::Dungeon::level->mobs.add(guardian);
	actors::Actor::add(guardian);

	// No enemy in FOV: hand HP over as armor, then dissolve.
	const bool result = guardian->WANDERING->act(false, false);
	check(result, "the Wandering state consumes its turn on dissolution");
	checkEq(armor->armor, 10, "the guardian's HP becomes RockArmor");
	checkEq(armor->wandLevel, 2, "the guardian's wand level is recorded");
	check(!spdn::Dungeon::level->mobs.contains(
	          spd::Ref<mobs::Mob>(guardian)),
	      "the guardian removes itself from the level");
}

// ---------------------------------------------------------------------------
// WandOfLivingEarth: armor gain and guardian placement
// ---------------------------------------------------------------------------

void testLivingEarthArmorGain() {
	openLevel();

	LivingEarthProbe probe;
	probe.level(2);

	const spd::Ref<actors::hero::Hero> hero = spd::makeRef<actors::hero::Hero>();
	hero->pos = cell(1, 1);
	LivingEarthProbe::setCurUser(hero.get());

	// No target: no armor.
	spd::Ref<wands::WandOfLivingEarth::RockArmor> buff = nullptr;
	checkEq(probe.applyArmorGain(nullptr, buff, nullptr, 10), 0,
	        "no target grants no armor");
	check(buff == nullptr, "no armor buff is created without a target");

	// An enemy grants armor into an existing buff.
	buff = spd::makeRef<wands::WandOfLivingEarth::RockArmor>();
	buff->attachTo(*hero);
	const spd::Ref<TestMob> enemy = spd::makeRef<TestMob>();
	enemy->alignment = actors::Char::Alignment::ENEMY;
	checkEq(probe.applyArmorGain(enemy.get(), buff, nullptr, 10), 10,
	        "an enemy grants the full damage as armor");
	checkEq(buff->armor, 10, "the armor is added");

	// An ally grants none.
	enemy->alignment = actors::Char::Alignment::ALLY;
	checkEq(probe.applyArmorGain(enemy.get(), buff, nullptr, 10), 0,
	        "an ally grants no armor");
	checkEq(buff->armor, 10, "an ally leaves the armor alone");

	// A neutral non-Mimic grants none.
	enemy->alignment = actors::Char::Alignment::NEUTRAL;
	checkEq(probe.applyArmorGain(enemy.get(), buff, nullptr, 10), 0,
	        "a neutral non-Mimic grants no armor");

	// A neutral Mimic does grant armor.
	const spd::Ref<NamedMob> mimic = spd::makeRef<NamedMob>(kMimic);
	mimic->alignment = actors::Char::Alignment::NEUTRAL;
	checkEq(probe.applyArmorGain(mimic.get(), buff, nullptr, 4), 4,
	        "a hiding Mimic grants armor");

	// The guardian itself always grants armor, even as an ally.
	const spd::Ref<wands::WandOfLivingEarth::EarthGuardian> guardian =
		spd::makeRef<wands::WandOfLivingEarth::EarthGuardian>();
	guardian->alignment = actors::Char::Alignment::ALLY;
	checkEq(probe.applyArmorGain(guardian.get(), buff, guardian.get(), 5), 5,
	        "shooting the guardian grants armor");

	LivingEarthProbe::clearCurUser();
}

void testLivingEarthPlaceGuardian() {
	openLevel();

	LivingEarthProbe probe;
	probe.level(2);

	const spd::Ref<actors::hero::Hero> hero = spd::makeRef<actors::hero::Hero>();
	hero->pos = cell(1, 1);
	LivingEarthProbe::setCurUser(hero.get());

	const int32_t target = cell(6, 4);
	const mechanics::Ballistica bolt(hero->pos, target,
	                                 mechanics::Ballistica::STOP_TARGET);

	// Empty target cell: the guardian lands exactly there.
	const spd::Ref<wands::WandOfLivingEarth::EarthGuardian> guardian =
		spd::makeRef<wands::WandOfLivingEarth::EarthGuardian>();
	check(probe.placeGuardian(bolt, nullptr, guardian),
	      "placement succeeds on an empty cell");
	checkEq(guardian->pos, target, "the guardian takes the collision cell");
	check(spdn::Dungeon::level->mobs.contains(spd::Ref<mobs::Mob>(guardian)),
	      "the guardian joins the level's mobs");

	// Occupied target cell: the guardian takes the free neighbour nearest to
	// the user.
	const spd::Ref<TestMob> enemy = spd::makeRef<TestMob>();
	enemy->pos = target;
	actors::Actor::add(enemy);
	enemy->alignment = actors::Char::Alignment::ENEMY;

	const spd::Ref<wands::WandOfLivingEarth::EarthGuardian> guardian2 =
		spd::makeRef<wands::WandOfLivingEarth::EarthGuardian>();
	check(probe.placeGuardian(bolt, enemy.get(), guardian2),
	      "placement succeeds beside an occupied cell");
	check(guardian2->pos != target, "the guardian is not on the enemy");
	check(spdn::Dungeon::level->adjacent(guardian2->pos, target),
	      "the guardian is adjacent to the enemy");
	check(guardian2->isTargeting(enemy.get()),
	      "the guardian aggros the enemy");

	// No free cell at all: the caller must not spawn the guardian.
	for (const int32_t n : watabou::PathFinder::NEIGHBOURS9) {
		spdn::Dungeon::level->passable[static_cast<size_t>(target + n)] = 0;
	}
	const spd::Ref<wands::WandOfLivingEarth::EarthGuardian> guardian3 =
		spd::makeRef<wands::WandOfLivingEarth::EarthGuardian>();
	check(!probe.placeGuardian(bolt, enemy.get(), guardian3),
	      "placement fails when every neighbour is blocked");
	check(!spdn::Dungeon::level->mobs.contains(spd::Ref<mobs::Mob>(guardian3)),
	      "a failed placement does not add the guardian");

	LivingEarthProbe::clearCurUser();
}

// ---------------------------------------------------------------------------
// WandOfLivingEarth: the MagesStaff onHit proc
// ---------------------------------------------------------------------------

void testLivingEarthOnHit() {
	openLevel();

	LivingEarthProbe probe;
	probe.level(1);

	const spd::Ref<TestMob> attacker = spd::makeRef<TestMob>();
	const spd::Ref<wands::WandOfLivingEarth::RockArmor> armor =
		spd::makeRef<wands::WandOfLivingEarth::RockArmor>();
	armor->attachTo(*attacker);

	// armor = round(damage*0.33*1) = round(3.3) = 3.
	probe.onHit(attacker.get(), nullptr, 10);
	checkEq(armor->armor, 3, "onHit adds round(damage*0.33) to RockArmor");

	// With a guardian on the level, the armor goes to its HP instead.
	installHero(4);
	const spd::Ref<wands::WandOfLivingEarth::EarthGuardian> guardian =
		spd::makeRef<wands::WandOfLivingEarth::EarthGuardian>();
	spdn::Dungeon::level->mobs.add(guardian);

	probe.onHit(attacker.get(), nullptr, 10);
	checkEq(guardian->wandLevel, 1, "the guardian learns the wand level");
	checkEq(guardian->HT, 16 + 8 * 1, "the guardian's HT grows");
	checkEq(guardian->HP, 3, "the guardian's HP grows by the armor");
}

// ---------------------------------------------------------------------------
// Save round-trips
// ---------------------------------------------------------------------------

void testWandBundles() {
	resetWorld();

	wands::WandOfCorruption corruption;
	corruption.level(2);
	corruption.levelKnown = true;
	corruption.curCharges = 4;
	corruption.curChargeKnown = true;
	corruption.partialCharge = 0.5f;

	spd::Bundle saved;
	corruption.storeInBundle(saved);
	wands::WandOfCorruption restoredCorruption;
	restoredCorruption.restoreFromBundle(saved);
	checkEq(restoredCorruption.level(), 2, "restored corruption level");
	checkEq(restoredCorruption.maxCharges, 4, "restored corruption maxCharges");
	checkEq(restoredCorruption.curCharges, 4, "restored corruption curCharges");
	check(restoredCorruption.curChargeKnown, "restored curChargeKnown");
	checkNear(restoredCorruption.partialCharge, 0.5f,
	          "restored corruption partialCharge");

	wands::WandOfLivingEarth earth;
	earth.level(1);
	earth.levelKnown = true;
	earth.curCharges = 3;

	spd::Bundle savedEarth;
	earth.storeInBundle(savedEarth);
	wands::WandOfLivingEarth restoredEarth;
	restoredEarth.restoreFromBundle(savedEarth);
	checkEq(restoredEarth.level(), 1, "restored living earth level");
	checkEq(restoredEarth.curCharges, 3, "restored living earth curCharges");
}

}  // namespace

int main() {
	testConstruction();
	testCorruptionTables();
	testCorruptionResistance();
	testCorruptionDebuffEnemy();
	testCorruptionCorrupt();
	testCorruptionOnHit();
	testRockArmor();
	testEarthGuardian();
	testEarthGuardianWandering();
	testLivingEarthArmorGain();
	testLivingEarthPlaceGuardian();
	testLivingEarthOnHit();
	testWandBundles();

	if (g_failures == 0) {
		std::printf("test_wave27_wands: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave27_wands: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
