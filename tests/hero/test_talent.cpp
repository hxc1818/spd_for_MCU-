// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent
// and the Hero talent seam.
//
// WHAT THIS PINS
//  1. The enum table against tests/hero/talent_golden.txt, which is generated
//     from the UNMODIFIED upstream Talent.java: 160 constants in declaration
//     order, each name/icon/maxPoints; MAX_TALENT_TIERS and the six tier
//     thresholds.
//  2. The tier/class-affinity tables (CLASS_T<n>/SUBCLASS_T<n> golden lines)
//     against initClassTalents/initSubclassTalents: same talents, same
//     LinkedHashMap insertion order, for all six hero classes and all twelve
//     subclasses.
//  3. Hero's talent state: the empty defaults, pointsInTalent/hasTalent,
//     upgradeTalent, talentPointsSpent and talentPointsAvailable (all four
//     threshold regions, the tier-3 subclass gate and the tier-4 ability gate).
//  4. Each nested Talent$X buff: its registered Java binary name, its icon id,
//     buffType/actPriority defaults, its exact bundle keys and a round-trip of
//     every saved field, and the timing behaviour that is real (FlavourBuff
//     expiry, PatientStrikeTracker's position check, ProtectiveShadowsTracker's
//     detach branch, counter accumulation).
//  5. The talent hooks that are representable: onFoodEaten's Haste /
//     PhysicalEmpower / WarriorFoodImmunity attachments, onPotionUsed's Liquid
//     Agility trackers, onTalentUpgraded's Protective Shadows attach,
//     onAttackProc's tracker math and itemIDSpeedFactor's multipliers.
//  6. Messages: title/desc/meta_desc resolution for real talents.
//  7. Hero save round-trip of talent points and the class-affinity filter.
//
// The fatal/unported branches live in test_talent_fatal.cpp. No exceptions,
// no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "HeroFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PhysicalEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace abilities = hero::abilities;
namespace talent = hero::talent;
namespace items = game::items;
namespace ui = game::ui;
namespace messages = game::messages;

using actors::Actor;
using actors::Char;
using buffs::Buff;
using hero::Hero;
using hero::HeroClass;
using hero::HeroSubClass;
using hero::Talent;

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
	if (!(got == spd::String(want))) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

int32_t bits(float f) {
	int32_t b;
	std::memcpy(&b, &f, sizeof(b));
	return b;
}

void checkBits(float got, float want, const char* what) {
	++g_checks;
	if (bits(got) != bits(want)) {
		std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
		             static_cast<unsigned>(bits(got)),
		             static_cast<unsigned>(bits(want)));
		++g_failures;
	}
}

// A concrete non-hero Char for tracker targets and attack enemies.
class TestChar : public Char {
public:
	bool act() override { return false; }
	const char* javaClassName() const override {
		return "com.testtalent.TestChar";
	}
};

// Exposes Actor::spend (protected in Java too) so the test can age a buff,
// exactly like tests/buffs/test_buff.cpp's FlavourTestBuff.
class SpendableLethalMomentumTracker : public talent::LethalMomentumTracker {
public:
	using Actor::spend;
};

// A concrete ArmorAbility: the base's talents()/activate() are the only
// abstract members. It is never registered -- it only exercises the base.
class TestArmorAbility : public abilities::ArmorAbility {
public:
	const char* javaClassName() const override {
		return "com.testtalent.TestArmorAbility";
	}
	std::vector<Talent> talents() override {
		return {Talent::BODY_SLAM, Talent::IMPACT_WAVE, Talent::HEROIC_ENERGY};
	}

protected:
	void activate(items::armor::ClassArmor& armor, Hero& target,
	              int32_t cell) override {
		(void)armor;
		(void)target;
		(void)cell;
	}
};

// The Ref-owned hero used by the hook tests; Dungeon.hero points at it.
spd::Ref<testhero::TestHero> makeHero() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestHero> h =
		spd::makeRef<testhero::TestHero>();
	game::Dungeon::hero = h;
	// Dungeon.hero as a Char needs the provider seam; resetWorld clears both.
	testhero::heroSlot() = h.get();
	game::Dungeon::setHeroCharProvider(&testhero::heroProvider);
	return h;
}

void giveTalent(Hero& h, Talent t) {
	h.upgradeTalent(t);
}

// ---------------------------------------------------------------------------
// 1. Golden table
// ---------------------------------------------------------------------------

struct GoldenTalent {
	std::string name;
	int32_t icon = 0;
	int32_t maxPoints = 0;
};

struct Golden {
	int32_t count = 0;
	int32_t maxTiers = 0;
	std::vector<int32_t> thresholds;
	std::vector<GoldenTalent> talents;
	// CLASS_T<n>/SUBCLASS_T<n>: [table][className][tier] -> talent names.
	std::map<std::string, std::map<std::string, std::map<int, std::vector<std::string>>>>
		affinity;
	bool ok = false;
};

Golden readGolden() {
	Golden g;
	std::ifstream in(std::string(SPD_SOURCE_DIR) +
	                 "/tests/hero/talent_golden.txt");
	if (!in) {
		std::fprintf(stderr, "FAIL: cannot open talent_golden.txt\n");
		++g_failures;
		return g;
	}
	std::string line;
	while (std::getline(in, line)) {
		if (line.empty() || line[0] == '#') continue;
		std::istringstream ss(line);
		std::string tag;
		ss >> tag;
		if (tag == "COUNT") {
			ss >> g.count;
		} else if (tag == "MAX_TALENT_TIERS") {
			ss >> g.maxTiers;
		} else if (tag == "TIER_THRESHOLDS") {
			int32_t v = 0;
			while (ss >> v) g.thresholds.push_back(v);
		} else if (tag == "TALENT") {
			int32_t ordinal = 0;
			GoldenTalent t;
			ss >> ordinal >> t.name >> t.icon >> t.maxPoints;
			if (ordinal != static_cast<int32_t>(g.talents.size())) {
				std::fprintf(stderr, "FAIL: golden ordinal gap\n");
				++g_failures;
			}
			g.talents.push_back(t);
		} else if (tag.rfind("CLASS_T", 0) == 0 ||
		           tag.rfind("SUBCLASS_T", 0) == 0) {
			const std::string table =
				tag.rfind("CLASS_T", 0) == 0 ? "CLASS" : "SUBCLASS";
			const int tier = std::atoi(tag.c_str() + tag.rfind('T') + 1);
			std::string cls;
			ss >> cls;
			std::vector<std::string>& names =
				g.affinity[table][cls][tier];
			std::string n;
			while (ss >> n) names.push_back(n);
		}
	}
	g.ok = true;
	return g;
}

void testGoldenTable(const Golden& g) {
	check(g.ok, "golden parsed");
	checkEq(g.count, hero::TALENT_COUNT, "golden COUNT == TALENT_COUNT");
	checkEq(static_cast<long long>(g.talents.size()),
	        hero::TALENT_COUNT, "golden rows == TALENT_COUNT");
	checkEq(g.maxTiers, talent::MAX_TALENT_TIERS, "MAX_TALENT_TIERS");
	check(g.thresholds.size() == 6, "golden has six tier thresholds");
	for (size_t i = 0; i < g.thresholds.size() && i < 6; ++i) {
		checkEq(talent::TALENT_TIER_LEVEL_THRESHOLDS[i],
		        g.thresholds[i], "tier threshold");
	}

	for (size_t i = 0; i < g.talents.size(); ++i) {
		const Talent t = static_cast<Talent>(i);
		const GoldenTalent& row = g.talents[i];
		check(std::strcmp(hero::talentName(t), row.name.c_str()) == 0,
		      "golden name/order");
		checkEq(hero::TALENT_TABLE[i].icon, row.icon, "golden icon");
		checkEq(hero::talentMaxPoints(t), row.maxPoints,
		        "golden maxPoints");
	}
	check(std::strcmp(hero::talentName(Talent::HEARTY_MEAL),
	                  "HEARTY_MEAL") == 0,
	      "first constant is HEARTY_MEAL");
	check(std::strcmp(hero::talentName(Talent::RATFORCEMENTS),
	                  "RATFORCEMENTS") == 0,
	      "last constant is RATFORCEMENTS");

	// Enum.valueOf and the non-throwing restore variant.
	check(hero::talentValueOf("STRONGMAN") == Talent::STRONGMAN,
	      "valueOf STRONGMAN");
	Talent out = Talent::HEARTY_MEAL;
	check(hero::talentTryValueOf("CLEANSE", out) && out == Talent::CLEANSE,
	      "tryValueOf CLEANSE");
	Talent untouched = Talent::BLESS;
	check(!hero::talentTryValueOf("NOT_A_TALENT", untouched) &&
	          untouched == Talent::BLESS,
	      "tryValueOf unknown leaves out untouched");
	check(!hero::talentTryValueOf(nullptr, untouched),
	      "tryValueOf null is false");
}

// ---------------------------------------------------------------------------
// 2. Affinity tables
// ---------------------------------------------------------------------------

std::vector<std::string> keysOf(
	const spd::LinkedHashMap<Talent, int32_t>& tier) {
	std::vector<std::string> out;
	for (const Talent t : tier.keySet()) out.push_back(hero::talentName(t));
	return out;
}

void checkTier(const spd::LinkedHashMap<Talent, int32_t>& tier,
               const std::vector<std::string>& want, const char* what) {
	const std::vector<std::string> got = keysOf(tier);
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s\n  got:", what);
		for (const std::string& s : got) std::fprintf(stderr, " %s", s.c_str());
		std::fprintf(stderr, "\n  want:");
		for (const std::string& s : want) std::fprintf(stderr, " %s", s.c_str());
		std::fprintf(stderr, "\n");
		++g_failures;
	}
}

void testAffinity(const Golden& g) {
	for (int32_t c = 0; c < hero::HERO_CLASS_COUNT; ++c) {
		const HeroClass cls = static_cast<HeroClass>(c);
		const std::string name = hero::heroClassName(cls);
		spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>> tiers;
		talent::initClassTalents(cls, tiers);
		checkEq(tiers.size(), talent::MAX_TALENT_TIERS,
		        "initClassTalents pads to four tiers");

		const auto byClass = g.affinity.find("CLASS");
		if (byClass == g.affinity.end()) continue;
		const auto byName = byClass->second.find(name);
		if (byName == byClass->second.end()) {
			std::fprintf(stderr, "FAIL: golden lacks class %s\n",
			             name.c_str());
			++g_failures;
			continue;
		}
		for (const auto& tier : byName->second) {
			checkTier(tiers.get(tier.first - 1), tier.second,
			          "class tier table");
		}
	}

	for (int32_t s = 0; s < hero::HERO_SUB_CLASS_COUNT; ++s) {
		const HeroSubClass cls = static_cast<HeroSubClass>(s);
		if (cls == HeroSubClass::NONE) continue;
		const std::string name = hero::heroSubClassName(cls);
		spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>> tiers;
		talent::initSubclassTalents(cls, tiers);
		checkEq(tiers.size(), talent::MAX_TALENT_TIERS,
		        "initSubclassTalents pads to four tiers");

		const auto byClass = g.affinity.find("SUBCLASS");
		if (byClass == g.affinity.end()) continue;
		const auto byName = byClass->second.find(name);
		if (byName == byClass->second.end()) {
			std::fprintf(stderr, "FAIL: golden lacks subclass %s\n",
			             name.c_str());
			++g_failures;
			continue;
		}
		for (const auto& tier : byName->second) {
			checkTier(tiers.get(tier.first - 1), tier.second,
			          "subclass tier table");
		}
	}

	// initSubclassTalents(NONE) is Java's early return: no padding.
	spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>> none;
	talent::initSubclassTalents(HeroSubClass::NONE, none);
	checkEq(none.size(), 0, "NONE subclass returns before padding");
}

// ---------------------------------------------------------------------------
// 3. Hero talent state
// ---------------------------------------------------------------------------

void testHeroTalentState() {
	const spd::Ref<testhero::TestHero> h = makeHero();

	check(h->talents.isEmpty(), "fresh hero has no talent tiers");
	checkEq(h->pointsInTalent(Talent::HEARTY_MEAL), 0, "default points 0");
	check(!h->hasTalent(Talent::HEARTY_MEAL), "default hasTalent false");

	talent::initClassTalents(*h);  // ROGUE
	checkEq(h->talents.size(), 4, "initClassTalents gives four tiers");
	checkEq(h->pointsInTalent(Talent::CACHED_RATIONS), 0,
	        "listed talent starts at 0");
	checkEq(h->pointsInTalent(Talent::HEARTY_MEAL), 0,
	        "unlisted talent answers 0");

	h->upgradeTalent(Talent::CACHED_RATIONS);
	checkEq(h->pointsInTalent(Talent::CACHED_RATIONS), 1, "upgrade adds one");
	check(h->hasTalent(Talent::CACHED_RATIONS), "hasTalent after upgrade");
	checkEq(h->talentPointsSpent(1), 1, "points spent counts the tier");
	h->upgradeTalent(Talent::CACHED_RATIONS);
	checkEq(h->pointsInTalent(Talent::CACHED_RATIONS), 2, "upgrade twice");

	const int32_t* const thresholds = talent::TALENT_TIER_LEVEL_THRESHOLDS;
	(void)thresholds;

	// talentPointsAvailable, Java's formula (:399-407), tier 1:
	//   lvl 2+: 1 + lvl - thresholds[1] - spent   (below thresholds[2])
	//   lvl 7+: thresholds[2] - thresholds[1] - spent
	// At lvl 1 Java takes the else branch too (1 < thresholds[1]-1 is false),
	// so an already-spent point makes the answer NEGATIVE -- Java's quirk,
	// pinned here rather than "fixed".
	h->lvl = 1;
	checkEq(h->talentPointsAvailable(1), -2, "tier 1 at lvl 1, 2 spent");
	h->lvl = 2;
	checkEq(h->talentPointsAvailable(1), -1, "tier 1 at lvl 2, 2 spent");
	h->lvl = 3;
	checkEq(h->talentPointsAvailable(1), 0, "tier 1 at lvl 3, 2 spent");
	h->lvl = 7;
	checkEq(h->talentPointsAvailable(1), 3, "tier 1 at lvl 7, 2 spent");
	h->lvl = 30;
	checkEq(h->talentPointsAvailable(1), 3, "tier 1 capped by tier size");
	checkEq(h->bonusTalentPoints(1), 0, "no divine inspiration bonus");

	// Tier 3 needs a subclass; tier 4 needs an armor ability.
	h->subClass = HeroSubClass::NONE;
	h->lvl = 13;
	checkEq(h->talentPointsAvailable(3), 0, "tier 3 gated without subclass");
	h->subClass = HeroSubClass::ASSASSIN;
	checkEq(h->talentPointsAvailable(3), 1, "tier 3 at lvl 13");

	check(h->armorAbility == nullptr, "no armor ability by default");
	checkEq(h->talentPointsAvailable(4), 0, "tier 4 gated without ability");
	h->armorAbility = spd::makeRef<TestArmorAbility>();
	h->lvl = 21;
	checkEq(h->talentPointsAvailable(4), 1, "tier 4 at lvl 21");

	// initArmorTalents places the ability's whole talent array in tier 4.
	spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>> tiers;
	talent::initArmorTalents(*h->armorAbility, tiers);
	checkEq(tiers.size(), 4, "initArmorTalents pads");
	const std::vector<std::string> t4 = keysOf(tiers.get(3));
	check(t4.size() == 3 && t4[0] == "BODY_SLAM" && t4[1] == "IMPACT_WAVE" &&
	          t4[2] == "HEROIC_ENERGY",
	      "armor ability talents land in tier 4 in order");

	// STRONGMAN really feeds STR() now.
	h->talents.clear();
	h->heroClass = HeroClass::WARRIOR;
	talent::initClassTalents(*h);
	h->STR_ = 20;
	checkEq(h->STR(), 20, "STR unchanged without STRONGMAN");
	h->upgradeTalent(Talent::STRONGMAN);
	// floor(20 * (0.03 + 0.05*1)) == floor(1.6) == 1
	checkEq(h->STR(), 21, "STRONGMAN +1 adds floor(STR*0.08)");
}

// ---------------------------------------------------------------------------
// 4. Nested buffs
// ---------------------------------------------------------------------------

const char* const kNestedNames[] = {
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"ImprovisedProjectileCooldown",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LethalMomentumTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"StrikingWaveTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"WandPreservationCounter",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"EmpoweredStrikeTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"ProtectiveShadowsTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"BountyHunterTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"RejuvenatingStepsCooldown",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"RejuvenatingStepsFurrow",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SeerShotCooldown",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SpiritBladesTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"PatientStrikeTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"AggressiveBarrierCooldown",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LiquidAgilEVATracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LiquidAgilACCTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LethalHasteCooldown",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SwiftEquipCooldown",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"DeadlyFollowupTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"PreciseAssaultTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"VariedChargeTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CombinedLethalityAbilityTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CombinedEnergyAbilityTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CounterAbilityTacker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SatiatedSpellsTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SearingLightCooldown",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CachedRationsDropped",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"NatureBerriesDropped",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"WarriorFoodImmunity",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"ProvokedAngerTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LingeringMagicTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SuckerPunchTracker",
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"FollowupStrikeTracker",
};

void testNestedRegistry() {
	testhero::resetWorld();
	checkEq(static_cast<long long>(sizeof(kNestedNames) /
	                               sizeof(kNestedNames[0])),
	        32, "32 nested classes listed");
	for (const char* name : kNestedNames) {
		spd::Bundlable* const raw = spd::newInstance(name);
		check(raw != nullptr, "nested class is registered");
		if (raw == nullptr) continue;
		check(std::strcmp(raw->javaClassName(), name) == 0,
		      "registered under its Java binary name");
		delete raw;
	}
}

void testNestedDefaults() {
	testhero::resetWorld();

	const auto improvised =
		spd::makeRef<talent::ImprovisedProjectileCooldown>();
	checkEq(improvised->icon(), ui::BuffIndicator::TIME,
	        "ImprovisedProjectileCooldown icon");
	checkBits(improvised->iconFadePercent(), 1.0f / 50.0f,
	          "ImprovisedProjectileCooldown fade at vc=1");

	const auto patient = spd::makeRef<talent::PatientStrikeTracker>();
	check(patient->type == Buff::buffType::POSITIVE,
	      "PatientStrikeTracker POSITIVE");
	checkEq(patient->icon(), ui::BuffIndicator::TIME,
	        "PatientStrikeTracker icon");

	const auto clever = spd::makeRef<talent::LiquidAgilACCTracker>();
	check(clever->type == Buff::buffType::POSITIVE,
	      "LiquidAgilACCTracker POSITIVE");
	checkEq(clever->icon(), ui::BuffIndicator::INVERT_MARK,
	        "LiquidAgilACCTracker icon");
	checkBits(clever->iconFadePercent(), 1.0f - 1.0f / 5.0f,
	          "LiquidAgilACCTracker fade at vc=1");

	const auto eva = spd::makeRef<talent::LiquidAgilEVATracker>();
	checkEq(eva->actPriority(), Actor::HERO_PRIO + 1,
	        "LiquidAgilEVATracker priority");
	const auto food = spd::makeRef<talent::WarriorFoodImmunity>();
	checkEq(food->actPriority(), Actor::HERO_PRIO + 1,
	        "WarriorFoodImmunity priority");

	const auto rations = spd::makeRef<talent::CachedRationsDropped>();
	check(rations->revivePersists, "CachedRationsDropped revivePersists");
	const auto berries = spd::makeRef<talent::NatureBerriesDropped>();
	check(berries->revivePersists, "NatureBerriesDropped revivePersists");
	const auto furrow = spd::makeRef<talent::RejuvenatingStepsFurrow>();
	check(furrow->revivePersists, "RejuvenatingStepsFurrow revivePersists");
	const auto wandPres =
		spd::makeRef<talent::WandPreservationCounter>();
	check(wandPres->revivePersists, "WandPreservationCounter revivePersists");

	const auto provoke = spd::makeRef<talent::ProvokedAngerTracker>();
	check(provoke->type == Buff::buffType::POSITIVE,
	      "ProvokedAngerTracker POSITIVE");
	checkEq(provoke->icon(), 45, "ProvokedAngerTracker uses WEAPON");
	const auto lingering = spd::makeRef<talent::LingeringMagicTracker>();
	checkEq(lingering->icon(), 45, "LingeringMagicTracker uses WEAPON");
	const auto satiated = spd::makeRef<talent::SatiatedSpellsTracker>();
	checkEq(satiated->icon(), 75, "SatiatedSpellsTracker uses SPELL_FOOD");

	const auto swift = spd::makeRef<talent::SwiftEquipCooldown>();
	check(!swift->hasSecondUse(), "SwiftEquipCooldown second use default");
	checkBits(swift->iconFadePercent(), 1.0f / 20.0f,
	          "SwiftEquipCooldown fade at vc=1");

	const auto lethalHaste = spd::makeRef<talent::LethalHasteCooldown>();
	checkBits(lethalHaste->iconFadePercent(), 1.0f / 100.0f,
	          "LethalHasteCooldown fade at vc=1");
	const auto aggressive =
		spd::makeRef<talent::AggressiveBarrierCooldown>();
	checkBits(aggressive->iconFadePercent(), 1.0f / 50.0f,
	          "AggressiveBarrierCooldown fade at vc=1");
	const auto searing = spd::makeRef<talent::SearingLightCooldown>();
	checkBits(searing->iconFadePercent(), 1.0f / 20.0f,
	          "SearingLightCooldown fade at vc=1");

	const auto precise = spd::makeRef<talent::PreciseAssaultTracker>();
	check(precise->type == Buff::buffType::POSITIVE,
	      "PreciseAssaultTracker POSITIVE");
	const auto deadly = spd::makeRef<talent::DeadlyFollowupTracker>();
	check(deadly->type == Buff::buffType::POSITIVE,
	      "DeadlyFollowupTracker POSITIVE");
	checkEq(deadly->buffObject(), 0, "DeadlyFollowupTracker object default");

	const auto followup = spd::makeRef<talent::FollowupStrikeTracker>();
	check(followup->type == Buff::buffType::POSITIVE,
	      "FollowupStrikeTracker POSITIVE");
	checkEq(followup->buffObject(), 0, "FollowupStrikeTracker object default");
}

// Every nested buff that overrides store/restore gets its exact keys and a
// round-trip of every saved field.
void testNestedBundleRoundTrips() {
	testhero::resetWorld();

	{
		const auto b = spd::makeRef<talent::ProtectiveShadowsTracker>();
		spd::Bundle saved;
		b->storeInBundle(saved);
		check(saved.contains("barrier_inc"), "ProtectiveShadows saves barrier_inc");
		checkBits(saved.getFloat("barrier_inc"), 0.5f,
		          "barrier_inc default 0.5");
	}
	{
		const auto b = spd::makeRef<talent::PatientStrikeTracker>();
		b->pos = 42;
		spd::Bundle saved;
		b->storeInBundle(saved);
		checkEq(saved.getInt("pos"), 42, "PatientStrike saves pos");
		const auto b2 = spd::makeRef<talent::PatientStrikeTracker>();
		b2->restoreFromBundle(saved);
		checkEq(b2->pos, 42, "PatientStrike restores pos");
	}
	{
		const auto b = spd::makeRef<talent::LiquidAgilACCTracker>();
		b->uses = 7;
		spd::Bundle saved;
		b->storeInBundle(saved);
		checkEq(saved.getInt("uses"), 7, "LiquidAgilACC saves uses");
		const auto b2 = spd::makeRef<talent::LiquidAgilACCTracker>();
		b2->restoreFromBundle(saved);
		checkEq(b2->uses, 7, "LiquidAgilACC restores uses");
	}
	{
		const auto b = spd::makeRef<talent::SwiftEquipCooldown>();
		b->secondUse = true;
		spd::Bundle saved;
		b->storeInBundle(saved);
		check(saved.getBoolean("second_use"), "SwiftEquip saves second_use");
		const auto b2 = spd::makeRef<talent::SwiftEquipCooldown>();
		b2->restoreFromBundle(saved);
		check(b2->hasSecondUse(), "SwiftEquip restores second_use");
	}
	{
		const auto b = spd::makeRef<talent::DeadlyFollowupTracker>();
		b->object = 9;
		spd::Bundle saved;
		b->storeInBundle(saved);
		checkEq(saved.getInt("object"), 9, "DeadlyFollowup saves object");
		const auto b2 = spd::makeRef<talent::DeadlyFollowupTracker>();
		b2->restoreFromBundle(saved);
		checkEq(b2->object, 9, "DeadlyFollowup restores object");
		checkEq(b2->buffObject(), 9, "DeadlyFollowup exposes buffObject");
	}
	{
		const auto b = spd::makeRef<talent::FollowupStrikeTracker>();
		b->object = 11;
		spd::Bundle saved;
		b->storeInBundle(saved);
		checkEq(saved.getInt("object"), 11, "FollowupStrike saves object");
		const auto b2 = spd::makeRef<talent::FollowupStrikeTracker>();
		b2->restoreFromBundle(saved);
		checkEq(b2->object, 11, "FollowupStrike restores object");
		checkEq(b2->buffObject(), 11, "FollowupStrike exposes buffObject");
	}
	{
		const auto b = spd::makeRef<talent::VariedChargeTracker>();
		const spd::Class* const dagger = spd::findClass(
			"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
			"Dagger");
		check(dagger != nullptr, "Dagger class is registered");
		b->weapon = dagger;
		spd::Bundle saved;
		b->storeInBundle(saved);
		check(saved.contains("weapon"), "VariedCharge saves weapon");
		const auto b2 = spd::makeRef<talent::VariedChargeTracker>();
		b2->restoreFromBundle(saved);
		check(b2->weapon == dagger, "VariedCharge restores weapon");
	}
	{
		const auto b = spd::makeRef<talent::CombinedEnergyAbilityTracker>();
		b->monkAbilused = true;
		b->wepAbilUsed = true;
		spd::Bundle saved;
		b->storeInBundle(saved);
		check(saved.getBoolean("monk_abil_used") &&
		          saved.getBoolean("wep_abil_used"),
		      "CombinedEnergy saves both flags");
		const auto b2 = spd::makeRef<talent::CombinedEnergyAbilityTracker>();
		b2->restoreFromBundle(saved);
		check(b2->monkAbilused && b2->wepAbilUsed,
		      "CombinedEnergy restores both flags");
	}

	// A fieldless nested buff stores exactly Actor's time/id (like Slow).
	{
		const auto b = spd::makeRef<talent::LethalMomentumTracker>();
		spd::Bundle saved;
		b->storeInBundle(saved);
		const std::vector<std::string> keys = saved.getKeys();
		check(keys.size() == 2 && saved.contains("time") && saved.contains("id"),
		      "fieldless tracker stores only Actor's time/id");
	}
}

// The timing that is real: FlavourBuff expiry, the position check, the
// protective-shadows detach branch and CounterBuff accumulation.
void testNestedTiming() {
	testhero::resetWorld();
	const auto target = spd::makeRef<TestChar>();
	target->pos = 10;

	{
		const auto b = spd::makeRef<SpendableLethalMomentumTracker>();
		check(b->attachTo(*target), "tracker attaches");
		b->spend(2.5f);
		checkBits(b->cooldown(), 2.5f, "spend sets the cooldown");
		b->act();  // FlavourBuff: detach + true
		check(target->buff(kNestedNames[1]) == nullptr,
		      "FlavourBuff tracker detaches on act");
	}
	{
		const auto b = spd::makeRef<talent::PatientStrikeTracker>();
		check(b->attachTo(*target), "PatientStrike attaches");
		b->pos = target->pos;
		check(b->act(), "PatientStrike act returns true");
		check(target->buff(kNestedNames[11]) != nullptr,
		      "PatientStrike stays while the hero did not move");
		checkBits(b->cooldown(), Actor::TICK,
		          "PatientStrike spends one tick");
		target->pos = 11;
		b->act();
		check(target->buff(kNestedNames[11]) == nullptr,
		      "PatientStrike detaches after a move");
	}
	{
		// No talent: act() takes the else branch and detaches.
		const auto h = spd::makeRef<Hero>();
		const auto b = spd::makeRef<talent::ProtectiveShadowsTracker>();
		check(b->attachTo(*h), "ProtectiveShadows attaches");
		b->act();
		check(h->buff(kNestedNames[5]) == nullptr,
		      "ProtectiveShadows detaches without the talent");
	}
	{
		const auto b = spd::makeRef<talent::WandPreservationCounter>();
		b->countUp(2.5f);
		b->countDown(0.5f);
		checkBits(b->count(), 2.0f, "counter accumulates exactly");
	}
}

// ---------------------------------------------------------------------------
// 5. Hooks
// ---------------------------------------------------------------------------

void testFoodHooks() {
	{
		// INVIGORATING_MEAL attaches Haste for 0.67 + points turns.
		const spd::Ref<testhero::TestHero> h = makeHero();
		h->heroClass = HeroClass::HUNTRESS;
		talent::initClassTalents(*h);
		giveTalent(*h, Talent::INVIGORATING_MEAL);
		const auto food = spd::makeRef<items::Item>();
		talent::onFoodEaten(*h, 100.0f, *food);
		const spd::Ref<Buff> haste = h->buff(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste");
		check(haste != nullptr, "INVIGORATING_MEAL attaches Haste");
		if (haste != nullptr) {
			checkBits(haste->cooldown(), 0.67f + 1.0f,
			          "Haste lasts 0.67 + 1 turn");
		}
	}
	{
		// STRENGTHENING_MEAL attaches PhysicalEmpower(3, 1+points).
		const spd::Ref<testhero::TestHero> h = makeHero();
		h->heroClass = HeroClass::DUELIST;
		talent::initClassTalents(*h);
		giveTalent(*h, Talent::STRENGTHENING_MEAL);
		const auto food = spd::makeRef<items::Item>();
		talent::onFoodEaten(*h, 100.0f, *food);
		const spd::Ref<Buff> raw = h->buff(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
			"PhysicalEmpower");
		check(raw != nullptr, "STRENGTHENING_MEAL attaches PhysicalEmpower");
		if (raw != nullptr) {
			const auto empower =
				std::static_pointer_cast<buffs::PhysicalEmpower>(raw);
			checkEq(empower->dmgBoost, 3, "PhysicalEmpower damage");
			checkEq(empower->left, 2, "PhysicalEmpower hits");
		}
	}
	{
		// IRON_STOMACH attaches WarriorFoodImmunity only while cooldown > 0.
		const spd::Ref<testhero::TestHero> h = makeHero();
		h->heroClass = HeroClass::WARRIOR;
		talent::initClassTalents(*h);
		giveTalent(*h, Talent::IRON_STOMACH);
		const auto food = spd::makeRef<items::Item>();
		talent::onFoodEaten(*h, 100.0f, *food);
		check(h->buff(kNestedNames[27]) == nullptr,
		      "IRON_STOMACH does nothing at zero cooldown");
		h->spend(3.0f);
		talent::onFoodEaten(*h, 100.0f, *food);
		check(h->buff(kNestedNames[27]) != nullptr,
		      "IRON_STOMACH attaches WarriorFoodImmunity");
	}
}

void testPotionHook() {
	const spd::Ref<testhero::TestHero> h = makeHero();
	h->heroClass = HeroClass::DUELIST;
	talent::initClassTalents(*h);
	giveTalent(*h, Talent::LIQUID_AGILITY);
	talent::onPotionUsed(*h, 5, 2.0f);
	const spd::Ref<Buff> eva = h->buff(kNestedNames[13]);
	const spd::Ref<Buff> acc = h->buff(kNestedNames[14]);
	check(eva != nullptr, "LIQUID_AGILITY attaches the evasion tracker");
	check(acc != nullptr, "LIQUID_AGILITY attaches the accuracy tracker");
	if (acc != nullptr) {
		checkEq(std::static_pointer_cast<talent::LiquidAgilACCTracker>(acc)
		            ->uses,
		        2, "accuracy tracker uses = round(factor)");
	}
}

void testArmorAbilityChargeUse() {
	const spd::Ref<testhero::TestHero> h = makeHero();
	const auto abil = spd::makeRef<TestArmorAbility>();
	h->armorAbility = abil;
	spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>> tiers;
	talent::initArmorTalents(*h->armorAbility, tiers);
	h->talents = tiers;

	checkBits(abil->chargeUse(*h), 35.0f, "base charge use is 35");
	h->upgradeTalent(Talent::HEROIC_ENERGY);
	checkBits(abil->chargeUse(*h), 35.0f * 0.88f, "heroic energy 1");
	h->upgradeTalent(Talent::HEROIC_ENERGY);
	checkBits(abil->chargeUse(*h), 35.0f * 0.77f, "heroic energy 2");
	h->upgradeTalent(Talent::HEROIC_ENERGY);
	checkBits(abil->chargeUse(*h), 35.0f * 0.68f, "heroic energy 3");
	h->upgradeTalent(Talent::HEROIC_ENERGY);
	checkBits(abil->chargeUse(*h), 35.0f * 0.6f, "heroic energy 4");
}

void testHeroTalentSaveRoundTrip() {
	const spd::Ref<testhero::TestHero> h = makeHero();
	h->heroClass = HeroClass::WARRIOR;
	talent::initClassTalents(*h);
	// Over-max points: store writes the raw value, then clamps the live map
	// (Java's mutation, reproduced through the documented const_cast).
	h->talents.get(0).put(Talent::HEARTY_MEAL, 99);

	spd::Bundle saved;
	h->storeInBundle(saved);
	checkEq(saved.getBundle("talents_tier_1").getInt("HEARTY_MEAL"), 99,
	        "store writes the raw over-max value");
	checkEq(h->pointsInTalent(Talent::HEARTY_MEAL), 2,
	        "store clamps the live map back to maxPoints");

	testhero::TestHero restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.pointsInTalent(Talent::HEARTY_MEAL), 2,
	        "restore clamps to maxPoints");

	// The replacement map round-trips; initClassTalents then substitutes the
	// mapped talent for the original in its tier (Java :999-1003), so the
	// original's saved points are dropped -- pinned, not fixed.
	h->metamorphedTalents.put(Talent::HEARTY_MEAL, Talent::IRON_WILL);
	spd::Bundle replacementSaved;
	h->storeInBundle(replacementSaved);
	checkStr(spd::String(replacementSaved.getBundle("replacements")
	                        .getString("HEARTY_MEAL")),
	         "IRON_WILL", "replacements save the mapped name");
	testhero::TestHero metamorphed;
	metamorphed.restoreFromBundle(replacementSaved);
	check(metamorphed.metamorphedTalents.get(Talent::HEARTY_MEAL) ==
	          Talent::IRON_WILL,
	      "restore rebuilds the replacement map");
	checkEq(metamorphed.pointsInTalent(Talent::HEARTY_MEAL), 0,
	        "the replaced talent is no longer in the tiers");

	// An unknown talent name in a tier is reported and skipped, not fatal
	// (Java catches IllegalArgumentException in restoreTalentsFromBundle).
	spd::Bundle unknown;
	spd::Bundle tier;
	tier.putInt("NOT_A_TALENT", 1);
	unknown.putBundle("talents_tier_1", tier);
	testhero::TestHero tolerant;
	tolerant.restoreFromBundle(unknown);
	checkEq(tolerant.talents.size(), 4,
	        "unknown talent name still leaves the tiers initialized");
}

void testNestedRegistryRoundTrip() {
	testhero::resetWorld();
	const auto h = spd::makeRef<testhero::TestHero>();
	talent::initClassTalents(*h);  // the save writes all four tiers
	const auto tracker = buffs::Buff::affect<talent::FollowupStrikeTracker>(
		h, kNestedNames[31]);
	tracker->object = 5;

	spd::Bundle saved;
	h->storeInBundle(saved);
	std::string text;
	check(saved.write(text, false), "bundle writes");
	spd::Bundle reread;
	check(spd::Bundle::read(text, reread), "bundle reads");

	const auto h2 = spd::makeRef<testhero::TestHero>();
	h2->restoreFromBundle(reread);
	const spd::Ref<Buff> restored = h2->buff(kNestedNames[31]);
	check(restored != nullptr, "nested buff restored by registry name");
	if (restored != nullptr) {
		checkEq(std::static_pointer_cast<talent::FollowupStrikeTracker>(
		            restored)
		            ->object,
		        5, "nested buff field restored");
	}
}

void testTalentUpgradedHook() {
	const spd::Ref<testhero::TestHero> h = makeHero();
	h->heroClass = HeroClass::ROGUE;
	talent::initClassTalents(*h);
	h->invisible = 1;
	h->upgradeTalent(Talent::PROTECTIVE_SHADOWS);
	check(h->buff(kNestedNames[5]) != nullptr,
	      "PROTECTIVE_SHADOWS attaches its tracker while invisible");

	const spd::Ref<testhero::TestHero> h2 = makeHero();
	h2->heroClass = HeroClass::MAGE;
	talent::initClassTalents(*h2);
	h2->upgradeTalent(Talent::DESPERATE_POWER);  // updateQuickslot: no abort
	checkEq(h2->pointsInTalent(Talent::DESPERATE_POWER), 1,
	        "upgradeTalent increments the map");
}

void testAttackProc() {
	{
		const spd::Ref<testhero::TestHero> h = makeHero();
		h->heroClass = HeroClass::WARRIOR;
		talent::initClassTalents(*h);
		giveTalent(*h, Talent::PROVOKED_ANGER);
		const auto enemy = spd::makeRef<TestChar>();
		enemy->HP = 20;
		enemy->alignment = Char::Alignment::ENEMY;
		buffs::Buff::affect<talent::ProvokedAngerTracker>(
			h, kNestedNames[28]);
		const int32_t dmg = talent::onAttackProc(*h, *enemy, 10);
		checkEq(dmg, 13, "PROVOKED_ANGER adds 1+2*points");
		check(h->buff(kNestedNames[28]) == nullptr,
		      "PROVOKED_ANGER tracker detaches");
	}
	{
		const spd::Ref<testhero::TestHero> h = makeHero();
		h->heroClass = HeroClass::MAGE;
		talent::initClassTalents(*h);
		giveTalent(*h, Talent::LINGERING_MAGIC);
		giveTalent(*h, Talent::LINGERING_MAGIC);
		const auto enemy = spd::makeRef<TestChar>();
		enemy->HP = 20;
		enemy->alignment = Char::Alignment::ENEMY;
		buffs::Buff::affect<talent::LingeringMagicTracker>(
			h, kNestedNames[29]);
		const int32_t dmg = talent::onAttackProc(*h, *enemy, 10);
		checkEq(dmg, 12, "LINGERING_MAGIC at 2 points adds 2");
		check(h->buff(kNestedNames[29]) == nullptr,
		      "LINGERING_MAGIC tracker detaches");
	}
	{
		const spd::Ref<testhero::TestHero> h = makeHero();
		h->heroClass = HeroClass::DUELIST;
		talent::initClassTalents(*h);
		giveTalent(*h, Talent::DEADLY_FOLLOWUP);
		giveTalent(*h, Talent::DEADLY_FOLLOWUP);
		const auto enemy = spd::makeRef<TestChar>();
		enemy->HP = 20;
		enemy->alignment = Char::Alignment::ENEMY;
		const auto tracker = buffs::Buff::affect<talent::DeadlyFollowupTracker>(
			h, kNestedNames[17]);
		tracker->object = enemy->id();
		const int32_t dmg = talent::onAttackProc(*h, *enemy, 10);
		checkEq(dmg, 12, "DEADLY_FOLLOWUP at 2 points multiplies by 1.2");
	}
	{
		const spd::Ref<testhero::TestHero> h = makeHero();
		h->heroClass = HeroClass::HUNTRESS;
		talent::initClassTalents(*h);
		giveTalent(*h, Talent::FOLLOWUP_STRIKE);
		const auto enemy = spd::makeRef<TestChar>();
		enemy->HP = 20;
		enemy->alignment = Char::Alignment::ENEMY;
		const auto tracker =
			buffs::Buff::affect<talent::FollowupStrikeTracker>(
				h, kNestedNames[31]);
		tracker->object = enemy->id();
		const int32_t dmg = talent::onAttackProc(*h, *enemy, 10);
		checkEq(dmg, 12, "FOLLOWUP_STRIKE adds 1+points");
		check(h->buff(kNestedNames[31]) == nullptr,
		      "FOLLOWUP_STRIKE tracker detaches");
	}
}

void testRestAttachesPatientStrike() {	const spd::Ref<testhero::TestHero> h = makeHero();
	h->heroClass = HeroClass::DUELIST;
	talent::initClassTalents(*h);
	giveTalent(*h, Talent::PATIENT_STRIKE);
	h->pos = 12;
	h->rest(false);
	const spd::Ref<Buff> tracker = h->buff(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
		"PatientStrikeTracker");
	check(tracker != nullptr, "rest attaches PatientStrikeTracker");
	if (tracker != nullptr) {
		checkEq(std::static_pointer_cast<talent::PatientStrikeTracker>(tracker)
		            ->pos,
		        12, "PatientStrikeTracker records the hero position");
	}
}

void testItemIDSpeedFactor() {
	const spd::Ref<testhero::TestHero> h = makeHero();
	h->heroClass = HeroClass::WARRIOR;
	talent::initClassTalents(*h);
	giveTalent(*h, Talent::VETERANS_INTUITION);

	const auto dagger = spd::makeRef<items::weapon::melee::Dagger>();
	checkBits(talent::itemIDSpeedFactor(*h, *dagger), 1.75f,
	          "melee weapon id speed 1 + 0.75");
	const auto food = spd::makeRef<items::Item>();
	checkBits(talent::itemIDSpeedFactor(*h, *food), 1.0f,
	          "unaffected item keeps factor 1");
}

// ---------------------------------------------------------------------------
// 6. Messages
// ---------------------------------------------------------------------------

void testMessages() {
	testhero::resetWorld();
	checkStr(hero::talentTitle(Talent::HEARTY_MEAL), "hearty meal",
	         "title resolves");
	checkStr(hero::talentTitle(Talent::HEROIC_ENERGY), "heroic energy",
	         "heroic energy title");
	check(hero::talentDesc(Talent::HEARTY_MEAL) !=
	          spd::String(messages::Messages::NO_TEXT_FOUND),
	      "desc resolves");
	check(hero::talentDesc(Talent::HEARTY_MEAL, true) ==
	          hero::talentDesc(Talent::HEARTY_MEAL),
	      "no meta_desc means the plain desc");
	const spd::String meta = hero::talentDesc(Talent::IRON_WILL, true);
	check(meta != hero::talentDesc(Talent::IRON_WILL),
	      "meta_desc is appended when present");
	check(std::string(meta.c_str()).find("different hero") !=
	          std::string::npos,
	      "meta_desc text is the real translation");

	// HEROIC_ENERGY's icon follows the hero class.
	const spd::Ref<testhero::TestHero> h = makeHero();
	h->heroClass = HeroClass::MAGE;
	checkEq(hero::talentIcon(Talent::HEROIC_ENERGY), 58,
	        "heroic energy icon for MAGE");
	h->heroClass = HeroClass::CLERIC;
	checkEq(hero::talentIcon(Talent::HEROIC_ENERGY), 186,
	        "heroic energy icon for CLERIC");
	checkEq(hero::talentIcon(Talent::HEARTY_MEAL), 0,
	        "a normal talent keeps its table icon");
}

}  // namespace

int main() {
	// Anchor the archive members of buffs that the hooks construct only BY
	// NAME (Buff::affect/newInstance): a static library drops an object whose
	// symbols nothing references, and with it the class registration. The
	// real game references these classes from many places; the test must too.
	const spd::Ref<buffs::Haste> hasteAnchor = spd::makeRef<buffs::Haste>();
	const spd::Ref<buffs::PhysicalEmpower> empowerAnchor =
		spd::makeRef<buffs::PhysicalEmpower>();
	(void)hasteAnchor;
	(void)empowerAnchor;

	const Golden golden = readGolden();
	testGoldenTable(golden);
	testAffinity(golden);
	testHeroTalentState();
	testNestedRegistry();
	testNestedDefaults();
	testNestedBundleRoundTrips();
	testNestedTiming();
	testFoodHooks();
	testPotionHook();
	testArmorAbilityChargeUse();
	testHeroTalentSaveRoundTrip();
	testNestedRegistryRoundTrip();
	testTalentUpgradedHook();
	testAttackProc();
	testRestAttachesPatientStrike();
	testItemIDSpeedFactor();
	testMessages();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("all %d checks passed\n", g_checks);
	return 0;
}
