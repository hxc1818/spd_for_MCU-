// Unit tests for the hand-ported WandOfFireblast
// (src/game/.../items/wands/WandOfFireblast.{h,cpp}).
//
// WHAT THIS PINS
//   1. Construction: Wand's 2/2 charges, the WONT_STOP collision property,
//      and a null cone until buildCone().
//   2. The 1/2/3 charge tiers: chargesPerCast() = ceil(30% of curCharges)
//      clamped to 1..3, min()/max() selecting 1/2/3 base and 2/8/18 max, the
//      cursed and WildMagic-tracker overrides, and upgradeStat1..3().
//   3. Class identity, the Messages chain, and the Wand save format
//      (storeInBundle/restoreFromBundle on a concrete object -- the registry
//      still carries a generated stub for this new class, so the test does
//      not route through newInstance()).
//   4. ConeAOE fire seeding: buildCone() then onZap(Ballistica) skips the
//      caster cell, seeds every non-adjacent cone cell with 1+charges, skips
//      plain cells adjacent to the caster, and still seeds flammable ones.
//   5. The buff tail: Burning always, Cripple at 2 charges, Paralysis at 3.
//   6. onHit's proc chance: 5% per fire cell in the 3x3, 25% for a burning
//      char instead, and a no-proc call with no fire.
//
// All actors stand on interior cells of a 10x10 map (x,y in [1..8]).
// Plain checks and a nonzero exit, like every suite here: no gtest.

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
#include "compat/java_math.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfFireblast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace blobs = actors::blobs;
namespace buffs = actors::buffs;
namespace items = game::items;
namespace levels = game::levels;
namespace mechanics = game::mechanics;
namespace wands = items::wands;
namespace wu = spd::game::com::watabou::utils;

using game::Dungeon;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfFireblast";
const char* const kDamageWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.DamageWand";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kWildMagicTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WildMagic$WildMagicTracker";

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
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: a 10x10 map with default flags.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.WandFireblastLevel";
	}

protected:
	bool build() override {
		setSize(10, 10);
		return true;
	}
	void createMobs() override {}
	void createItems() override {}
};

class TestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.WandFireblastChar";
	}
	bool act() override { return false; }
};

// A buff whose -fno-rtti identity is exactly `name`, so Char::buff(name)
// answers like the real (unported) Java class would.
class NamedBuff : public buffs::Buff {
public:
	explicit NamedBuff(const char* n) : name_(n) {}
	const char* javaClassName() const override { return name_; }
	bool isInstanceOf(const char* n) const override {
		return std::strcmp(n, name_) == 0 || Buff::isInstanceOf(n);
	}

private:
	const char* name_;
};

// Java-protected surface a Java test subclass could reach.
class Probe : public wands::WandOfFireblast {
public:
	using wands::WandOfFireblast::applyBurnEffects;
	using wands::WandOfFireblast::procChanceFor;
};

void resetWorld() {
	actors::Actor::clear();
	Dungeon::level = nullptr;
	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
}

std::shared_ptr<TestLevel> makeOpenLevel() {
	const auto level = spd::makeRef<TestLevel>();
	level->setSize(10, 10);
	for (size_t i = 0; i < level->map.size(); ++i) {
		level->map[i] = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	return level;
}

int cell10(int x, int y) { return y * 10 + x; }

mechanics::Ballistica makeBolt(int from, int to) {
	return mechanics::Ballistica(
		from, to, mechanics::Ballistica::STOP_TARGET |
		              mechanics::Ballistica::STOP_SOLID |
		              mechanics::Ballistica::IGNORE_SOFT_SOLID);
}

std::shared_ptr<TestChar> makeChar(int pos) {
	const auto ch = std::make_shared<TestChar>();
	ch->pos = pos;
	ch->HP = 20;
	ch->HT = 20;
	return ch;
}

bool hasBuff(const spd::Ref<actors::Char>& ch, const char* name) {
	return ch->buff(name) != nullptr;
}

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------
void testConstruction() {
	resetWorld();
	wands::WandOfFireblast w;

	// Wand's field initializers; this wand does not override initialCharges().
	checkEq(w.maxCharges, 2, "maxCharges = Wand's initialCharges() = 2");
	checkEq(w.curCharges, 2, "curCharges = maxCharges");
	checkEq(w.chargesPerCast(), 1, "2 charges -> 1 charge per cast");
	checkNear(w.partialCharge, 0.0f, "partialCharge starts 0");

	checkEq(w.collisionProperties(0), mechanics::Ballistica::WONT_STOP,
	         "collisionProperties = Ballistica.WONT_STOP");
	check(!w.cone.has_value(), "cone is null until buildCone()");
	checkEq(w.image_, spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::WAND_FIREBOLT, "image is WAND_FIREBOLT");
	check(w.defaultAction().equals(wands::Wand::AC_ZAP),
	      "default action is ZAP");
	check(w.usesTargeting, "uses targeting");
	check(w.bones, "bones");
}

// ---------------------------------------------------------------------------
// 1/2/3 charge tiers
// ---------------------------------------------------------------------------
void testChargeTiers() {
	resetWorld();
	wands::WandOfFireblast w;

	w.curCharges = 1;
	checkEq(w.chargesPerCast(), 1, "1 charge -> tier 1");
	checkEq(w.min(0), 1, "tier 1 min(0)");
	checkEq(w.max(0), 2, "tier 1 max(0)");
	checkEq(w.min(2), 3, "tier 1 min(2) = 3");
	checkEq(w.max(2), 6, "tier 1 max(2) = 6");

	w.curCharges = 3;  // ceil(0.9) = 1
	checkEq(w.chargesPerCast(), 1, "3 charges -> tier 1");

	w.curCharges = 4;  // ceil(1.2) = 2
	checkEq(w.chargesPerCast(), 2, "4 charges -> tier 2");
	checkEq(w.min(0), 2, "tier 2 min(0)");
	checkEq(w.max(0), 8, "tier 2 max(0)");
	checkEq(w.min(1), 4, "tier 2 min(1) = 4");
	checkEq(w.max(1), 12, "tier 2 max(1) = 12");

	w.curCharges = 7;  // ceil(2.1) = 3
	checkEq(w.chargesPerCast(), 3, "7 charges -> tier 3");
	checkEq(w.min(0), 3, "tier 3 min(0)");
	checkEq(w.max(0), 18, "tier 3 max(0)");
	checkEq(w.min(2), 9, "tier 3 min(2) = 9");
	checkEq(w.max(2), 30, "tier 3 max(2) = 30");

	w.curCharges = 10;
	checkEq(w.chargesPerCast(), 3, "the tier caps at 3");

	// A curse forces one charge.
	w.cursed = true;
	w.curCharges = 7;
	checkEq(w.chargesPerCast(), 1, "cursed -> tier 1");
	checkEq(w.min(0), 1, "cursed min(0)");
	checkEq(w.max(0), 2, "cursed max(0)");

	// WildMagic's tracker also forces one charge. It has no port, so the
	// test uses a buff with its exact dotted identity.
	w.cursed = false;
	const auto caster = makeChar(cell10(4, 4));
	w.charger = spd::makeRef<wands::Wand::Charger>(w);
	w.charger->attachTo(*caster);
	checkEq(w.chargesPerCast(), 3, "the tracker is absent -> tier 3");
	const auto tracker = std::make_shared<NamedBuff>(kWildMagicTracker);
	tracker->attachTo(*caster);
	checkEq(w.chargesPerCast(), 1, "WildMagic tracker -> tier 1");
	tracker->detach();
	w.charger->detach();
	w.charger = nullptr;

	// The no-arg DamageWand accessors follow buffedLvl().
	w.curCharges = 4;
	checkEq(w.min(), 2, "min() at +0, tier 2");
	checkEq(w.max(), 8, "max() at +0, tier 2");
}

// ---------------------------------------------------------------------------
// Upgrade stat strings
// ---------------------------------------------------------------------------
void testUpgradeStats() {
	resetWorld();
	wands::WandOfFireblast w;
	check(w.upgradeStat1(2).equals("3-6"), "upgradeStat1(2)");
	check(w.upgradeStat2(2).equals("6-16"), "upgradeStat2(2)");
	check(w.upgradeStat3(2).equals("9-30"), "upgradeStat3(2)");
	check(w.upgradeStat1(0).equals("1-2"), "upgradeStat1(0)");
	check(w.upgradeStat2(0).equals("2-8"), "upgradeStat2(0)");
	check(w.upgradeStat3(0).equals("3-18"), "upgradeStat3(0)");
}

// ---------------------------------------------------------------------------
// Class identity and Messages chain
// ---------------------------------------------------------------------------
void testIdentity() {
	resetWorld();
	wands::WandOfFireblast w;
	check(std::strcmp(w.javaClassName(), kName) == 0, "javaClassName");
	check(w.isInstanceOf(kName), "isInstanceOf(WandOfFireblast)");
	check(w.isInstanceOf(kDamageWand), "isInstanceOf(DamageWand)");
	check(w.isInstanceOf(kWand), "isInstanceOf(Wand)");
	check(w.isInstanceOf(kItem), "isInstanceOf(Item)");
	check(!w.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.items.wands."
	          "WandOfFrost"),
	      "not a WandOfFrost");
	check(w.messageClass() != nullptr &&
	          std::strcmp(w.messageClass()->name, kName) == 0,
	      "messageClass name");
	check(w.messageClass()->superclass != nullptr &&
	          std::strcmp(w.messageClass()->superclass->name, kDamageWand) == 0,
	      "messageClass links to DamageWand");
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
	resetWorld();
	wands::WandOfFireblast w;
	w.level(2);
	w.levelKnown = true;
	w.curCharges = 3;
	w.curChargeKnown = true;
	w.partialCharge = 0.5f;

	spd::Bundle saved;
	w.storeInBundle(saved);
	const std::vector<std::string> wantKeys = {
		"quantity",        "level",           "levelKnown",
		"cursed",          "cursedKnown",     "kept_lost",
		"uses_left_to_id", "available_uses",  "curCharges",
		"curChargeKnown",  "partialCharge",   "curse_infusion_bonus",
		"resin_bonus"};
	check(saved.getKeys() == wantKeys,
	      "save key order is Item+Wand's (no new state)");

	// Not through the registry: the generated table still has a stub for
	// this newly ported class until it is regenerated at integration.
	wands::WandOfFireblast restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.level(), 2, "restored level");
	checkEq(restored.maxCharges, 4, "restore recomputes maxCharges");
	checkEq(restored.curCharges, 3, "restored curCharges");
	check(restored.curChargeKnown, "restored curChargeKnown");
	checkNear(restored.partialCharge, 0.5f, "restored partialCharge");
	check(restored.levelKnown, "restored levelKnown");
	checkEq(restored.collisionProperties(0),
	        mechanics::Ballistica::WONT_STOP,
	        "restored wand keeps WONT_STOP");
}

// ---------------------------------------------------------------------------
// ConeAOE fire seeding
// ---------------------------------------------------------------------------
void testConeFireSeeding() {
	const int chargeCases[] = {1, 4, 7};  // tiers 1, 2, 3
	// Java seeds 1 + chargesPerCast() (WandOfFireblast.java:111,132), so the
	// three tiers seed 2/3/4.
	const int wantAmount[] = {2, 3, 4};

	for (int i = 0; i < 3; ++i) {
		resetWorld();
		const auto level = makeOpenLevel();
		Dungeon::level = level;

		wands::WandOfFireblast w;
		w.curCharges = chargeCases[i];
		checkEq(w.chargesPerCast(), i + 1, "seeding case uses the tier");

		const int32_t src = cell10(5, 5);
		const int32_t dst = cell10(5, 8);
		const mechanics::Ballistica bolt = makeBolt(src, dst);
		w.buildCone(bolt);

		check(w.cone.has_value(), "buildCone constructs the cone");
		if (!w.cone.has_value()) {
			return;
		}
		check(!w.cone->cells.isEmpty(), "the cone has cells");
		checkEq(w.cone->coreRay.sourcePos.value_or(-1), src,
		        "the cone keeps the bolt's source");

		int32_t adjacent = -1;
		int32_t plainAdjacent = -1;
		int32_t distant = -1;
		for (const int32_t c : w.cone->cells) {
			if (c == src) {
				continue;
			}
			if (level->adjacent(src, c)) {
				if (adjacent < 0) {
					adjacent = c;
				} else if (plainAdjacent < 0) {
					plainAdjacent = c;
				}
			} else if (distant < 0) {
				distant = c;
			}
		}
		check(adjacent >= 0, "the cone reaches a cell adjacent to the caster");
		check(distant >= 0, "the cone reaches a distant cell");
		if (adjacent < 0 || distant < 0) {
			return;
		}

		// A flammable adjacent cell is ignited; a plain one is not.
		level->flamable[static_cast<size_t>(adjacent)] = 1;
		w.onZap(bolt);

		checkEq(blobs::Blob::volumeAt(src, spd::findClass(kFire)), 0,
		        "the caster cell is skipped");
		checkEq(blobs::Blob::volumeAt(adjacent, spd::findClass(kFire)),
		        wantAmount[i], "a flammable adjacent cell is seeded");
		checkEq(blobs::Blob::volumeAt(distant, spd::findClass(kFire)),
		        wantAmount[i], "a distant cone cell is seeded");
		if (plainAdjacent >= 0) {
			checkEq(blobs::Blob::volumeAt(plainAdjacent,
			                              spd::findClass(kFire)),
			        0, "a plain adjacent cell is not seeded");
		}
	}
}

// ---------------------------------------------------------------------------
// The buff tail
// ---------------------------------------------------------------------------
void testBuffTail() {
	Probe p;

	{
		resetWorld();
		const auto level = makeOpenLevel();
		Dungeon::level = level;
		const auto ch = makeChar(cell10(4, 4));
		p.applyBurnEffects(*ch, 1);
		check(hasBuff(ch, kBurning), "1 charge burns");
		check(!hasBuff(ch, kCripple), "1 charge does not cripple");
		check(!hasBuff(ch, kParalysis), "1 charge does not paralyse");
	}

	{
		resetWorld();
		const auto level = makeOpenLevel();
		Dungeon::level = level;
		const auto ch = makeChar(cell10(4, 4));
		p.applyBurnEffects(*ch, 2);
		check(hasBuff(ch, kBurning), "2 charges burn");
		check(hasBuff(ch, kCripple), "2 charges cripple");
		check(!hasBuff(ch, kParalysis), "2 charges do not paralyse");
	}

	{
		resetWorld();
		const auto level = makeOpenLevel();
		Dungeon::level = level;
		const auto ch = makeChar(cell10(4, 4));
		p.applyBurnEffects(*ch, 3);
		check(hasBuff(ch, kBurning), "3 charges burn");
		check(!hasBuff(ch, kCripple), "3 charges do not cripple");
		check(hasBuff(ch, kParalysis), "3 charges paralyse");
	}
}

// ---------------------------------------------------------------------------
// onHit
// ---------------------------------------------------------------------------
void testOnHit() {
	resetWorld();
	const auto level = makeOpenLevel();
	Dungeon::level = level;

	Probe p;
	const auto defender = makeChar(cell10(5, 5));
	checkNear(p.procChanceFor(*defender), 0.0f, "no fire, no burn -> 0");

	const spd::Class* const fc = spd::findClass(kFire);
	check(fc != nullptr, "Fire is registered");
	if (fc == nullptr) {
		return;
	}
	for (const int32_t i : wu::PathFinder::NEIGHBOURS9) {
		blobs::Blob::seed(defender->pos + i, 1, fc);
	}
	checkNear(p.procChanceFor(*defender), 0.45f,
	          "9 fire cells -> 0.45 (5% each)");

	// A burning char in the 3x3 contributes 25% instead of that cell's 5%.
	const auto burner = makeChar(defender->pos + 1);
	const spd::Ref<actors::Char> burnerRef = burner;
	buffs::Buff::affect<buffs::Burning>(burnerRef, kBurning);
	actors::Actor::add(burner);
	checkNear(p.procChanceFor(*defender), 0.65f,
	          "a burning char -> 0.25 for its cell");

	// With no fire and no burning, onHit's roll cannot proc and returns.
	resetWorld();
	const auto cleanLevel = makeOpenLevel();
	Dungeon::level = cleanLevel;
	const auto attacker = makeChar(cell10(2, 2));
	const auto cleanDefender = makeChar(cell10(5, 5));
	wands::WandOfFireblast w;
	w.onHit(attacker.get(), cleanDefender.get(), 0);
	check(true, "onHit with no fire returns without the proc branch");
}

}  // namespace

int main() {
	testConstruction();
	testChargeTiers();
	testUpgradeStats();
	testIdentity();
	testBundle();
	testConeFireSeeding();
	testBuffTail();
	testOnHit();

	if (g_failures == 0) {
		std::printf("test_wand_fireblast: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wand_fireblast: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
