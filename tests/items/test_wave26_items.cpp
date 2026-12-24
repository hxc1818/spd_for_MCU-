// Unit tests for the Wave 26A items:
//   * GooBlob / MetalShard
//     (src/game/.../items/quest/{GooBlob,MetalShard}.{h,cpp});
//   * WandOfTransfusion
//     (src/game/.../items/wands/WandOfTransfusion.{h,cpp}).
//
// WHAT THIS PINS:
//   * the quest items: stackability, isUpgradable() = false,
//     isIdentified() = true, value() = quantity*30 (Goo) / *50 (Shard),
//     energyVal() = quantity*3, identity/Messages chain and a Bundle
//     round-trip;
//   * the wand stats: min/max, upgradeStat1..3, the PROJECTILE collision
//     property (MAGIC_BOLT when cursed) and the Wand save format plus its
//     "freecharge" key;
//   * zapTarget(): ally healing with the overflow becoming a Barrier, the
//     self-damage charge, the freeCharge skip, enemy charming (object/id,
//     ignoreHeroAllies, half DURATION), the user's Barrier, and undead
//     damage instead of a charm;
//   * onHit(): the free charge + Barrier when the defender is charmed by the
//     attacker, and the no-charm / wrong-charmer negative cases;
//   * onZap(bolt) on an empty collision cell (no wandProc);
//   * the hero-dependent upgradeStat1 formula.
//
// NOT TESTED THROUGH THE REGISTRY: the checked-in generated registry still
// holds unportedClass() stubs for GooBlob, MetalShard and WandOfTransfusion
// until tools/gen_class_registry.py is rerun during integration, and duplicate
// registration keeps the FIRST entry, so newInstance() could abort. The
// SPD_REGISTER_CLASS calls are still in the .cpp files for that rerun, and the
// Bundle tests restore directly with restoreFromBundle().
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/GooBlob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/MetalShard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfTransfusion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace items = spdn::items;
namespace quest = items::quest;
namespace wands = items::wands;
namespace levels = spdn::levels;
namespace mechanics = spdn::mechanics;

const char* const kGooBlob =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.GooBlob";
const char* const kMetalShard =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.MetalShard";
const char* const kTransfusion =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfTransfusion";
const char* const kDamageWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.DamageWand";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kFlavourBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";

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
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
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

// The smallest concrete Level: a w x h open floor. Same shape as the other
// suites' fixtures (duplicated because check_includes forbids `../` includes).
class Wave26TestLevel final : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave26TestLevel";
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

class TestChar final : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave26TestChar";
	}
	bool act() override { return false; }

	// Java's protected HashSet<Property> properties (:1402).
	void addProperty(Property p) { properties_.add(p); }
};

// Exposes the protected port surface the way a Java test subclass would.
class TransfusionProbe final : public wands::WandOfTransfusion {
public:
	using wands::WandOfTransfusion::zapTarget;

	static void setCurUser(actors::hero::Hero* hero) { curUser = hero; }
	static void clearCurUser() { curUser = nullptr; }

	bool freeChargeFlag() const { return freeCharge; }
	void setFreeCharge(bool value) { freeCharge = value; }

	// DamageWand::damageRoll(int) is the loud stub the undead branch reaches;
	// the probe supplies a fixed roll so the branch is observable.
	int damageRoll(int32_t lvl) override {
		(void)lvl;
		return kProbeDamage;
	}

	static constexpr int kProbeDamage = 7;
};

spd::Ref<Wave26TestLevel> g_level;
spd::Ref<actors::hero::Hero> g_hero;
actors::Char* g_heroStandIn = nullptr;

actors::Char* heroProvider() {
	return g_heroStandIn;
}

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	TransfusionProbe::clearCurUser();
	g_heroStandIn = nullptr;
	g_level = nullptr;
	g_hero = nullptr;
	spd::game::com::watabou::utils::Random::resetGenerators();
}

// Installs an open 13x9 level and a Ref-owned curUser hero.
void openLevel() {
	resetWorld();
	g_level = spd::makeRef<Wave26TestLevel>();
	g_level->open(13, 9);
	spdn::Dungeon::level = g_level;
	g_hero = spd::makeRef<actors::hero::Hero>();
	g_hero->pos = 1 + 1 * 13;
	TransfusionProbe::setCurUser(g_hero.get());
}

int cell(int x, int y) {
	return x + y * 13;
}

spd::Ref<TestChar> makeChar(int pos, int hp = 100) {
	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	ch->pos = pos;
	ch->HT = hp;
	ch->HP = hp;
	actors::Actor::add(ch);
	return ch;
}

// ---------------------------------------------------------------------------
// GooBlob
// ---------------------------------------------------------------------------

void testGooBlob() {
	quest::GooBlob blob;

	check(std::strcmp(blob.javaClassName(), kGooBlob) == 0,
	      "GooBlob javaClassName");
	check(blob.isInstanceOf(kGooBlob), "GooBlob isInstanceOf(GooBlob)");
	check(blob.isInstanceOf(kItem), "GooBlob isInstanceOf(Item)");
	check(!blob.isInstanceOf(kMetalShard), "GooBlob is not a MetalShard");

	check(blob.stackable, "GooBlob is stackable");
	check(!blob.isUpgradable(), "GooBlob is not upgradable");
	check(blob.isIdentified(), "GooBlob is always identified");
	checkEq(blob.image(), spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::BLOB, "image is BLOB");

	checkEq(blob.quantity(), 1, "default quantity");
	checkEq(blob.value(), 30, "value of one blob");
	checkEq(blob.energyVal(), 3, "energy of one blob");

	blob.quantity(4);
	checkEq(blob.value(), 120, "value scales with quantity");
	checkEq(blob.energyVal(), 12, "energy scales with quantity");

	check(blob.messageClass() != nullptr &&
	          std::strcmp(blob.messageClass()->name, kGooBlob) == 0,
	      "GooBlob messageClass name");
	check(blob.messageClass()->superclass != nullptr &&
	          std::strcmp(blob.messageClass()->superclass->name, kItem) == 0,
	      "GooBlob messageClass links to Item");

	quest::GooBlob other;
	check(blob.isSimilar(other), "two GooBlobs are similar");
	quest::MetalShard shard;
	check(!blob.isSimilar(shard), "a GooBlob is not similar to a MetalShard");

	// Bundle round-trip (direct: see the header note on the registry).
	spd::Bundle saved;
	blob.storeInBundle(saved);
	quest::GooBlob restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.quantity(), 4, "restored quantity");
	checkEq(restored.value(), 120, "restored value");
	check(restored.isSimilar(blob), "restored class identity");
}

// ---------------------------------------------------------------------------
// MetalShard
// ---------------------------------------------------------------------------

void testMetalShard() {
	quest::MetalShard shard;

	check(std::strcmp(shard.javaClassName(), kMetalShard) == 0,
	      "MetalShard javaClassName");
	check(shard.isInstanceOf(kMetalShard),
	      "MetalShard isInstanceOf(MetalShard)");
	check(shard.isInstanceOf(kItem), "MetalShard isInstanceOf(Item)");
	check(!shard.isInstanceOf(kGooBlob), "MetalShard is not a GooBlob");

	check(shard.stackable, "MetalShard is stackable");
	check(!shard.isUpgradable(), "MetalShard is not upgradable");
	check(shard.isIdentified(), "MetalShard is always identified");
	checkEq(shard.image(), spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::SHARD, "image is SHARD");

	checkEq(shard.value(), 50, "value of one shard");
	checkEq(shard.energyVal(), 3, "energy of one shard");
	shard.quantity(3);
	checkEq(shard.value(), 150, "value scales with quantity");
	checkEq(shard.energyVal(), 9, "energy scales with quantity");

	check(shard.messageClass() != nullptr &&
	          std::strcmp(shard.messageClass()->name, kMetalShard) == 0,
	      "MetalShard messageClass name");

	spd::Bundle saved;
	shard.storeInBundle(saved);
	quest::MetalShard restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.quantity(), 3, "restored quantity");
	checkEq(restored.value(), 150, "restored value");
}

// ---------------------------------------------------------------------------
// WandOfTransfusion: stats and identity
// ---------------------------------------------------------------------------

void testWandStats() {
	resetWorld();
	wands::WandOfTransfusion w;

	checkEq(w.min(0), 3, "min(0) = 3");
	checkEq(w.min(3), 6, "min(3) = 6");
	checkEq(w.max(0), 6, "max(0) = 6");
	checkEq(w.max(2), 10, "max(2) = 10");
	checkEq(w.min(), 3, "min() at +0");
	checkEq(w.max(), 6, "max() at +0");

	checkEq(w.collisionProperties(0), mechanics::Ballistica::PROJECTILE,
	         "collisionProperties = PROJECTILE");
	w.cursed = true;
	checkEq(w.collisionProperties(0), mechanics::Ballistica::MAGIC_BOLT,
	         "a cursed wand collides like MAGIC_BOLT");

	// No hero: the self-damage stat falls back to 1.
	checkStr(w.upgradeStat1(0), "1", "upgradeStat1(0) with no hero");
	checkStr(w.upgradeStat1(2), "7", "upgradeStat1(2) with no hero");
	checkStr(w.upgradeStat2(0), "5", "upgradeStat2(0)");
	checkStr(w.upgradeStat2(3), "8", "upgradeStat2(3)");
	checkStr(w.upgradeStat3(0), "3-6", "upgradeStat3(0) is the damage stat");
	checkStr(w.upgradeStat3(1), "4-8", "upgradeStat3(1) is the damage stat");

	checkEq(w.maxCharges, 2, "base initial charges");
	checkEq(w.curCharges, 2, "base current charges");
}

void testWandIdentity() {
	wands::WandOfTransfusion w;
	check(std::strcmp(w.javaClassName(), kTransfusion) == 0,
	      "WandOfTransfusion javaClassName");
	check(w.isInstanceOf(kTransfusion), "isInstanceOf(WandOfTransfusion)");
	check(w.isInstanceOf(kDamageWand), "isInstanceOf(DamageWand)");
	check(w.isInstanceOf(kWand), "isInstanceOf(Wand)");
	check(w.isInstanceOf(kItem), "isInstanceOf(Item)");
	check(!w.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.items.wands."
	          "WandOfMagicMissile"),
	      "not a WandOfMagicMissile");
	check(w.messageClass() != nullptr &&
	          std::strcmp(w.messageClass()->name, kTransfusion) == 0,
	      "messageClass name");
	check(w.messageClass()->superclass != nullptr &&
	          std::strcmp(w.messageClass()->superclass->name, kDamageWand) == 0,
	      "messageClass links to DamageWand");
}

// ---------------------------------------------------------------------------
// WandOfTransfusion: save format
// ---------------------------------------------------------------------------

void testWandBundle() {
	TransfusionProbe probe;
	probe.level(2);
	probe.levelKnown = true;
	probe.curCharges = 4;
	probe.curChargeKnown = true;
	probe.partialCharge = 0.25f;
	probe.setFreeCharge(true);

	spd::Bundle saved;
	probe.storeInBundle(saved);
	const std::vector<std::string> wantKeys = {
		"quantity",          "level",           "levelKnown",
		"cursed",            "cursedKnown",     "kept_lost",
		"uses_left_to_id",   "available_uses",  "curCharges",
		"curChargeKnown",    "partialCharge",   "curse_infusion_bonus",
		"resin_bonus",       "freecharge"};
	check(saved.getKeys() == wantKeys,
	      "save keys are Item+Wand's then FREECHARGE");

	// Restore directly; see the file header for why the registry is not used.
	TransfusionProbe restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.level(), 2, "restored level");
	checkEq(restored.maxCharges, 4, "restore recomputes maxCharges");
	checkEq(restored.curCharges, 4, "restored curCharges");
	check(restored.curChargeKnown, "restored curChargeKnown");
	check(restored.levelKnown, "restored levelKnown");
	checkNear(restored.partialCharge, 0.25f, "restored partialCharge");
	check(restored.freeChargeFlag(), "restored freeCharge");
}

// ---------------------------------------------------------------------------
// WandOfTransfusion: zapTarget
// ---------------------------------------------------------------------------

void testAllyHealAndBarrier() {
	openLevel();
	const spd::Ref<TestChar> ally = makeChar(cell(3, 3), 100);
	ally->alignment = actors::Char::Alignment::ALLY;
	ally->HP = 95;

	g_hero->HT = 100;
	g_hero->HP = 100;

	TransfusionProbe probe;
	probe.level(2);

	// selfDmg = round(100*0.05) = 5; healing = 5 + 3*2 = 11;
	// shielding = (95+11) - 100 = 6, so 5 is healed and 6 becomes a Barrier.
	probe.zapTarget(*ally);

	checkEq(ally->HP, 100, "ally healed back to max HP");
	checkEq(g_hero->HP, 95, "the user pays 5 self-damage");
	const spd::Ref<buffs::Buff> barrier = ally->buff(kBarrier);
	check(barrier != nullptr, "the heal overflow became a Barrier");
	if (barrier != nullptr) {
		checkEq(static_cast<buffs::Barrier*>(barrier.get())->shielding(), 6,
		        "the Barrier shields the overflow");
	}
}

void testFreeChargeSkipsSelfDamage() {
	openLevel();
	const spd::Ref<TestChar> ally = makeChar(cell(3, 3), 100);
	ally->alignment = actors::Char::Alignment::ALLY;
	ally->HP = 95;

	g_hero->HT = 100;
	g_hero->HP = 100;

	TransfusionProbe probe;
	probe.level(2);
	probe.setFreeCharge(true);

	probe.zapTarget(*ally);

	checkEq(g_hero->HP, 100, "a free charge skips the self-damage");
	check(!probe.freeChargeFlag(), "the free charge is consumed");
}

void testEnemyCharm() {
	openLevel();
	const spd::Ref<TestChar> enemy = makeChar(cell(5, 5), 80);
	enemy->alignment = actors::Char::Alignment::ENEMY;

	g_hero->HT = 100;
	g_hero->HP = 100;

	TransfusionProbe probe;
	probe.level(2);
	probe.zapTarget(*enemy);

	const spd::Ref<buffs::Buff> charm = enemy->buff(kCharm);
	check(charm != nullptr, "a living enemy is charmed");
	if (charm != nullptr) {
		checkEq(charm->buffObject(), g_hero->id(),
		        "the charm points at the wand user");
		checkNear(charm->cooldown(), buffs::Charm::DURATION / 2.0f,
		          "the charm lasts half of DURATION");
		buffs::Charm* const c = static_cast<buffs::Charm*>(charm.get());
		check(c->ignoreHeroAllies, "the charm ignores hero allies");
		check(charm->isInstanceOf(kCharm), "the charm is a Charm");
		check(charm->isInstanceOf(kFlavourBuff),
		      "the charm is a FlavourBuff");
	}
	checkEq(enemy->HP, 80, "a living enemy takes no damage");
	checkEq(g_hero->HP, 100, "the user is not damaged on an enemy");

	const spd::Ref<buffs::Buff> selfBarrier = g_hero->buff(kBarrier);
	check(selfBarrier != nullptr, "the user gains a Barrier");
	if (selfBarrier != nullptr) {
		checkEq(static_cast<buffs::Barrier*>(selfBarrier.get())->shielding(),
		        7, "the Barrier is 5 + buffedLvl");
	}
}

void testUndeadTakesDamage() {
	openLevel();
	const spd::Ref<TestChar> undead = makeChar(cell(5, 5), 100);
	undead->alignment = actors::Char::Alignment::ENEMY;
	undead->addProperty(actors::Char::Property::UNDEAD);

	g_hero->HT = 100;
	g_hero->HP = 100;

	TransfusionProbe probe;
	probe.level(2);
	probe.zapTarget(*undead);

	checkEq(undead->HP, 100 - TransfusionProbe::kProbeDamage,
	        "an undead enemy takes the damage roll instead");
	check(undead->buff(kCharm) == nullptr, "an undead enemy is not charmed");

	const spd::Ref<buffs::Buff> selfBarrier = g_hero->buff(kBarrier);
	check(selfBarrier != nullptr, "the user still gains a Barrier");
	if (selfBarrier != nullptr) {
		checkEq(static_cast<buffs::Barrier*>(selfBarrier.get())->shielding(),
		        7, "the Barrier is 5 + buffedLvl");
	}
}

void testCharmedAllyIsHealed() {
	openLevel();
	// A charmed ENEMY takes the ally branch (Java: ch.buff(Charm) != null).
	const spd::Ref<TestChar> charmed = makeChar(cell(4, 4), 100);
	charmed->alignment = actors::Char::Alignment::ENEMY;
	charmed->HP = 90;
	const spd::Ref<buffs::Charm> charm = spd::makeRef<buffs::Charm>();
	charm->attachTo(*charmed);

	g_hero->HT = 100;
	g_hero->HP = 100;

	TransfusionProbe probe;
	probe.level(0);
	probe.zapTarget(*charmed);

	// selfDmg 5, healing 5, shielding = (90+5)-100 < 0 -> all healed.
	checkEq(charmed->HP, 95, "a charmed enemy is healed, not charmed again");
	checkEq(g_hero->HP, 95, "the user pays the self-damage");
}

// ---------------------------------------------------------------------------
// WandOfTransfusion: onHit
// ---------------------------------------------------------------------------

void testOnHitChargesFromCharmedDefender() {
	openLevel();
	const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();

	const spd::Ref<buffs::Charm> charm =
		buffs::Buff::affect<buffs::Charm>(defender, kCharm);
	charm->object = attacker->id();

	TransfusionProbe probe;
	probe.level(1);
	probe.onHit(attacker.get(), defender.get(), 0);

	check(probe.freeChargeFlag(), "a hit on a charmed enemy frees the charge");
	const spd::Ref<buffs::Buff> barrier = attacker->buff(kBarrier);
	check(barrier != nullptr, "the attacker gains a Barrier");
	if (barrier != nullptr) {
		// round(2*(5+buffedLvl()) * procChanceMultiplier) = 2*6*1.
		checkEq(static_cast<buffs::Barrier*>(barrier.get())->shielding(), 12,
		        "the Barrier is 2*(5+buffedLvl)");
	}
}

void testOnHitWithoutCharmDoesNothing() {
	openLevel();
	const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();

	TransfusionProbe probe;
	probe.onHit(attacker.get(), defender.get(), 0);

	check(!probe.freeChargeFlag(), "no charm, no free charge");
	check(attacker->buff(kBarrier) == nullptr, "no charm, no Barrier");
}

void testOnHitCharmFromSomeoneElseDoesNothing() {
	openLevel();
	const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();

	const spd::Ref<buffs::Charm> charm =
		buffs::Buff::affect<buffs::Charm>(defender, kCharm);
	charm->object = attacker->id() + 1;

	TransfusionProbe probe;
	probe.onHit(attacker.get(), defender.get(), 0);

	check(!probe.freeChargeFlag(),
	      "a charm from someone else grants no free charge");
	check(attacker->buff(kBarrier) == nullptr,
	      "a charm from someone else grants no Barrier");
}

// ---------------------------------------------------------------------------
// WandOfTransfusion: onZap and the hero-dependent stats
// ---------------------------------------------------------------------------

void testOnZapEmptyCell() {
	openLevel();

	TransfusionProbe probe;
	// From the hero's cell towards an empty cell; STOP_TARGET makes the
	// collision exactly the target.
	const mechanics::Ballistica bolt(
		g_hero->pos, cell(4, 1), mechanics::Ballistica::STOP_TARGET);
	checkEq(*bolt.collisionPos, cell(4, 1), "the bolt stops at the target");
	probe.onZap(bolt);  // no char there: no wandProc, nothing happens
	check(true, "onZap on an empty cell returns");
}

void testHeroStats() {
	openLevel();

	wands::WandOfTransfusion w;
	// statsDesc is only safe while Dungeon.hero is null: Item::buffedLvl()
	// refuses loudly once a hero exists (a base-class limit, see Item.cpp),
	// so the text is resolved first, with the self-damage fallback 1.
	const spd::String desc = w.statsDesc();
	check(!desc.equals(spdn::messages::Messages::NO_TEXT_FOUND),
	      "statsDesc has baked text");
	check(desc.contains("3-6"), "statsDesc shows the +0 damage range");
	checkStr(w.upgradeStat1(0), "1", "upgradeStat1 fallback with no hero");

	g_hero->HT = 200;
	g_hero->HP = 200;
	spdn::Dungeon::hero = g_hero;
	g_heroStandIn = g_hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroProvider);

	// round(200*0.05) = 10. upgradeStat1/2 read HT directly, never
	// buffedLvl(), so they stay usable with a hero installed.
	checkStr(w.upgradeStat1(0), "10", "upgradeStat1 uses the hero's 5%");
	checkStr(w.upgradeStat1(2), "16", "upgradeStat1 adds 3 per level");
	checkStr(w.upgradeStat2(1), "6", "upgradeStat2 = 5 + level");
}

}  // namespace

int main() {
	testGooBlob();
	testMetalShard();
	testWandStats();
	testWandIdentity();
	testWandBundle();
	testAllyHealAndBarrier();
	testFreeChargeSkipsSelfDamage();
	testEnemyCharm();
	testUndeadTakesDamage();
	testCharmedAllyIsHealed();
	testOnHitChargesFromCharmedDefender();
	testOnHitWithoutCharmDoesNothing();
	testOnHitCharmFromSomeoneElseDoesNothing();
	testOnZapEmptyCell();
	testHeroStats();

	if (g_failures == 0) {
		std::printf("test_wave26_items: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave26_items: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
