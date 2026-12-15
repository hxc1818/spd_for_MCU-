// Unit tests for the Wave 29B core artifacts and their nested ArtifactBuffs
// (src/game/.../items/artifacts/{CapeOfThorns,ChaliceOfBlood,
// AlchemistsToolkit,EtherealChains}.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity: the JVM binary names, the isInstanceOf chains
//     Artifact -> KindofMisc -> EquipableItem -> Item and
//     *ArtifactBuff -> ArtifactBuff -> Buff, the Messages chains and real text.
//  2. CapeOfThorns: the initializer (levelCap 10, chargeCap 100, cooldown 0,
//     "NONE"), charge()'s cooldown gate and radiating proc, and Thorns's
//     act/icon/desc/detach/proc (deflection, attacker damage, exp, level-up).
//  3. ChaliceOfBlood: levelCap 10, the prick damage scaling
//     ceil(3+2.5*lvl^2)..floor(7+3.5*lvl^2), a real prick (damage range, HP
//     loss, upgrade on survival), the five-turn heal from charge(), the
//     cursed/starving/full-HP early-outs, and the empty chaliceRegen marker.
//  4. AlchemistsToolkit: the initializer, availableEnergy()/consumeEnergy(),
//     charge()'s quarter-charge rollover, kitEnergy::gainCharge() (hero-level
//     energy, MagicImmune/cursed early-outs) and the warm-up countdown in
//     act() (101 -> 100 -> 99 ... and level 10 -> 0), plus status()'s
//     warming percentage and the warm_up save pair.
//  5. EtherealChains: the initializer (levelCap 5, charge 5, CAST,
//     usesTargeting), charge()'s double soft-cap, chainsRecharge::act()
//     (charge gain, rollover, cursed Cripple) and gainExp() (exp, level-up,
//     soft-cap slowdown), resetForTrinity(), and the chain pulls:
//     immovable/no-space/no-charge early-outs, a real enemy pull and a real
//     hero pull with their charge costs.
//  6. Bundle round-trips (direct restore, not through the registry -- see
//     below): the Artifact keys exp/charge/partialcharge after Item's, and
//     AlchemistsToolkit's warm_up.
//
// REGISTRY NOTE: the checked-in generated registry still holds unported stubs
// for these four artifacts until tools/gen_class_registry.py is rerun during
// integration, and duplicate registration keeps the FIRST entry. So the tests
// restore bundles directly (obj.restoreFromBundle) instead of parent.get(),
// and never call newInstance() with these names (test_wand_blastwave.cpp's
// rule). The SPD_REGISTER_CLASS lines are still in the sources for that rerun.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/AlchemistsToolkit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/CapeOfThorns.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/ChaliceOfBlood.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/EtherealChains.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace artifacts = spdn::items::artifacts;
namespace buffs_ns = spdn::actors::buffs;
namespace hero_ns = spdn::actors::hero;
namespace levels_ns = spdn::levels;
namespace mechanics_ns = spdn::mechanics;
namespace messages = spdn::messages;

const char* const kArtifact =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";
const char* const kArtifactBuff =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"Artifact$ArtifactBuff";
const char* const kKindofMisc =
	"com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc";
const char* const kEquipable =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";

const char* const kCapeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.CapeOfThorns";
const char* const kThornsName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"CapeOfThorns$Thorns";
const char* const kChaliceName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.ChaliceOfBlood";
const char* const kChaliceRegenName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"ChaliceOfBlood$chaliceRegen";
const char* const kToolkitName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"AlchemistsToolkit";
const char* const kKitEnergyName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"AlchemistsToolkit$kitEnergy";
const char* const kChainsName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.EtherealChains";
const char* const kChainsRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"EtherealChains$chainsRecharge";

const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";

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
		std::fprintf(stderr, "FAIL: %s\n  got  \"%s\"\n  want \"%s\"\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: Level is abstract in Java and here.
class TestLevel final : public levels_ns::Level {
public:
	const char* javaClassName() const override {
		return "com.testartifacts.ArtifactsATestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

class TestChar final : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.testartifacts.ArtifactsATestChar";
	}
	bool act() override { return false; }

	// Java's protected HashSet<Property> properties (:1402).
	void addProperty(Property p) { properties_.add(p); }
};

// A stand-in for the unported MagicImmune: buff(Class) is an exact
// javaClassName() match, so this is the one buff a ported body can see as
// MagicImmune.
class FakeMagicImmune : public buffs_ns::Buff {
public:
	const char* javaClassName() const override { return kMagicImmune; }
};

void noopObserve() {}

// Dungeon::heroChar() reads Dungeon.hero as a Char. This Hero IS a Char, so
// the provider simply hands back the one the fixture installed; without it
// heroChar() refuses loudly once Dungeon::hero is non-null.
actors::Char* heroProvider() { return spdn::Dungeon::hero.get(); }

// A blank world: a Ref-owned hero at full HP plus a 13x9 open floor level, so
// every artifact can run its real body. Interior cells only (1..w-2): the
// border is marked impassable by buildFlagMaps().
struct Fixture {
	spd::Ref<hero_ns::Hero> hero;
	spd::Ref<TestLevel> level;

	Fixture() {
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::setObserveHookForTest(nullptr);
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::level = nullptr;
		actors::Actor::clear();

		hero = spd::makeRef<hero_ns::Hero>();
		hero->HT = 100;
		hero->HP = 100;
		spdn::Dungeon::hero = hero;
		spdn::Dungeon::setHeroCharProvider(&heroProvider);
		spdn::Dungeon::setObserveHookForTest(&noopObserve);

		level = spd::makeRef<TestLevel>();
		level->setSize(13, 9);
		for (int i = 0; i < 13 * 9; ++i) {
			level->map[static_cast<size_t>(i)] = levels_ns::Terrain::EMPTY;
		}
		level->buildFlagMaps();
		spdn::Dungeon::level = level;
	}

	~Fixture() {
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::setObserveHookForTest(nullptr);
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::level = nullptr;
		actors::Actor::clear();
	}

	spd::Ref<TestChar> makeChar(int pos, int hp = 100) {
		const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
		ch->pos = pos;
		ch->HT = hp;
		ch->HP = hp;
		actors::Actor::add(ch);
		return ch;
	}
};

// The protected Artifact state, exposed for assertions only.
class TestCape : public artifacts::CapeOfThorns {
public:
	int chargeNow() const { return charge_; }
	void setCharge(int value) { charge_ = value; }
	int chargeCapNow() const { return chargeCap; }
	float partialNow() const { return partialCharge; }
	void setPartial(float value) { partialCharge = value; }
	int cooldownNow() const { return cooldown; }
	void setCooldown(int value) { cooldown = value; }
	int expNow() const { return exp; }
	void setExp(int value) { exp = value; }
	int levelCapNow() const { return levelCap; }
};

class TestChalice : public artifacts::ChaliceOfBlood {
public:
	int minDmg() { return minPrickDmg(); }
	int maxDmg() { return maxPrickDmg(); }
	void poke(hero_ns::Hero* hero) { prick(hero); }
	int levelCapNow() const { return levelCap; }
	int chargeNow() const { return charge_; }
	void setCharge(int value) { charge_ = value; }
	float partialNow() const { return partialCharge; }
	void setPartial(float value) { partialCharge = value; }
	int expNow() const { return exp; }
	void setExp(int value) { exp = value; }
};

class TestToolkit : public artifacts::AlchemistsToolkit {
public:
	int chargeNow() const { return charge_; }
	void setCharge(int value) { charge_ = value; }
	float partialNow() const { return partialCharge; }
	void setPartial(float value) { partialCharge = value; }
	float warmUp() const { return warmUpDelay; }
	void setWarmUp(float value) { warmUpDelay = value; }
};

class TestChains : public artifacts::EtherealChains {
public:
	int levelCapNow() const { return levelCap; }
	int chargeNow() const { return charge_; }
	void setCharge(int value) { charge_ = value; }
	float partialNow() const { return partialCharge; }
	void setPartial(float value) { partialCharge = value; }
	int expNow() const { return exp; }
	void setExp(int value) { exp = value; }
	void pullEnemy(mechanics_ns::Ballistica& chain, hero_ns::Hero* hero,
	               actors::Char* enemy) {
		chainEnemy(chain, hero, enemy);
	}
	void pullLocation(mechanics_ns::Ballistica& chain,
	                  hero_ns::Hero* hero) {
		chainLocation(chain, hero);
	}
};

bool hasAction(const spd::ArrayList<spd::String>& actions,
               const char* wanted) {
	for (int i = 0; i < actions.size(); ++i) {
		if (actions.get(i).equals(wanted)) return true;
	}
	return false;
}

// Walks a Messages chain and checks each class name on the way.
void checkChain(const messages::MessageClass* c, const char* const* names,
                int count, const char* what) {
	for (int i = 0; i < count; ++i) {
		check(c != nullptr, what);
		if (c == nullptr) return;
		check(std::strcmp(c->name, names[i]) == 0, what);
		c = c->superclass;
	}
}

// ---------------------------------------------------------------------------
// CapeOfThorns
// ---------------------------------------------------------------------------

void testCapeIdentity() {
	const artifacts::CapeOfThorns cape;
	checkStr(spd::String(cape.javaClassName()), kCapeName, "cape javaClassName");
	check(cape.isInstanceOf(kCapeName), "cape is CapeOfThorns");
	check(cape.isInstanceOf(kArtifact), "cape is Artifact");
	check(cape.isInstanceOf(kKindofMisc), "cape is KindofMisc");
	check(cape.isInstanceOf(kEquipable), "cape is EquipableItem");
	check(cape.isInstanceOf(kItem), "cape is Item");
	check(!cape.isInstanceOf(kBuff), "cape is not a Buff");

	const char* const itemChain[] = {kCapeName, kArtifact, kKindofMisc,
	                                 kEquipable, kItem, "java.lang.Object"};
	checkChain(cape.messageClass(), itemChain, 6, "cape message chain");

	const spd::Ref<artifacts::CapeOfThorns::Thorns> thorns =
		spd::makeRef<artifacts::CapeOfThorns::Thorns>();
	checkStr(spd::String(thorns->javaClassName()), kThornsName,
	         "thorns javaClassName");
	check(thorns->isInstanceOf(kThornsName), "thorns is Thorns");
	check(thorns->isInstanceOf(kArtifactBuff), "thorns is ArtifactBuff");
	check(thorns->isInstanceOf(kBuff), "thorns is Buff");
	const char* const buffChain[] = {kThornsName, kArtifactBuff, kBuff};
	checkChain(thorns->messageClass(), buffChain, 3, "thorns message chain");

	checkStr(messages::Messages::get(cape.messageClass(), "name"),
	         "cape of thorns", "cape Messages.name");
	checkStr(messages::Messages::get(thorns->messageClass(), "name"),
	         "thorns", "thorns Messages.name");
}

void testCapeConstructor() {
	const spd::Ref<TestCape> cape = spd::makeRef<TestCape>();
	checkEq(cape->level(), 0, "cape starts at level 0");
	checkEq(cape->levelCapNow(), 10, "cape levelCap 10");
	checkEq(cape->chargeNow(), 0, "cape charge 0");
	checkEq(cape->chargeCapNow(), 100, "cape chargeCap 100");
	checkEq(cape->cooldownNow(), 0, "cape cooldown 0");
	checkStr(cape->defaultAction(), "NONE", "cape default action NONE");
	check(cape->bones, "cape keeps EquipableItem's bones default");
	check(!cape->unique, "cape is not unique");

	checkStr(cape->status(), "", "unidentified cape has no status");
	cape->levelKnown = true;
	cape->cursedKnown = true;
	checkStr(cape->status(), "0%", "chargeCap 100 shows a percentage");
}

void testCapeChargeAndThorns() {
	Fixture world;
	const spd::Ref<TestCape> cape = spd::makeRef<TestCape>();

	// Cooldown 0: charge gains Math.round(4*amount).
	cape->charge(world.hero.get(), 10.0f);
	checkEq(cape->chargeNow(), 40, "charge gains 4*amount");
	cape->setCooldown(3);
	cape->charge(world.hero.get(), 10.0f);
	checkEq(cape->chargeNow(), 40, "no charge gain while cooling down");
	cape->setCooldown(0);

	// Reaching the cap procs the attached Thorns (charge -> 0, cooldown set).
	const spd::Ref<artifacts::Artifact::ArtifactBuff> thorns = cape->passiveBuff();
	check(thorns->attachTo(*world.hero), "thorns attaches");
	cape->setCharge(99);
	cape->charge(world.hero.get(), 1.0f);
	checkEq(cape->chargeNow(), 0, "proc resets the charge");
	checkEq(cape->cooldownNow(), 10, "proc starts a 10+level cooldown");
	world.hero->remove(thorns);

	// Thorns itself.
	cape->setCooldown(0);
	const spd::Ref<artifacts::CapeOfThorns::Thorns> t =
		spd::makeRef<artifacts::CapeOfThorns::Thorns>();
	t->cape_ = cape.get();
	checkEq(t->icon(), spdn::ui::BuffIndicator::NONE, "inert thorns has no icon");
	cape->setCooldown(3);
	checkEq(t->icon(), 31, "radiating thorns uses THORNS (BuffIndicator 31)");
	check(t->desc().contains("Turns of thorns remaining: 3"),
	        "thorns desc carries the cooldown");

	check(t->act(), "thorns act returns true");
	checkEq(cape->cooldownNow(), 2, "act ticks the cooldown down");
	checkNear(t->cooldown(), 1.0f, "act spends one TICK");

	// proc while radiating: the damage is deflected and charged to exp. A cape
	// at the level cap never levels up, so exp is exactly the deflected amount
	// (CapeOfThorns.java:111-118 subtracts the threshold on level-up).
	const spd::Ref<TestCape> expCape = spd::makeRef<TestCape>();
	for (int i = 0; i < 10; ++i) expCape->upgrade();
	expCape->setCooldown(5);
	expCape->setExp(0);
	const spd::Ref<artifacts::CapeOfThorns::Thorns> expThorns =
		spd::makeRef<artifacts::CapeOfThorns::Thorns>();
	expThorns->cape_ = expCape.get();
	const int32_t returned = expThorns->proc(20, nullptr, nullptr);
	check(returned >= 0 && returned <= 20, "proc returns at most the damage");
	checkEq(expCape->expNow(), 20 - returned, "exp gains the deflected amount");

	// An adjacent attacker takes the deflected damage. The huge HP pool keeps
	// the attacker alive however the RNG lands.
	const spd::Ref<TestChar> attacker = world.makeChar(40, 100000);
	const spd::Ref<TestChar> defender = world.makeChar(41);
	cape->setCooldown(5);
	cape->setExp(0);
	int32_t totalDeflected = 0;
	for (int i = 0; i < 100; ++i) {
		totalDeflected += 10 - t->proc(10, attacker.get(), defender.get());
	}
	check(totalDeflected > 0, "some damage was deflected over 100 procs");
	checkEq(attacker->HP, 100000 - totalDeflected,
	        "the attacker takes exactly the deflected damage");

	// Enough deflected damage levels the cape up. A fresh cape starts one point
	// below the level-1 threshold ((0+1)*5), so one proc crosses it and stops at
	// level 1 -- the shared cape above is already at the cap from the loop.
	const spd::Ref<TestCape> lvlCape = spd::makeRef<TestCape>();
	const spd::Ref<artifacts::CapeOfThorns::Thorns> lvlThorns =
		spd::makeRef<artifacts::CapeOfThorns::Thorns>();
	lvlThorns->cape_ = lvlCape.get();
	lvlCape->setCooldown(5);
	lvlCape->setExp(5);
	lvlThorns->proc(10, nullptr, nullptr);
	checkEq(lvlCape->level(), 1, "exp threshold upgrades the cape");

	// detach goes inert and clears the charge.
	cape->setCooldown(4);
	cape->setCharge(50);
	check(t->attachTo(*world.hero), "thorns re-attaches for detach");
	t->detach();
	checkEq(cape->cooldownNow(), 0, "detach clears the cooldown");
	checkEq(cape->chargeNow(), 0, "detach clears the charge");
}

void testCapeBundle() {
	const spd::Ref<TestCape> cape = spd::makeRef<TestCape>();
	cape->levelKnown = true;
	cape->cursedKnown = true;
	cape->upgrade();  // level 1
	cape->setCharge(30);
	cape->setPartial(0.25f);
	cape->setExp(9);

	spd::Bundle saved;
	cape->storeInBundle(saved);
	const std::vector<std::string> want = {
		"quantity", "level", "levelKnown", "cursed", "cursedKnown",
		"kept_lost", "exp", "charge", "partialcharge"};
	check(saved.getKeys() == want, "cape save keys and order");
	checkEq(saved.getInt("exp"), 9, "cape saved exp");
	checkEq(saved.getInt("charge"), 30, "cape saved charge");

	artifacts::CapeOfThorns restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.level(), 1, "cape restored level");
	checkStr(restored.status(), "30%", "cape restored charge");
}

// ---------------------------------------------------------------------------
// ChaliceOfBlood
// ---------------------------------------------------------------------------

void testChaliceIdentity() {
	artifacts::ChaliceOfBlood chalice;
	checkStr(spd::String(chalice.javaClassName()), kChaliceName,
	         "chalice javaClassName");
	check(chalice.isInstanceOf(kChaliceName), "chalice is ChaliceOfBlood");
	check(chalice.isInstanceOf(kArtifact), "chalice is Artifact");
	check(chalice.isInstanceOf(kItem), "chalice is Item");

	const spd::Ref<artifacts::ChaliceOfBlood::chaliceRegen> regen =
		spd::makeRef<artifacts::ChaliceOfBlood::chaliceRegen>();
	checkStr(spd::String(regen->javaClassName()), kChaliceRegenName,
	         "chaliceRegen javaClassName");
	check(regen->isInstanceOf(kArtifactBuff), "chaliceRegen is ArtifactBuff");
	check(regen->isInstanceOf(kBuff), "chaliceRegen is Buff");

	checkStr(messages::Messages::get(chalice.messageClass(), "name"),
	         "chalice of blood", "chalice Messages.name");
	checkStr(messages::Messages::get(chalice.messageClass(), "ac_prick"),
	         "PRICK", "chalice Messages.ac_prick");

	const spd::Ref<artifacts::Artifact::ArtifactBuff> passive =
		chalice.passiveBuff();
	checkStr(spd::String(passive->javaClassName()), kChaliceRegenName,
	         "passiveBuff is chaliceRegen");
}

void testChalicePrickScaling() {
	const spd::Ref<TestChalice> chalice = spd::makeRef<TestChalice>();
	checkEq(chalice->levelCapNow(), 10, "chalice levelCap 10");

	checkEq(chalice->minDmg(), 3, "level 0 min");
	checkEq(chalice->maxDmg(), 7, "level 0 max");

	chalice->upgrade();  // level 1
	checkEq(chalice->minDmg(), 6, "level 1 min ceil(5.5)");
	checkEq(chalice->maxDmg(), 10, "level 1 max floor(10.5)");

	for (int i = 0; i < 4; ++i) chalice->upgrade();  // level 5
	checkEq(chalice->minDmg(), 66, "level 5 min ceil(65.5)");
	checkEq(chalice->maxDmg(), 94, "level 5 max floor(94.5)");

	for (int i = 0; i < 5; ++i) chalice->upgrade();  // level 10
	checkEq(chalice->minDmg(), 253, "level 10 min");
	checkEq(chalice->maxDmg(), 357, "level 10 max");
}

void testChalicePrick() {
	Fixture world;
	const spd::Ref<TestChalice> chalice = spd::makeRef<TestChalice>();
	world.hero->HP = 100;
	world.hero->HT = 100;

	chalice->poke(world.hero.get());
	check(world.hero->HP >= 93 && world.hero->HP <= 97,
	      "level-0 prick deals 3..7");
	checkEq(chalice->level(), 1, "a surviving prick upgrades the chalice");

	// The PRICK action is offered while equipped, below the cap and uncursed.
	world.hero->belongings.misc_ = chalice;
	check(hasAction(chalice->actions(world.hero.get()), "PRICK"),
	      "equipped chalice offers PRICK");
	chalice->cursed = true;
	check(!hasAction(chalice->actions(world.hero.get()), "PRICK"),
	      "cursed chalice offers no PRICK");
	chalice->cursed = false;
	world.hero->belongings.misc_ = nullptr;
}

void testChaliceCharge() {
	Fixture world;
	const spd::Ref<TestChalice> chalice = spd::makeRef<TestChalice>();

	// The exact heal delay at level 0: healDelay becomes exactly 1, so
	// heal = 5 with no random rounding (10 - 1.33f is Java's own value).
	const float exactAmount = 10.0f - 1.33f;

	world.hero->HP = 10;
	world.hero->HT = 100;
	chalice->charge(world.hero.get(), exactAmount);
	checkEq(world.hero->HP, 15, "charge heals five turns up-front");

	// Full HP: no heal.
	world.hero->HP = 100;
	chalice->charge(world.hero.get(), exactAmount);
	checkEq(world.hero->HP, 100, "no heal at full HP");

	// Cursed: no heal.
	world.hero->HP = 10;
	chalice->cursed = true;
	chalice->charge(world.hero.get(), exactAmount);
	checkEq(world.hero->HP, 10, "cursed chalice does not heal");
	chalice->cursed = false;

	// Starving: no heal. Hunger is ported, so the real Hunger.isStarving()
	// gate runs (Hero.isStarving's exact body is
	// Buff.affect(this, Hunger.class).isStarving()). Use that same instance:
	// earlier charge() calls already created the hero's Hunger, and a second
	// attached Hunger would be shadowed by the first in Char.buff(Class),
	// exactly as in Java's HashSet. affectHunger() does `level -= energy`, so
	// NEGATIVE energy raises the hunger meter.
	const spd::Ref<buffs_ns::Hunger> hunger =
		buffs_ns::Buff::affect<buffs_ns::Hunger>(
			world.hero->shared_from_this(),
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger");
	hunger->affectHunger(-449.0f, true);
	world.hero->HP = 10;
	chalice->charge(world.hero.get(), exactAmount);
	checkEq(world.hero->HP, 15,
	        "not starving yet (level 449 < 450) still heals");

	hunger->affectHunger(-1.0f, true);  // crosses STARVING (450)
	world.hero->HP = 90;
	chalice->charge(world.hero.get(), exactAmount);
	checkEq(world.hero->HP, 90, "starving hero gains no heal");
	world.hero->remove(hunger);
}

void testChaliceBundle() {
	const spd::Ref<TestChalice> chalice = spd::makeRef<TestChalice>();
	chalice->levelKnown = true;
	chalice->cursedKnown = true;
	chalice->upgrade();
	chalice->upgrade();  // level 2
	chalice->setCharge(4);
	chalice->setPartial(0.5f);
	chalice->setExp(11);

	spd::Bundle saved;
	chalice->storeInBundle(saved);
	const std::vector<std::string> want = {
		"quantity", "level", "levelKnown", "cursed", "cursedKnown",
		"kept_lost", "exp", "charge", "partialcharge"};
	check(saved.getKeys() == want, "chalice save keys and order");
	checkEq(saved.getInt("exp"), 11, "chalice saved exp");

	artifacts::ChaliceOfBlood restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.level(), 2, "chalice restored level");
	checkStr(restored.status(), "4", "chalice restored charge");
}

// ---------------------------------------------------------------------------
// AlchemistsToolkit
// ---------------------------------------------------------------------------

void testToolkitIdentity() {
	const artifacts::AlchemistsToolkit toolkit;
	checkStr(spd::String(toolkit.javaClassName()), kToolkitName,
	         "toolkit javaClassName");
	check(toolkit.isInstanceOf(kToolkitName), "toolkit is AlchemistsToolkit");
	check(toolkit.isInstanceOf(kArtifact), "toolkit is Artifact");
	check(toolkit.isInstanceOf(kItem), "toolkit is Item");

	const spd::Ref<artifacts::AlchemistsToolkit::kitEnergy> energy =
		spd::makeRef<artifacts::AlchemistsToolkit::kitEnergy>();
	checkStr(spd::String(energy->javaClassName()), kKitEnergyName,
	         "kitEnergy javaClassName");
	check(energy->isInstanceOf(kArtifactBuff), "kitEnergy is ArtifactBuff");
	check(energy->isInstanceOf(kBuff), "kitEnergy is Buff");

	checkStr(messages::Messages::get(toolkit.messageClass(), "name"),
	         "alchemist's toolkit", "toolkit Messages.name");
	checkStr(messages::Messages::get(toolkit.messageClass(), "ac_brew"),
	         "BREW", "toolkit Messages.ac_brew");
	checkStr(messages::Messages::get(toolkit.messageClass(), "ac_energize"),
	         "ENERGIZE", "toolkit Messages.ac_energize");
}

void testToolkitConstructor() {
	const spd::Ref<TestToolkit> toolkit = spd::makeRef<TestToolkit>();
	checkEq(toolkit->level(), 0, "toolkit starts at level 0");
	checkEq(toolkit->chargeNow(), 0, "toolkit charge 0");
	checkNear(toolkit->partialNow(), 0.0f, "toolkit partial 0");
	checkNear(toolkit->warmUp(), 0.0f, "toolkit warm-up 0");
	checkStr(toolkit->defaultAction(), "BREW", "toolkit default action BREW");
	checkStr(toolkit->status(), "", "unidentified toolkit has no status");
}

void testToolkitEnergy() {
	Fixture world;
	const spd::Ref<TestToolkit> toolkit = spd::makeRef<TestToolkit>();

	// availableEnergy / consumeEnergy.
	toolkit->setCharge(5);
	checkEq(toolkit->availableEnergy(), 5, "stored energy is available");
	checkEq(toolkit->consumeEnergy(3), 0, "consume within the store");
	checkEq(toolkit->chargeNow(), 2, "consume removes energy");
	checkEq(toolkit->consumeEnergy(5), 3, "consume returns the shortfall");
	checkEq(toolkit->chargeNow(), 0, "store floors at 0");

	// charge(): a quarter of the amount, rolled over into whole energy.
	toolkit->setCharge(0);
	toolkit->setPartial(0.0f);
	toolkit->charge(world.hero.get(), 4.0f);
	checkEq(toolkit->chargeNow(), 1, "charge rolls over a whole energy");
	toolkit->charge(world.hero.get(), 2.0f);
	checkEq(toolkit->chargeNow(), 1, "half an energy is partial");
	checkNear(toolkit->partialNow(), 0.5f, "partial kept");

	// kitEnergy::gainCharge(): (2 + level) * levelPortion.
	const spd::Ref<artifacts::AlchemistsToolkit::kitEnergy> energy =
		spd::makeRef<artifacts::AlchemistsToolkit::kitEnergy>();
	energy->toolkit_ = toolkit.get();
	energy->attachTo(*world.hero);
	toolkit->setCharge(0);
	toolkit->setPartial(0.0f);
	energy->gainCharge(1.0f);
	checkEq(toolkit->chargeNow(), 2, "level-0 kit gains 2 energy");
	checkNear(toolkit->partialNow(), 0.0f, "no partial left");

	// MagicImmune suppresses the gain.
	const spd::Ref<buffs_ns::Buff> immune = spd::makeRef<FakeMagicImmune>();
	immune->attachTo(*world.hero);
	energy->gainCharge(1.0f);
	checkEq(toolkit->chargeNow(), 2, "Magic-Immune kit gains nothing");
	world.hero->remove(immune);

	// Cursed suppresses the gain.
	toolkit->cursed = true;
	energy->gainCharge(1.0f);
	checkEq(toolkit->chargeNow(), 2, "cursed kit gains nothing");
	toolkit->cursed = false;

	// act(): the warm-up countdown.
	toolkit->setWarmUp(101.0f);
	check(energy->act(), "kit act returns true");
	checkNear(toolkit->warmUp(), 100.0f, "101 snaps to 100");
	checkNear(energy->cooldown(), 1.0f, "kit act spends one TICK");
	energy->act();
	checkNear(toolkit->warmUp(), 99.0f, "100 - 100/(10-0)^2");
	energy->act();
	checkNear(toolkit->warmUp(), 98.0f, "one more tick");

	// Level 10 finishes warming instantly.
	toolkit->setWarmUp(50.0f);
	for (int i = 0; i < 10; ++i) toolkit->upgrade();
	checkEq(toolkit->level(), 10, "toolkit at level 10");
	energy->act();
	checkNear(toolkit->warmUp(), 0.0f, "level 10 ends the warm-up");

	// status() shows the warming percentage while equipped.
	world.hero->belongings.misc_ = toolkit;
	toolkit->levelKnown = true;
	toolkit->cursedKnown = true;
	toolkit->setWarmUp(50.0f);
	checkStr(toolkit->status(), "50%", "warming status is 100 - warmUp");

	// actions(): BREW always, ENERGIZE below the level cap.
	spd::ArrayList<spd::String> acts = toolkit->actions(world.hero.get());
	check(hasAction(acts, "BREW"), "equipped toolkit offers BREW");
	check(!hasAction(acts, "ENERGIZE"),
	      "level-10 toolkit offers no ENERGIZE");
	world.hero->belongings.misc_ = nullptr;

	world.hero->remove(energy);
}

void testToolkitBundle() {
	const spd::Ref<TestToolkit> toolkit = spd::makeRef<TestToolkit>();
	toolkit->levelKnown = true;
	toolkit->cursedKnown = true;
	toolkit->upgrade();
	toolkit->setCharge(4);
	toolkit->setPartial(0.5f);
	toolkit->setWarmUp(42.0f);

	spd::Bundle saved;
	toolkit->storeInBundle(saved);
	const std::vector<std::string> want = {
		"quantity", "level", "levelKnown", "cursed", "cursedKnown",
		"kept_lost", "exp", "charge", "partialcharge", "warm_up"};
	check(saved.getKeys() == want, "toolkit save keys and order");
	checkNear(saved.getFloat("warm_up"), 42.0f, "warm_up value");

	const spd::Ref<TestToolkit> restored = spd::makeRef<TestToolkit>();
	restored->restoreFromBundle(saved);
	checkEq(restored->level(), 1, "toolkit restored level");
	checkStr(restored->status(), "4", "toolkit restored charge");
	checkNear(restored->warmUp(), 42.0f, "toolkit restored warm_up");
}

// ---------------------------------------------------------------------------
// EtherealChains
// ---------------------------------------------------------------------------

void testChainsIdentity() {
	artifacts::EtherealChains chains;
	checkStr(spd::String(chains.javaClassName()), kChainsName,
	         "chains javaClassName");
	check(chains.isInstanceOf(kChainsName), "chains is EtherealChains");
	check(chains.isInstanceOf(kArtifact), "chains is Artifact");
	check(chains.isInstanceOf(kItem), "chains is Item");
	checkStr(spd::String(artifacts::EtherealChains::AC_CAST), "CAST",
	         "AC_CAST");

	const spd::Ref<artifacts::EtherealChains::chainsRecharge> recharge =
		spd::makeRef<artifacts::EtherealChains::chainsRecharge>();
	checkStr(spd::String(recharge->javaClassName()), kChainsRechargeName,
	         "chainsRecharge javaClassName");
	check(recharge->isInstanceOf(kArtifactBuff),
	      "chainsRecharge is ArtifactBuff");
	check(recharge->isInstanceOf(kBuff), "chainsRecharge is Buff");

	checkStr(messages::Messages::get(chains.messageClass(), "name"),
	         "ethereal chains", "chains Messages.name");
	checkStr(messages::Messages::get(chains.messageClass(), "ac_cast"),
	         "CAST", "chains Messages.ac_cast");
	checkStr(chains.prompt(), "Choose a location to target.",
	         "chains prompt");
}

void testChainsConstructor() {
	const spd::Ref<TestChains> chains = spd::makeRef<TestChains>();
	checkEq(chains->level(), 0, "chains start at level 0");
	checkEq(chains->levelCapNow(), 5, "chains levelCap 5");
	checkEq(chains->expNow(), 0, "chains exp 0");
	checkEq(chains->chargeNow(), 5, "chains charge 5");
	checkStr(chains->defaultAction(), "CAST", "chains default action CAST");
	check(chains->usesTargeting, "chains use targeting");
	checkEq(chains->targetingPos(nullptr, 42), 42, "targetingPos returns dst");
	checkStr(chains->status(), "", "unidentified chains have no status");
	chains->levelKnown = true;
	chains->cursedKnown = true;
	checkStr(chains->status(), "5", "chargeCap 0 shows the raw charge");
}

void testChainsChargeAndRecharge() {
	Fixture world;
	const spd::Ref<TestChains> chains = spd::makeRef<TestChains>();
	const spd::Ref<artifacts::EtherealChains::chainsRecharge> recharge =
		spd::makeRef<artifacts::EtherealChains::chainsRecharge>();
	recharge->chains_ = chains.get();
	recharge->attachTo(*world.hero);

	// charge(): up to twice the soft cap.
	chains->setCharge(5);
	chains->setPartial(0.0f);
	chains->charge(world.hero.get(), 10.0f);  // +5
	checkEq(chains->chargeNow(), 10, "charge reaches the double soft cap");
	chains->charge(world.hero.get(), 10.0f);
	checkEq(chains->chargeNow(), 10, "no charge past the double soft cap");
	chains->cursed = true;
	chains->setCharge(0);
	chains->charge(world.hero.get(), 100.0f);
	checkEq(chains->chargeNow(), 0, "cursed chains gain nothing");
	chains->cursed = false;

	// chainsRecharge::act(): 1/(40 - 2*missing).
	chains->setCharge(0);
	chains->setPartial(0.0f);
	check(recharge->act(), "recharge act returns true");
	checkNear(chains->partialNow(), 1.0f / 30.0f, "level-0 recharge tick");

	// Rollover into a charge.
	chains->setPartial(0.99f);
	recharge->act();
	checkEq(chains->chargeNow(), 1, "partial rolls over into a charge");

	// Level-up through gainExp(): 100 exp is not enough (strict >).
	chains->setExp(0);
	chains->setCharge(0);
	chains->setPartial(0.0f);
	recharge->gainExp(1.0f);
	checkEq(chains->expNow(), 100, "gainExp adds levelPortion*100");
	checkNear(chains->partialNow(), 6.0f, "gainExp adds levelPortion*6");
	recharge->gainExp(0.1f);
	checkEq(chains->level(), 1, "exp past the threshold upgrades");
	checkEq(chains->expNow(), 10, "exp keeps the remainder");

	// Soft-cap slowdown: charge above 5+2*level scales the portion down.
	chains->setCharge(20);
	chains->setPartial(0.0f);
	const int32_t expBefore = chains->expNow();
	recharge->gainExp(1.0f);
	checkEq(chains->expNow(), expBefore + 100, "exp is not slowed");
	checkNear(chains->partialNow(), 6.0f * (7.0f / 20.0f),
	          "charge gain is scaled past the soft cap");

	// Cursed and zero portion are no-ops.
	chains->cursed = true;
	const int32_t expCursed = chains->expNow();
	recharge->gainExp(1.0f);
	checkEq(chains->expNow(), expCursed, "cursed gainExp does nothing");
	chains->cursed = false;

	// Cursed recharge eventually applies Cripple (Random.Int(100) == 0).
	chains->cursed = true;
	for (int i = 0; i < 5000 && world.hero->buff(kCripple) == nullptr; ++i) {
		recharge->act();
	}
	check(world.hero->buff(kCripple) != nullptr,
	      "cursed recharge eventually cripples");
	chains->cursed = false;

	// resetForTrinity(): the base body plus the soft-cap charge.
	chains->resetForTrinity(10);
	checkEq(chains->level(), 5, "trinity level = visible*levelCap/10");
	checkEq(chains->chargeNow(), 5 + 5 * 2, "trinity charge is the soft cap");
}

void testChainsPull() {
	Fixture world;
	const spd::Ref<TestChains> chains = spd::makeRef<TestChains>();
	const spd::Ref<hero_ns::Hero> hero = world.hero;
	hero->pos = 40;
	hero->HP = 100;
	hero->HT = 100;

	// Immovable enemy: nothing happens.
	const spd::Ref<TestChar> rock = world.makeChar(43);
	rock->addProperty(actors::Char::Property::IMMOVABLE);
	{
		mechanics_ns::Ballistica chain(40, 43,
		                              mechanics_ns::Ballistica::STOP_TARGET);
		chains->setCharge(5);
		chains->pullEnemy(chain, hero.get(), rock.get());
		checkEq(rock->pos, 43, "immovable enemy is not pulled");
		checkEq(chains->chargeNow(), 5, "immovable pull costs nothing");
	}
	actors::Actor::remove(rock);

	// No empty spot on the path (41 and 42 are occupied): nothing moves.
	const spd::Ref<TestChar> blocked = world.makeChar(41);
	const spd::Ref<TestChar> blocked2 = world.makeChar(42);
	const spd::Ref<TestChar> stuck = world.makeChar(43);
	{
		mechanics_ns::Ballistica chain(40, 43,
		                              mechanics_ns::Ballistica::STOP_TARGET);
		chains->setCharge(5);
		chains->pullEnemy(chain, hero.get(), stuck.get());
		checkEq(stuck->pos, 43, "no-space enemy is not pulled");
		checkEq(chains->chargeNow(), 5, "no-space pull costs nothing");
	}
	actors::Actor::remove(blocked);
	actors::Actor::remove(blocked2);
	actors::Actor::remove(stuck);

	// Not enough charge.
	{
		const spd::Ref<TestChar> enemy = world.makeChar(43);
		mechanics_ns::Ballistica chain(40, 43,
		                              mechanics_ns::Ballistica::STOP_TARGET);
		chains->setCharge(0);
		chains->pullEnemy(chain, hero.get(), enemy.get());
		checkEq(enemy->pos, 43, "unaffordable pull does not move");
		checkEq(chains->chargeNow(), 0, "unaffordable pull costs nothing");
		actors::Actor::remove(enemy);
	}

	// A real pull: the enemy lands right next to the hero.
	{
		const spd::Ref<TestChar> enemy = world.makeChar(43);
		mechanics_ns::Ballistica chain(40, 43,
		                              mechanics_ns::Ballistica::STOP_TARGET);
		chains->setCharge(5);
		chains->pullEnemy(chain, hero.get(), enemy.get());
		checkEq(enemy->pos, 41, "enemy is pulled to the nearest free cell");
		checkEq(chains->chargeNow(), 3,
		        "pull costs the distance (43 -> 41 = 2)");
		actors::Actor::remove(enemy);
	}

	// chainLocation: rooted hero is not pulled.
	hero->pos = 40;
	hero->rooted = true;
	{
		mechanics_ns::Ballistica chain(40, 41,
		                              mechanics_ns::Ballistica::STOP_TARGET);
		chains->setCharge(5);
		chains->pullLocation(chain, hero.get());
		checkEq(hero->pos, 40, "rooted hero is not pulled");
	}
	hero->rooted = false;

	// chainLocation: a wall at 42 makes 41 a valid grab point.
	world.level->map[static_cast<size_t>(42)] = levels_ns::Terrain::WALL;
	world.level->buildFlagMaps();
	hero->pos = 40;
	{
		mechanics_ns::Ballistica chain(40, 41,
		                              mechanics_ns::Ballistica::STOP_TARGET);
		chains->setCharge(5);
		chains->pullLocation(chain, hero.get());
		checkEq(hero->pos, 41, "hero is pulled to the grab point");
		checkEq(chains->chargeNow(), 4, "pull costs one charge");
	}

	// chainLocation: nothing solid to grab (cell 50 is far from the wall).
	hero->pos = 40;
	{
		mechanics_ns::Ballistica chain(40, 50,
		                              mechanics_ns::Ballistica::STOP_TARGET);
		chains->setCharge(5);
		chains->pullLocation(chain, hero.get());
		checkEq(hero->pos, 40, "no grab point, no pull");
		checkEq(chains->chargeNow(), 5, "no grab point costs nothing");
	}

	// castAt(): the visited/mapped gate, the reachability map and the enemy
	// dispatch (the CellSelector that would normally call it is UI-only).
	{
		const spd::Ref<TestChar> enemy = world.makeChar(43);
		hero->pos = 40;
		world.level->visited[43] = 1;
		chains->setCharge(5);
		chains->setCurrent(hero.get());
		chains->castAt(43);
		checkEq(enemy->pos, 41, "castAt pulls the enemy on the path");
		checkEq(chains->chargeNow(), 3, "castAt spends the pull charge");
		actors::Actor::remove(enemy);
		chains->setCurrent(nullptr);
	}

	// execute(CAST)'s gate chain: the cell selector itself is UI-only.
	chains->levelKnown = true;
	chains->cursedKnown = true;
	world.hero->belongings.misc_ = chains;
	chains->setCharge(3);
	chains->execute(world.hero.get(),
	                spd::String(artifacts::EtherealChains::AC_CAST));
	check(chains->usesTargeting, "equipped cast keeps targeting on");
	world.hero->belongings.misc_ = nullptr;
	chains->execute(world.hero.get(),
	                spd::String(artifacts::EtherealChains::AC_CAST));
	check(!chains->usesTargeting, "unequipped cast turns targeting off");
	chains->setCurrent(nullptr);
}

void testChainsBundle() {
	const spd::Ref<TestChains> chains = spd::makeRef<TestChains>();
	chains->levelKnown = true;
	chains->cursedKnown = true;
	chains->upgrade();
	chains->setCharge(7);
	chains->setPartial(0.5f);
	chains->setExp(20);

	spd::Bundle saved;
	chains->storeInBundle(saved);
	const std::vector<std::string> want = {
		"quantity", "level", "levelKnown", "cursed", "cursedKnown",
		"kept_lost", "exp", "charge", "partialcharge"};
	check(saved.getKeys() == want, "chains save keys and order");

	artifacts::EtherealChains restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.level(), 1, "chains restored level");
	checkStr(restored.status(), "7", "chains restored charge");
}

}  // namespace

int main() {
	testCapeIdentity();
	testCapeConstructor();
	testCapeChargeAndThorns();
	testCapeBundle();

	testChaliceIdentity();
	testChalicePrickScaling();
	testChalicePrick();
	testChaliceCharge();
	testChaliceBundle();

	testToolkitIdentity();
	testToolkitConstructor();
	testToolkitEnergy();
	testToolkitBundle();

	testChainsIdentity();
	testChainsConstructor();
	testChainsChargeAndRecharge();
	testChainsPull();
	testChainsBundle();

	if (g_failures == 0) {
		std::printf("test_artifacts_a: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_artifacts_a: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
