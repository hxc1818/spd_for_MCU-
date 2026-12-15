// Test for the hand-ported dart family
// (src/game/.../items/weapon/missiles/darts/*.{h,cpp}).
//
// WHAT THIS PINS:
//   * every concrete class resolves in the registry by its exact JVM binary
//     name, and newInstance() builds one with the right identity chain
//     (Item -> Weapon -> MissileWeapon -> Dart -> TippedDart);
//   * Dart's initialiser data: levelKnown, tier 1, baseUses 1000, setID 0,
//     hit pitch 1.3, default quantity 2, identified and not upgradable;
//   * TippedDart's initialiser data: tier 2, baseUses 1, rounding off;
//   * Dart's min(int)/max(int) formulas in the no-crossbow case (1+lvl and
//     2+2*lvl), and the no-argument min()/max() at level 0 and +3;
//   * Dart's and TippedDart's value() rounding;
//   * TippedDart's durabilityPerUse() (the 100-use cap included) and RotDart's
//     always-5-uses override;
//   * TippedDart's types table (all 12 seed mappings, Java's static-block
//     order), getTipped(Sungrass.Seed) -> HealingDart, and lostDarts counting
//     across merge().
//
// NOT PINNED (loud stubs by design): proc() ends in MissileWeapon::proc(),
// updateCrossbow()/the bow branches need Crossbow, execute()'s TIP/CLEAN
// branches are UI, and rangedHit()/onThrow() end in MissileWeapon stubs.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/AdrenalineDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/BlindingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/ChillingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/CleansingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/Dart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/DisplacingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/HealingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/HolyDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/IncendiaryDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/ParalyticDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/PoisonDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/RotDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/ShockingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/TippedDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace darts = spdn::items::weapon::missiles::darts;
namespace missiles = spdn::items::weapon::missiles;
namespace plants = spdn::plants;

const char* const kPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts.";
const char* const kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kItem = "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kDart =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"Dart";
const char* const kTippedDart =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"TippedDart";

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

void checkNear(float got, float want, const std::string& what) {
	++g_checks;
	const float diff = got > want ? got - want : want - got;
	if (diff > 1e-3f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what.c_str(),
		             static_cast<double>(got),
		             static_cast<double>(want));
		++g_failures;
	}
}

// Reads protected state without changing the class under test.
class TestDart : public darts::Dart {
public:
	float baseUses_() const { return baseUses; }
};

class TestTipped : public darts::HealingDart {
public:
	float baseUses_() const { return baseUses; }
	bool rounding_() const { return useRoundingInDurabilityCalc; }
};

// A tipped dart whose durability can be set, for the merge accounting.
class MergeDart : public darts::HealingDart {
public:
	void durability_(float value) { durability = value; }
};

// Forces every concrete dart's TU into the link: SPD_REGISTER_CLASS lives in
// an unnamed namespace, so an archive member with no referenced symbol would
// be dropped and its registration would never run.
void linkEveryDart() {
	darts::Dart dart;
	darts::AdrenalineDart adrenaline;
	darts::BlindingDart blinding;
	darts::ChillingDart chilling;
	darts::CleansingDart cleansing;
	darts::DisplacingDart displacing;
	darts::HealingDart healing;
	darts::HolyDart holy;
	darts::IncendiaryDart incendiary;
	darts::ParalyticDart paralytic;
	darts::PoisonDart poison;
	darts::RotDart rot;
	darts::ShockingDart shocking;
	(void)dart;
	(void)adrenaline;
	(void)blinding;
	(void)chilling;
	(void)cleansing;
	(void)displacing;
	(void)healing;
	(void)holy;
	(void)incendiary;
	(void)paralytic;
	(void)poison;
	(void)rot;
	(void)shocking;
}

// ---------------------------------------------------------------------------
// Initialiser data (Dart.java:50-64, TippedDart.java:60-64, :167-169)
// ---------------------------------------------------------------------------
void testInitializer() {
	TestDart d;
	checkEq(d.tier, 1, "Dart tier = 1");
	checkEq(d.setID, 0, "Dart setID = 0 (all darts share a set ID)");
	checkNear(d.hitSoundPitch, 1.3f, "Dart hitSoundPitch = 1.3");
	check(d.levelKnown, "Dart levelKnown = true");
	checkNear(d.baseUses_(), 1000.0f, "Dart baseUses = 1000");
	checkEq(d.defaultQuantity(), 2, "Dart defaultQuantity = 2");
	checkEq(d.quantity(), 2,
	        "constructor re-applies Dart's default quantity (Java's "
	        "virtual dispatch during construction)");
	check(d.isIdentified(), "Dart is always identified");
	check(!d.isUpgradable(), "Dart is not upgradable");
	check(d.hitSound_.isEmpty(), "hitSound stays empty (Assets unported)");

	TestTipped t;
	checkEq(t.tier, 2, "TippedDart tier = 2");
	checkNear(t.baseUses_(), 1.0f, "TippedDart baseUses = 1");
	check(!t.rounding_(),
	      "TippedDart turns rounding off in the durability calc");
	check(!t.usesTargeting, "HealingDart sets usesTargeting = false");
}

// ---------------------------------------------------------------------------
// min()/max() (Dart.java:83-115), no crossbow
// ---------------------------------------------------------------------------
void testMinMax() {
	TestDart d;
	checkEq(d.min(0), 1, "Dart min(0) = 1");
	checkEq(d.min(5), 6, "Dart min(5) = 6");
	checkEq(d.max(0), 2, "Dart max(0) = 2");
	checkEq(d.max(3), 8, "Dart max(3) = 2 + 2*3");

	// No hero in this build: min()/max() are MissileWeapon's no-ring branch,
	// which dispatches to the overrides above through buffedLvl().
	checkEq(d.min(), 1, "Dart min() at level 0");
	checkEq(d.max(), 2, "Dart max() at level 0");
	d.level(3);
	checkEq(d.min(), 4, "Dart min() at +3");
	checkEq(d.max(), 8, "Dart max() at +3");

	// Tipped darts are tier 2 but deliberately keep the plain dart's damage.
	TestTipped t;
	checkEq(t.min(0), 1, "TippedDart min(0) = 1");
	checkEq(t.max(3), 8, "TippedDart max(3) = 8");
}

// ---------------------------------------------------------------------------
// value() (Dart.java:261-264, TippedDart.java:217-221)
// ---------------------------------------------------------------------------
void testValue() {
	TestDart d;
	checkEq(d.value(), 5,
	        "Dart value = round(MissileWeapon 10 / 2) at quantity 2");
	d.quantity(1);
	checkEq(d.value(), 3, "Dart value 2.5 rounds to 3 (Math.round)");

	TestTipped t;
	checkEq(t.value(), 15, "TippedDart value = round(7.5 * 2)");
	t.quantity(1);
	checkEq(t.value(), 8, "TippedDart value round(7.5) = 8");
}

// ---------------------------------------------------------------------------
// durabilityPerUse (TippedDart.java:171-215, RotDart.java:53-56)
// ---------------------------------------------------------------------------
void testDurability() {
	TestTipped t;
	// Base: 1 * 1.5^0 = 1 use, rounding off -> 100. Tipped: round(100/100)
	// = 1 -> 100 + 0.001.
	checkNear(t.durabilityPerUse(0), 100.001f,
	          "TippedDart durabilityPerUse(0)");
	// Base: 1.5 uses -> 100/1.5 = 66.666..., Tipped rounds that to 2 ->
	// 50 + 0.001.
	checkNear(t.durabilityPerUse(1), 50.001f,
	          "TippedDart durabilityPerUse(1)");
	// Base caps at 100 uses (returns 0) -> the explicit infinity case -> 0.
	checkNear(t.durabilityPerUse(15), 0.0f,
	          "TippedDart durabilityPerUse(15) hits the 100-use cap");

	darts::RotDart rot;
	checkNear(rot.durabilityPerUse(0), 20.0f, "RotDart always 5 uses");
	checkNear(rot.durabilityPerUse(20), 20.0f,
	          "RotDart always 5 uses at any level");
}

// ---------------------------------------------------------------------------
// merge/lostDarts (TippedDart.java:149-163)
// ---------------------------------------------------------------------------
void testMerge() {
	darts::TippedDart::lostDarts = 0;

	const spd::Ref<MergeDart> a = spd::makeRef<MergeDart>();
	const spd::Ref<MergeDart> b = spd::makeRef<MergeDart>();
	a->quantity(1);
	b->quantity(1);
	b->durability_(0.0f);

	a->merge(*b);

	// Item::merge made 2, then MissileWeapon's durability loop dropped one
	// because the merged durability was 0; the extra dart is counted.
	checkEq(a->quantity(), 1, "merged stack lost one dart");
	checkEq(darts::TippedDart::lostDarts, 1, "lostDarts counted the merge");

	darts::TippedDart::lostDarts = 0;
}

// ---------------------------------------------------------------------------
// types / getTipped (TippedDart.java:223-241)
// ---------------------------------------------------------------------------
void testTypes() {
	const char* const expected[12][2] = {
	    {"com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry$Seed", "RotDart"},
	    {"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Seed", "HealingDart"},
	    {"com.shatteredpixel.shatteredpixeldungeon.plants.Fadeleaf$Seed", "DisplacingDart"},
	    {"com.shatteredpixel.shatteredpixeldungeon.plants.Icecap$Seed", "ChillingDart"},
	    {"com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom$Seed", "IncendiaryDart"},
	    {"com.shatteredpixel.shatteredpixeldungeon.plants.Sorrowmoss$Seed", "PoisonDart"},
	    {"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$Seed", "AdrenalineDart"},
	    {"com.shatteredpixel.shatteredpixeldungeon.plants.Blindweed$Seed", "BlindingDart"},
	    {"com.shatteredpixel.shatteredpixeldungeon.plants.Stormvine$Seed", "ShockingDart"},
	    {"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Seed", "ParalyticDart"},
	    {"com.shatteredpixel.shatteredpixeldungeon.plants.Mageroyal$Seed", "CleansingDart"},
	    {"com.shatteredpixel.shatteredpixeldungeon.plants.Starflower$Seed", "HolyDart"},
	};

	checkEq(darts::TippedDart::types.size(), 12,
	        "types has 12 seed mappings");
	for (int i = 0; i < 12 && i < darts::TippedDart::types.size(); ++i) {
		const std::pair<spd::String, spd::String>& entry =
			darts::TippedDart::types.get(i);
		check(entry.first.equals(expected[i][0]),
		      std::string("types[") + std::to_string(i) +
		          "].seed is Java's static-block order");
		check(entry.second.equals(std::string(kPrefix) + expected[i][1]),
		      std::string("types[") + std::to_string(i) +
		          "].dart maps to the right class");
	}

	// Sungrass is the only seed class ported so far, so it is the only
	// end-to-end getTipped() case: it must build a HealingDart.
	plants::Sungrass::Seed seed;
	const spd::Ref<darts::TippedDart> tipped =
		darts::TippedDart::getTipped(seed, 3);
	checkEq(tipped->quantity(), 3, "getTipped applies the quantity");
	check(std::string(tipped->javaClassName()) ==
	          std::string(kPrefix) + "HealingDart",
	      "getTipped(Sungrass.Seed) is a HealingDart");
}

// ---------------------------------------------------------------------------
// Class identity and registry
// ---------------------------------------------------------------------------
struct RegCase {
	const char* name;
	bool tipped;
};

void testRegistry() {
	const RegCase cases[] = {
	    {"Dart", false},
	    {"AdrenalineDart", true},  {"BlindingDart", true},
	    {"ChillingDart", true},    {"CleansingDart", true},
	    {"DisplacingDart", true},  {"HealingDart", true},
	    {"HolyDart", true},        {"IncendiaryDart", true},
	    {"ParalyticDart", true},   {"PoisonDart", true},
	    {"RotDart", true},         {"ShockingDart", true},
	};

	for (const RegCase& c : cases) {
		const std::string binary = std::string(kPrefix) + c.name;
		const std::string ctx = binary;

		check(spd::findClass(binary.c_str()) != nullptr,
		      ctx + ": registry resolves the exact binary name");
		spd::Bundlable* const raw = spd::newInstance(binary.c_str());
		check(raw != nullptr, ctx + ": newInstance");
		if (raw == nullptr) {
			continue;
		}
		const spd::Ref<missiles::MissileWeapon> made(
			static_cast<missiles::MissileWeapon*>(raw));
		check(std::string(made->javaClassName()) == binary,
		      ctx + ": javaClassName");
		check(made->isInstanceOf(binary.c_str()),
		      ctx + ": isInstanceOf(itself)");
		check(made->isInstanceOf(kMissileWeapon),
		      ctx + ": isInstanceOf(MissileWeapon)");
		check(made->isInstanceOf(kWeapon), ctx + ": isInstanceOf(Weapon)");
		check(made->isInstanceOf(kItem), ctx + ": isInstanceOf(Item)");
		check(made->isInstanceOf(kDart), ctx + ": isInstanceOf(Dart)");
		check(made->isInstanceOf(kTippedDart) == c.tipped,
		      ctx + (c.tipped ? ": isInstanceOf(TippedDart)"
		                      : ": is NOT a TippedDart"));
		check(made->messageClass() != nullptr &&
		          std::string(made->messageClass()->name) == binary,
		      ctx + ": messageClass name");
	}
}

}  // namespace

int main() {
	linkEveryDart();
	testInitializer();
	testMinMax();
	testValue();
	testDurability();
	testMerge();
	testTypes();
	testRegistry();

	if (g_failures == 0) {
		std::printf("test_wave31_darts: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave31_darts: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
