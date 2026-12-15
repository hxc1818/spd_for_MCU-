// Unit tests for the Wave 30A core artifacts DriedRose, SandalsOfNature and
// SkeletonKey plus their nested types
// (src/game/.../items/artifacts/{DriedRose,SandalsOfNature,SkeletonKey}.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity: the JVM binary names, the isInstanceOf chains artifact ->
//     Artifact -> KindofMisc -> EquipableItem -> Item, buff -> ArtifactBuff ->
//     Buff, KeyWall -> Blob and KeyReplacementTracker -> Buff, and the
//     Messages chains with real text.
//  2. The Java instance initializers: DriedRose (charge/cap 100, levelCap 10,
//     SUMMON), SandalsOfNature (charge 0, cap 100, levelCap 3, ROOT) and
//     SkeletonKey (charge/cap 3 + level/2, levelCap 10, INSERT), plus the
//     level/upgrade charge-cap math.
//  3. The mechanics: DriedRose charge rollover and roseRecharge's
//     strict-> rollover; SandalsOfNature charge, Naturalism's per-grass
//     curve, the seed-charge requirements and seed selection; SkeletonKey
//     charge, keyRecharge's curve, gainExp, the targeter's hero-locked door,
//     door-lock and spectral-wall branches on a Level, KeyWall's evolve/flag
//     lifecycle and KeyReplacementTracker's depth bookkeeping.
//  4. Bundle round trips with Java's exact key order for DriedRose,
//     SandalsOfNature, SkeletonKey, Petal, KeyWall and the tracker.
//
// The checked-in generated registry still maps these classes to
// unportedClass() stubs (integration regenerates it), so every save round trip
// is done directly through storeInBundle/restoreFromBundle. The nested objects
// inside a bundle are restored through small locally registered probe classes,
// which is the same registry the game uses without colliding with a stub.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/DriedRose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/SandalsOfNature.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/SkeletonKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/generated_plants.generated.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace hero_ns = actors::hero;
namespace buffs_ns = actors::buffs;
namespace items_ns = spdn::items;
namespace artifacts = items_ns::artifacts;
namespace levels = spdn::levels;
namespace messages = spdn::messages;
namespace plants = spdn::plants;

const char* const kRose =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.DriedRose";
const char* const kRoseRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"DriedRose$roseRecharge";
const char* const kPetal =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"DriedRose$Petal";
const char* const kSandals =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SandalsOfNature";
const char* const kNaturalism =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SandalsOfNature$Naturalism";
const char* const kSkeletonKey =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.SkeletonKey";
const char* const kKeyRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SkeletonKey$keyRecharge";
const char* const kKeyWall =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SkeletonKey$KeyWall";
const char* const kKeyTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SkeletonKey$KeyReplacementTracker";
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
const char* const kBlob =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob";
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";
const char* const kFirebloomSeed =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom$Seed";

// Locally registered probe classes: the nested-object halves of the save round
// trips need a registry entry that no generated unportedClass() stub shadows.
// ProbeWeapon/ProbeArmor live under the game's items package because
// DriedRose's -fno-rtti Bundlable downcast does the port's package sanity
// check (the Thief::restoreFromBundle rule) before isInstanceOf, exactly as a
// real saved Item would.
const char* const kProbeSeed = "com.testartifactsc.ProbeSeed";
const char* const kProbeWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.ProbeWeapon";
const char* const kProbeArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.ProbeArmor";

class ProbeSeed : public plants::Plant::Seed {
public:
	const char* javaClassName() const override { return kProbeSeed; }
	bool isInstanceOf(const char* javaClassName) const override {
		return std::strcmp(javaClassName, kProbeSeed) == 0 ||
		       plants::Plant::Seed::isInstanceOf(javaClassName);
	}
	const messages::MessageClass* messageClass() const override {
		static const messages::MessageClass kChain{
			kProbeSeed, plants::Plant::Seed::messageClass()};
		return &kChain;
	}
};

class ProbeWeapon : public items_ns::weapon::melee::MeleeWeapon {
public:
	const char* javaClassName() const override { return kProbeWeapon; }
	bool isInstanceOf(const char* javaClassName) const override {
		return std::strcmp(javaClassName, kProbeWeapon) == 0 ||
		       items_ns::weapon::melee::MeleeWeapon::isInstanceOf(
		           javaClassName);
	}
	const messages::MessageClass* messageClass() const override {
		static const messages::MessageClass kChain{
			kProbeWeapon,
			items_ns::weapon::melee::MeleeWeapon::messageClass()};
		return &kChain;
	}
};

class ProbeArmor : public items_ns::armor::Armor {
public:
	// Armor has no default constructor; tier 1 is the cheapest real armor.
	ProbeArmor() : items_ns::armor::Armor(1) {}

	const char* javaClassName() const override { return kProbeArmor; }
	bool isInstanceOf(const char* javaClassName) const override {
		return std::strcmp(javaClassName, kProbeArmor) == 0 ||
		       items_ns::armor::Armor::isInstanceOf(javaClassName);
	}
	const messages::MessageClass* messageClass() const override {
		static const messages::MessageClass kChain{
			kProbeArmor, items_ns::armor::Armor::messageClass()};
		return &kChain;
	}
};

// The registration side effect is the point; the bools are not read.
[[maybe_unused]] const bool kProbeSeedRegistered =
	SPD_REGISTER_CLASS(kProbeSeed, ProbeSeed);
[[maybe_unused]] const bool kProbeWeaponRegistered =
	SPD_REGISTER_CLASS(kProbeWeapon, ProbeWeapon);
[[maybe_unused]] const bool kProbeArmorRegistered =
	SPD_REGISTER_CLASS(kProbeArmor, ProbeArmor);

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
	if (diff > 1e-5f) {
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

void checkContains(const spd::String& got, const char* part, const char* what) {
	++g_checks;
	if (!got.contains(part)) {
		std::fprintf(stderr, "FAIL: %s (\"%s\" not in \"%s\")\n", what, part,
		             got.c_str());
		++g_failures;
	}
}

void checkKeys(const spd::Bundle& bundle,
               const std::vector<std::string>& want, const char* what) {
	++g_checks;
	if (bundle.getKeys() != want) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		for (const std::string& key : bundle.getKeys()) {
			std::fprintf(stderr, "  got  %s\n", key.c_str());
		}
		for (const std::string& key : want) {
			std::fprintf(stderr, "  want %s\n", key.c_str());
		}
		++g_failures;
	}
}

const messages::MessageClass* chainAt(const messages::MessageClass* c,
                                      int index) {
	for (int i = 0; i < index && c != nullptr; i++) {
		c = c->superclass;
	}
	return c;
}

// The smallest concrete Level (Level is abstract in Java too).
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testartifactsc.TestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

actors::Char* heroProvider() {
	return spdn::Dungeon::hero.get();
}

int g_observed = 0;
void countObserve() { ++g_observed; }

bool ghostQuestDone() { return true; }

// A square EMPTY level plus, unless disabled, an installed Hero. Border cells
// stay solid, so tests use interior cells only.
struct Fixture {
	spd::Ref<TestLevel> level;
	spd::Ref<hero_ns::Hero> hero;
	int size_ = 9;

	explicit Fixture(int size = 9, bool installHero = true) : size_(size) {
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::hero = nullptr;
		actors::Actor::clear();
		spdn::Dungeon::setObserveHookForTest(nullptr);
		artifacts::DriedRose::setGhostQuestCompletedProvider(nullptr);
		g_observed = 0;

		level = spd::makeRef<TestLevel>();
		level->setSize(size, size);
		level->map.assign(static_cast<size_t>(size * size),
		                  levels::Terrain::EMPTY);
		level->buildFlagMaps();
		level->heroFOV.assign(static_cast<size_t>(size * size), 0);
		level->visited.assign(static_cast<size_t>(size * size), 0);
		level->mapped.assign(static_cast<size_t>(size * size), 0);
		spdn::Dungeon::level = level;
		spdn::Dungeon::depth = 1;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::gold = 0;

		hero = spd::makeRef<hero_ns::Hero>();
		if (installHero) {
			spdn::Dungeon::hero = hero;
			spdn::Dungeon::setHeroCharProvider(&heroProvider);
		}
	}

	~Fixture() {
		artifacts::DriedRose::setGhostQuestCompletedProvider(nullptr);
		actors::Actor::clear();
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::depth = 1;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::gold = 0;
		spdn::Dungeon::setObserveHookForTest(nullptr);
	}

	Fixture(const Fixture&) = delete;
	Fixture& operator=(const Fixture&) = delete;

	int cell(int x, int y) const { return y * size_ + x; }
};

// A stand-in for the unported MagicImmune: buff() is an exact dotted-name
// match, so this is the one buff a ported body can see as MagicImmune.
class FakeMagicImmune : public buffs_ns::Buff {
public:
	const char* javaClassName() const override { return kMagicImmune; }
};

// ---------------------------------------------------------------------------
// Accessor subclasses: only the protected Artifact state, for assertions.
// ---------------------------------------------------------------------------

class TestRose : public artifacts::DriedRose {
public:
	int chargeNow() const { return charge_; }
	void setCharge(int v) { charge_ = v; }
	int chargeCapNow() const { return chargeCap; }
	void setChargeCap(int v) { chargeCap = v; }
	float partialNow() const { return partialCharge; }
	void setPartial(float v) { partialCharge = v; }
	int levelCapNow() const { return levelCap; }
	int expNow() const { return exp; }
	void setExp(int v) { exp = v; }
};

class TestSandals : public artifacts::SandalsOfNature {
public:
	int chargeNow() const { return charge_; }
	void setCharge(int v) { charge_ = v; }
	int chargeCapNow() const { return chargeCap; }
	void setChargeCap(int v) { chargeCap = v; }
	float partialNow() const { return partialCharge; }
	void setPartial(float v) { partialCharge = v; }
	int levelCapNow() const { return levelCap; }
};

class TestKey : public artifacts::SkeletonKey {
public:
	int chargeNow() const { return charge_; }
	void setCharge(int v) { charge_ = v; }
	int chargeCapNow() const { return chargeCap; }
	void setChargeCap(int v) { chargeCap = v; }
	float partialNow() const { return partialCharge; }
	void setPartial(float v) { partialCharge = v; }
	int expNow() const { return exp; }
	void setExp(int v) { exp = v; }
	int levelCapNow() const { return levelCap; }
};

// ---------------------------------------------------------------------------
// DriedRose
// ---------------------------------------------------------------------------

void testRoseIdentity() {
	artifacts::DriedRose rose;
	checkStr(spd::String(rose.javaClassName()), kRose, "rose javaClassName");
	check(rose.isInstanceOf(kRose), "rose is itself");
	check(rose.isInstanceOf(kArtifact), "rose is Artifact");
	check(rose.isInstanceOf(kKindofMisc), "rose is KindofMisc");
	check(rose.isInstanceOf(kEquipable), "rose is EquipableItem");
	check(rose.isInstanceOf(kItem), "rose is Item");
	check(!rose.isInstanceOf(kBuff), "rose is not a Buff");

	const messages::MessageClass* c = rose.messageClass();
	checkStr(spd::String(chainAt(c, 0)->name), kRose, "chain: DriedRose");
	checkStr(spd::String(chainAt(c, 1)->name), kArtifact, "chain: Artifact");

	checkStr(messages::Messages::get(rose.messageClass(), "name"),
	         "dried rose", "Messages: rose name");
	checkStr(messages::Messages::get(rose.messageClass(), "ac_summon"),
	         "SUMMON", "Messages: ac_summon");
	checkStr(messages::Messages::get(rose.messageClass(), "ac_direct"),
	         "DIRECT", "Messages: ac_direct");
	checkStr(messages::Messages::get(rose.messageClass(), "ac_outfit"),
	         "OUTFIT", "Messages: ac_outfit");

	const spd::Ref<artifacts::DriedRose::roseRecharge> recharge =
		spd::makeRef<artifacts::DriedRose::roseRecharge>();
	checkStr(spd::String(recharge->javaClassName()), kRoseRecharge,
	         "roseRecharge javaClassName");
	check(recharge->isInstanceOf(kRoseRecharge), "roseRecharge is itself");
	check(recharge->isInstanceOf(kArtifactBuff),
	      "roseRecharge is ArtifactBuff");
	check(recharge->isInstanceOf(kBuff), "roseRecharge is Buff");

	const spd::Ref<artifacts::DriedRose::Petal> petal =
		spd::makeRef<artifacts::DriedRose::Petal>();
	checkStr(spd::String(petal->javaClassName()), kPetal,
	         "Petal javaClassName");
	check(petal->isInstanceOf(kPetal), "Petal is itself");
	check(petal->isInstanceOf(kItem), "Petal is Item");
	check(!petal->isInstanceOf(kBuff), "Petal is not a Buff");
	checkStr(messages::Messages::get(petal->messageClass(), "name"),
	         "dried petal", "Messages: petal name");
	checkContains(messages::Messages::get(petal->messageClass(), "desc"),
	              "frail dried up petal", "Messages: petal desc");
}

void testRoseConstructorAndLevel() {
	const spd::Ref<TestRose> rose = spd::makeRef<TestRose>();
	checkEq(rose->level(), 0, "rose starts at level 0");
	checkEq(rose->chargeNow(), 100, "rose charge 100");
	checkEq(rose->chargeCapNow(), 100, "rose chargeCap 100");
	checkNear(rose->partialNow(), 0.0f, "rose partial 0");
	checkEq(rose->levelCapNow(), 10, "rose levelCap 10");
	checkStr(rose->defaultAction(), "SUMMON", "rose default action SUMMON");

	rose->level(4);
	checkEq(rose->ghostStrength(), 15, "ghostStrength = 13 + level/2");
	rose->level(10);
	checkEq(rose->ghostStrength(), 18, "ghostStrength at +10");

	// droppedPetals follows the level on upgrade (well-of-transmutation rule).
	rose->level(3);
	rose->upgrade();
	checkEq(rose->droppedPetals, 3, "upgrade keeps droppedPetals >= old level");
	checkEq(rose->level(), 4, "upgrade raises the level");
}

void testRoseCharge() {
	Fixture env;
	const spd::Ref<TestRose> rose = spd::makeRef<TestRose>();
	rose->setCharge(0);

	// 4x the amount, non-strict rollover.
	rose->charge(env.hero.get(), 0.25f);  // exactly 1.0 -> one charge
	checkEq(rose->chargeNow(), 1, "exactly 1.0 rolls into a charge (>=)");
	checkNear(rose->partialNow(), 0.0f, "no remainder");

	rose->charge(env.hero.get(), 10.0f);  // 40
	checkEq(rose->chargeNow(), 41, "40 charges from amount 10");
	checkNear(rose->partialNow(), 0.0f, "partial consumed");

	rose->setCharge(99);
	rose->setPartial(0.5f);
	rose->charge(env.hero.get(), 1.0f);  // 4 -> 4.5
	checkEq(rose->chargeNow(), 100, "charge clamps at the cap");
	checkNear(rose->partialNow(), 0.0f, "full charge resets partial");

	rose->setCharge(50);
	rose->cursed = true;
	rose->charge(env.hero.get(), 100.0f);
	checkEq(rose->chargeNow(), 50, "cursed rose gains nothing");
	rose->cursed = false;

	const spd::Ref<FakeMagicImmune> immune =
		spd::makeRef<FakeMagicImmune>();
	immune->attachTo(*env.hero);
	rose->setCharge(0);
	rose->charge(env.hero.get(), 100.0f);
	checkEq(rose->chargeNow(), 0, "MagicImmune suppresses the gain");
	immune->detach();
}

void testRoseRecharge() {
	Fixture env;
	const spd::Ref<TestRose> rose = spd::makeRef<TestRose>();
	const spd::Ref<artifacts::Artifact::ArtifactBuff> passive =
		rose->passiveBuff();
	const spd::Ref<artifacts::DriedRose::roseRecharge> recharge =
		std::static_pointer_cast<artifacts::DriedRose::roseRecharge>(passive);
	check(recharge != nullptr, "passive is roseRecharge");
	check(recharge->rose_ == rose.get(), "buff points at its rose");
	recharge->attachTo(*env.hero);

	rose->setCharge(0);
	rose->setPartial(0.0f);
	check(recharge->act(), "recharge act returns true");
	checkNear(rose->partialNow(), 0.2f, "recharge adds 1/5");
	checkNear(recharge->cooldown(), 1.0f, "recharge spends one TICK");

	// Strict `>`: exactly 1.0 does not roll over.
	rose->setPartial(0.8f);
	recharge->act();
	checkEq(rose->chargeNow(), 0, "exactly 1.0 does not roll (strict >)");
	checkNear(rose->partialNow(), 1.0f, "partial stays at 1.0");

	rose->setPartial(1.0f);
	recharge->act();  // 1.2 -> one charge, 0.2 left
	checkEq(rose->chargeNow(), 1, "above 1.0 rolls over");
	checkNear(rose->partialNow(), 0.2f, "recharge remainder");

	// Full: no partial reset in this branch (Java only resets on the rollover
	// that reaches the cap).
	rose->setCharge(rose->chargeCapNow());
	rose->setPartial(0.5f);
	recharge->act();
	checkNear(rose->partialNow(), 0.5f, "full rose keeps its partial");

	// LockedFloor turns Regeneration off.
	const spd::Ref<buffs_ns::LockedFloor> lock =
		buffs_ns::Buff::affect<buffs_ns::LockedFloor>(env.hero, kLockedFloor);
	lock->removeTime(1000.0f);
	check(!buffs_ns::Regeneration::regenOn(), "LockedFloor regen is off");
	rose->setCharge(0);
	rose->setPartial(0.0f);
	recharge->act();
	checkNear(rose->partialNow(), 0.0f, "no regen gain while locked off");
	lock->detach();
}

void testRoseActionsAndDesc() {
	Fixture env;
	const spd::Ref<TestRose> rose = spd::makeRef<TestRose>();
	env.hero->belongings.misc_ = rose;
	env.hero->pos = env.cell(2, 2);

	// Quest not completed (the provider default): only the base actions.
	spd::ArrayList<spd::String> actions = rose->actions(env.hero.get());
	const int baseActions = actions.size();
	checkEq(baseActions, 3,
	        "equipped/quest-incomplete rose: DROP/THROW/UNEQUIP");

	artifacts::DriedRose::setGhostQuestCompletedProvider(&ghostQuestDone);
	rose->levelKnown = true;
	rose->cursedKnown = true;
	actions = rose->actions(env.hero.get());
	check(actions.contains(spd::String("SUMMON")),
	      "full equipped rose offers SUMMON");
	check(actions.contains(spd::String("OUTFIT")),
	      "identified uncursed rose offers OUTFIT");
	check(!actions.contains(spd::String("DIRECT")),
	      "no ghost id: no DIRECT");

	// A restored ghost id offers DIRECT (the ghost field stays null).
	spd::Bundle ghosty;
	rose->storeInBundle(ghosty);
	ghosty.putInt("ghostID", 7);
	const spd::Ref<TestRose> withGhost = spd::makeRef<TestRose>();
	withGhost->restoreFromBundle(ghosty);
	env.hero->belongings.misc_ = withGhost;
	actions = withGhost->actions(env.hero.get());
	check(actions.contains(spd::String("DIRECT")),
	      "ghost id offers DIRECT");

	env.hero->belongings.misc_ = rose;
	checkStr(rose->defaultAction(), "SUMMON", "default action always SUMMON");

	// desc(): equipped hint / cursed text / strength line.
	rose->level(1);
	checkContains(rose->desc(), "missing some petals", "uncursed desc hint");
	rose->cursed = true;
	checkContains(rose->desc(), "cursed rose", "cursed desc");
	rose->cursed = false;
	checkEq(rose->value(), 0, "plain rose value 0");
}

void testRoseBundle() {
	const spd::Ref<TestRose> rose = spd::makeRef<TestRose>();
	rose->levelKnown = true;
	rose->cursedKnown = true;
	rose->upgrade();  // level 1
	rose->setCharge(60);
	rose->setPartial(0.25f);
	rose->setExp(3);

	spd::Bundle saved;
	rose->storeInBundle(saved);
	const std::vector<std::string> want = {
		"quantity", "level",   "levelKnown", "cursed",
		"cursedKnown", "kept_lost", "exp",   "charge",
		"partialcharge", "talkedto", "firstsummon", "ghostID",
		"petals"};
	checkKeys(saved, want, "rose save keys and order");
	checkEq(saved.getInt("charge"), 60, "rose saved charge");
	checkEq(saved.getInt("exp"), 3, "rose saved exp");
	checkNear(saved.getFloat("partialcharge"), 0.25f,
	          "rose saved partialcharge");
	checkEq(saved.getInt("ghostID"), 0, "rose saved ghostID");
	checkEq(saved.getInt("petals"), 0, "rose saved petals");

	// Bookkeeping flags and counters round-trip.
	saved.putBool("talkedto", true);
	saved.putBool("firstsummon", true);
	saved.putInt("ghostID", 7);
	saved.putInt("petals", 4);
	const spd::Ref<TestRose> restored = spd::makeRef<TestRose>();
	restored->restoreFromBundle(saved);
	checkEq(restored->chargeNow(), 60, "restored charge");
	checkNear(restored->partialNow(), 0.25f, "restored partial");

	// restoreFromBundle assumes a freshly constructed object (Item applies the
	// saved level as upgrades), so the flag bundle gets its own fresh rose.
	const spd::Ref<TestRose> flagged = spd::makeRef<TestRose>();
	flagged->restoreFromBundle(saved);
	spd::Bundle again;
	flagged->storeInBundle(again);
	check(again.getBoolean("talkedto"), "talkedto round-trips");
	check(again.getBoolean("firstsummon"), "firstsummon round-trips");
	checkEq(again.getInt("ghostID"), 7, "ghostID round-trips");
	checkEq(again.getInt("petals"), 4, "petals round-trips");

	// A weapon is stored as a sub-bundle and restored through the registry.
	const spd::Ref<ProbeWeapon> weapon = spd::makeRef<ProbeWeapon>();
	spd::Bundle withWeapon;
	const spd::Ref<TestRose> armed = spd::makeRef<TestRose>();
	armed->storeInBundle(withWeapon);
	withWeapon.putBundlable("weapon", weapon.get());
	armed->restoreFromBundle(withWeapon);
	check(armed->ghostWeapon() != nullptr, "weapon restores");
	checkEq(armed->value(), -1, "a rose holding a weapon is priceless");
	spd::Bundle armedAgain;
	armed->storeInBundle(armedAgain);
	check(armedAgain.contains("weapon"), "restored weapon is saved again");

	// Same for armor.
	const spd::Ref<ProbeArmor> armor = spd::makeRef<ProbeArmor>();
	spd::Bundle withArmor;
	const spd::Ref<TestRose> clothed = spd::makeRef<TestRose>();
	clothed->storeInBundle(withArmor);
	withArmor.putBundlable("armor", armor.get());
	clothed->restoreFromBundle(withArmor);
	check(clothed->ghostArmor() != nullptr, "armor restores");
	checkEq(clothed->value(), -1, "a rose holding armor is priceless");
}

void testPetal() {
	Fixture env;
	const spd::Ref<TestRose> rose = spd::makeRef<TestRose>();
	env.hero->belongings.misc_ = rose;
	env.hero->pos = env.cell(2, 2);

	const spd::Ref<artifacts::DriedRose::Petal> petal =
		spd::makeRef<artifacts::DriedRose::Petal>();
	check(petal->stackable, "petal is stackable");
	check(petal->dropsDownHeap, "petal drops down the heap");
	check(!petal->isUpgradable(), "petal is not upgradable");
	check(petal->isIdentified(), "petal is always identified");
	checkEq(petal->value(), 0, "petal inherits Item's value of 0");

	check(petal->doPickUp(env.hero.get(), env.cell(2, 2)),
	      "petal pickup upgrades the rose");
	checkEq(rose->level(), 1, "petal adds one rose level");

	// At the level cap the petal is discarded but still picked up.
	rose->level(rose->levelCapNow());
	const spd::Ref<artifacts::DriedRose::Petal> petal2 =
		spd::makeRef<artifacts::DriedRose::Petal>();
	check(petal2->doPickUp(env.hero.get(), env.cell(2, 2)),
	      "capped rose still consumes the petal");
	checkEq(rose->level(), 10, "capped rose stays at 10");

	// No rose in the belongings: refused, not picked up.
	env.hero->belongings.misc_ = nullptr;
	const spd::Ref<artifacts::DriedRose::Petal> petal3 =
		spd::makeRef<artifacts::DriedRose::Petal>();
	check(!petal3->doPickUp(env.hero.get(), env.cell(2, 2)),
	      "no rose: petal pickup refused");

	// Petal saves only Item's keys.
	spd::Bundle saved;
	petal->storeInBundle(saved);
	const std::vector<std::string> want = {
		"quantity", "level", "levelKnown", "cursed", "cursedKnown",
		"kept_lost"};
	checkKeys(saved, want, "petal save keys and order");
}

// ---------------------------------------------------------------------------
// SandalsOfNature
// ---------------------------------------------------------------------------

void testSandalsIdentity() {
	artifacts::SandalsOfNature sandals;
	checkStr(spd::String(sandals.javaClassName()), kSandals,
	         "sandals javaClassName");
	check(sandals.isInstanceOf(kSandals), "sandals is itself");
	check(sandals.isInstanceOf(kArtifact), "sandals is Artifact");
	check(sandals.isInstanceOf(kItem), "sandals is Item");
	check(!sandals.isInstanceOf(kBuff), "sandals is not a Buff");

	checkStr(messages::Messages::get(sandals.messageClass(), "name"),
	         "sandals of nature", "Messages: sandals name");
	checkStr(messages::Messages::get(sandals.messageClass(), "name_1"),
	         "shoes of nature", "Messages: sandals name_1");
	checkStr(messages::Messages::get(sandals.messageClass(), "ac_feed"),
	         "FEED", "Messages: ac_feed");
	checkStr(messages::Messages::get(sandals.messageClass(), "ac_root"),
	         "ROOT", "Messages: ac_root");
	checkStr(sandals.textPrompt(), "Select a seed",
	         "Messages: seed selector prompt");

	const spd::Ref<artifacts::SandalsOfNature::Naturalism> naturalism =
		spd::makeRef<artifacts::SandalsOfNature::Naturalism>();
	checkStr(spd::String(naturalism->javaClassName()), kNaturalism,
	         "Naturalism javaClassName");
	check(naturalism->isInstanceOf(kNaturalism), "Naturalism is itself");
	check(naturalism->isInstanceOf(kArtifactBuff),
	      "Naturalism is ArtifactBuff");
	check(naturalism->isInstanceOf(kBuff), "Naturalism is Buff");
}

void testSandalsConstructorAndCharge() {
	const spd::Ref<TestSandals> sandals = spd::makeRef<TestSandals>();
	checkEq(sandals->level(), 0, "sandals level 0");
	checkEq(sandals->chargeNow(), 0, "sandals charge 0");
	checkEq(sandals->chargeCapNow(), 100, "sandals cap 100");
	checkEq(sandals->levelCapNow(), 3, "sandals levelCap 3");
	checkStr(sandals->defaultAction(), "ROOT", "sandals default ROOT");
	checkEq(sandals->seeds.size(), 0, "no seeds at construction");
	check(sandals->curSeedEffect == nullptr, "no seed effect at construction");

	Fixture env;
	sandals->charge(env.hero.get(), 0.4f);  // 0.8
	checkEq(sandals->chargeNow(), 0, "0.8 partial is no charge");
	checkNear(sandals->partialNow(), 0.8f, "partial 0.8");
	sandals->charge(env.hero.get(), 0.2f);  // 1.2 -> one charge
	checkEq(sandals->chargeNow(), 1, "charge rolls over");
	sandals->charge(env.hero.get(), 1000.0f);
	checkEq(sandals->chargeNow(), 100, "charge clamps at the cap");
	checkNear(sandals->partialNow(), 0.0f, "full charge resets partial");

	sandals->cursed = true;
	sandals->setCharge(0);
	sandals->charge(env.hero.get(), 100.0f);
	checkEq(sandals->chargeNow(), 0, "cursed sandals gain nothing");
	sandals->cursed = false;

	const spd::Ref<FakeMagicImmune> immune =
		spd::makeRef<FakeMagicImmune>();
	immune->attachTo(*env.hero);
	sandals->charge(env.hero.get(), 100.0f);
	checkEq(sandals->chargeNow(), 0, "MagicImmune suppresses the gain");
	immune->detach();
}

void testNaturalism() {
	Fixture env;
	const spd::Ref<TestSandals> sandals = spd::makeRef<TestSandals>();
	const spd::Ref<artifacts::SandalsOfNature::Naturalism> naturalism =
		std::static_pointer_cast<artifacts::SandalsOfNature::Naturalism>(
			sandals->passiveBuff());
	check(naturalism->sandals_ == sandals.get(), "Naturalism owner");
	naturalism->attachTo(*env.hero);

	// +0: (3 + 0)/6 = 0.5 per grass.
	sandals->setCharge(0);
	sandals->setPartial(0.0f);
	naturalism->charge();
	checkNear(sandals->partialNow(), 0.5f, "0.5 charge at +0");

	// The second half rolls into one charge (>= 1).
	naturalism->charge();
	checkEq(sandals->chargeNow(), 1, "two halves roll into a charge");
	checkNear(sandals->partialNow(), 0.0f, "no remainder");

	// +3: (3 + 6)/6 = 1.5 per grass.
	sandals->level(3);
	sandals->setCharge(0);
	sandals->setPartial(0.0f);
	naturalism->charge();
	checkEq(sandals->chargeNow(), 1, "1.5 gives one charge");
	checkNear(sandals->partialNow(), 0.5f, "and 0.5 remainder");

	// Clamped to the cap.
	sandals->setCharge(99);
	sandals->setPartial(0.9f);
	naturalism->charge();  // 2.4 -> 2 charges, clamped to 100
	checkEq(sandals->chargeNow(), 100, "charge clamps to cap");
}

void testSandalsSeedLogic() {
	Fixture env;
	const spd::Ref<TestSandals> sandals = spd::makeRef<TestSandals>();
	env.hero->belongings.misc_ = sandals;

	const spd::Ref<plants::Firebloom::Seed> firebloom =
		spd::makeRef<plants::Firebloom::Seed>();
	check(sandals->canUseSeed(*firebloom), "a fresh seed is usable");
	check(!sandals->canUseSeed(*spd::makeRef<items_ns::Item>()),
	      "a plain item is not usable");

	sandals->seeds.add(spd::findClass(firebloom->javaClassName()));
	check(!sandals->canUseSeed(*firebloom), "an absorbed seed class is not");

	const spd::Class* const firebloomClass =
		spd::findClass(firebloom->javaClassName());
	sandals->curSeedEffect = firebloomClass;
	sandals->seeds.clear();
	check(sandals->canUseSeed(*firebloom),
	      "at low level the current effect can still be fed");
	sandals->level(3);
	check(!sandals->canUseSeed(*firebloom),
	      "at +3 the current effect class is refused");

	// actions(): FEED while equipped, ROOT only with a charged current seed.
	sandals->level(0);
	sandals->curSeedEffect = nullptr;
	sandals->setCharge(0);
	spd::ArrayList<spd::String> actions = sandals->actions(env.hero.get());
	check(actions.contains(spd::String("FEED")), "FEED is offered");
	check(!actions.contains(spd::String("ROOT")), "no ROOT without a seed");

	sandals->curSeedEffect = firebloomClass;
	sandals->setCharge(19);
	actions = sandals->actions(env.hero.get());
	check(!actions.contains(spd::String("ROOT")),
	      "no ROOT below the 20 charge requirement");
	sandals->setCharge(20);
	actions = sandals->actions(env.hero.get());
	check(actions.contains(spd::String("ROOT")),
	      "ROOT at the seed's charge requirement");

	// desc(): the seed ability line.
	const spd::String text = sandals->desc();
	checkContains(text, "Firebloom", "desc names the seed effect");
	checkContains(text, "20", "desc shows the charge requirement");

	// Feeding a seed sets the effect and grows the seed list.
	sandals->setCharge(0);
	sandals->curSeedEffect = nullptr;
	sandals->seeds.clear();
	const spd::Ref<ProbeSeed> probe = spd::makeRef<ProbeSeed>();
	probe->quantity(2);
	sandals->onSelectSeed(probe.get());
	check(sandals->curSeedEffect == spd::findClass(kProbeSeed),
	      "feeding sets the current effect");
	checkEq(sandals->seeds.size(), 1, "feeding records the seed class");
	checkEq(probe->quantity(), 1, "a stacked seed loses one item");

	// Three feeds at +0 upgrade the sandals and clear the list.
	for (int i = 0; i < 2; i++) {
		const spd::Ref<ProbeSeed> more = spd::makeRef<ProbeSeed>();
		more->quantity(2);
		sandals->onSelectSeed(more.get());
	}
	checkEq(sandals->level(), 1, "three seeds upgrade the sandals");
	checkEq(sandals->seeds.size(), 0, "the seed list clears on upgrade");
}

void testSandalsReset() {
	const spd::Ref<TestSandals> sandals = spd::makeRef<TestSandals>();
	sandals->level(2);
	sandals->curSeedEffect = spd::findClass(kProbeSeed);
	sandals->keptThoughLostInvent = true;
	sandals->resetForTrinity(5);
	check(!sandals->keptThoughLostInvent, "trinity reset clears kept");
	check(sandals->curSeedEffect == nullptr, "trinity reset clears the seed");
	checkEq(sandals->level(), 2, "trinity reset keeps the level");
}

void testSandalsBundle() {
	const spd::Ref<TestSandals> sandals = spd::makeRef<TestSandals>();
	sandals->levelKnown = true;
	sandals->cursedKnown = true;
	sandals->upgrade();  // level 1
	sandals->setCharge(42);
	sandals->setPartial(0.5f);
	sandals->curSeedEffect = spd::findClass(kProbeSeed);
	sandals->seeds.add(spd::findClass(kProbeSeed));
	sandals->seeds.add(spd::findClass(kFirebloomSeed));

	spd::Bundle saved;
	sandals->storeInBundle(saved);
	const std::vector<std::string> want = {
		"quantity", "level",   "levelKnown", "cursed",
		"cursedKnown", "kept_lost", "exp",   "charge",
		"partialcharge", "seeds", "cur_seed_effect"};
	checkKeys(saved, want, "sandals save keys and order");

	const spd::Ref<TestSandals> restored = spd::makeRef<TestSandals>();
	restored->restoreFromBundle(saved);
	checkEq(restored->seeds.size(), 2, "two seeds restore");
	check(restored->seeds.get(0) == spd::findClass(kProbeSeed),
	      "seed order kept (probe first)");
	check(restored->seeds.get(1) == spd::findClass(kFirebloomSeed),
	      "seed order kept (firebloom second)");
	check(restored->curSeedEffect == spd::findClass(kProbeSeed),
	      "current seed effect restores");
	checkEq(restored->chargeNow(), 42, "sandals charge restores");
	checkNear(restored->partialNow(), 0.5f, "sandals partial restores");

	// Empty lists: "seeds" is still written, a null effect is not.
	const spd::Ref<TestSandals> empty = spd::makeRef<TestSandals>();
	spd::Bundle emptyBundle;
	empty->storeInBundle(emptyBundle);
	check(emptyBundle.contains("seeds"), "empty seed array is saved");
	check(!emptyBundle.contains("cur_seed_effect"),
	      "null seed effect is not saved");
}

// ---------------------------------------------------------------------------
// SkeletonKey
// ---------------------------------------------------------------------------

void testKeyIdentity() {
	artifacts::SkeletonKey key;
	checkStr(spd::String(key.javaClassName()), kSkeletonKey,
	         "key javaClassName");
	check(key.isInstanceOf(kSkeletonKey), "key is itself");
	check(key.isInstanceOf(kArtifact), "key is Artifact");
	check(key.isInstanceOf(kItem), "key is Item");
	check(!key.isInstanceOf(kBuff), "key is not a Buff");

	checkStr(messages::Messages::get(key.messageClass(), "name"),
	         "skeleton key", "Messages: key name");
	checkStr(messages::Messages::get(key.messageClass(), "ac_insert"),
	         "INSERT", "Messages: ac_insert");
	checkStr(key.prompt(), "Choose a target", "Messages: target prompt");

	const spd::Ref<artifacts::SkeletonKey::keyRecharge> recharge =
		spd::makeRef<artifacts::SkeletonKey::keyRecharge>();
	checkStr(spd::String(recharge->javaClassName()), kKeyRecharge,
	         "keyRecharge javaClassName");
	check(recharge->isInstanceOf(kKeyRecharge), "keyRecharge is itself");
	check(recharge->isInstanceOf(kArtifactBuff),
	      "keyRecharge is ArtifactBuff");
	check(recharge->isInstanceOf(kBuff), "keyRecharge is Buff");

	const spd::Ref<artifacts::SkeletonKey::KeyWall> wall =
		spd::makeRef<artifacts::SkeletonKey::KeyWall>();
	checkStr(spd::String(wall->javaClassName()), kKeyWall,
	         "KeyWall javaClassName");
	check(wall->isInstanceOf(kKeyWall), "KeyWall is itself");
	check(wall->isInstanceOf(kBlob), "KeyWall is Blob");
	check(wall->alwaysVisible, "KeyWall is always visible");
	checkStr(wall->tileDesc(),
	         "A temporary magical wall has been placed here by the skeleton "
	         "key.",
	         "Messages: key wall desc");

	const spd::Ref<artifacts::SkeletonKey::KeyReplacementTracker> tracker =
		spd::makeRef<artifacts::SkeletonKey::KeyReplacementTracker>();
	checkStr(spd::String(tracker->javaClassName()), kKeyTracker,
	         "tracker javaClassName");
	check(tracker->isInstanceOf(kKeyTracker), "tracker is itself");
	check(tracker->isInstanceOf(kBuff), "tracker is Buff");
	check(tracker->revivePersists, "tracker survives revival");
	checkEq(tracker->ironKeysNeeded.size(), 26, "26 iron slots");
	checkEq(tracker->ironKeysNeeded[0], -1, "iron slots start unknown");
}

void testKeyConstructorAndCharge() {
	const spd::Ref<TestKey> key = spd::makeRef<TestKey>();
	checkEq(key->level(), 0, "key level 0");
	checkEq(key->chargeNow(), 3, "key charge 3 + level/2");
	checkEq(key->chargeCapNow(), 3, "key cap 3 + level/2");
	checkEq(key->levelCapNow(), 10, "key levelCap 10");
	checkStr(key->defaultAction(), "INSERT", "key default action INSERT");

	// upgrade(): the cap is computed from the PRE-upgrade level.
	key->upgrade();
	checkEq(key->level(), 1, "key upgrade level");
	checkEq(key->chargeCapNow(), 3, "level 0 -> (0+1)/2 = 0, cap 3");
	key->upgrade();
	checkEq(key->chargeCapNow(), 4, "level 1 -> (1+1)/2 = 1, cap 4");

	Fixture env;
	key->setCharge(0);
	key->setPartial(0.0f);
	key->charge(env.hero.get(), 10.0f);  // 0.133*10 = 1.33
	checkEq(key->chargeNow(), 1, "charge rolls over");
	checkNear(key->partialNow(), 0.33f, "charge remainder");

	key->setCharge(key->chargeCapNow());
	key->setPartial(0.5f);
	key->charge(env.hero.get(), 100.0f);
	checkNear(key->partialNow(), 0.5f, "full key keeps its partial");

	key->setCharge(0);
	key->cursed = true;
	key->charge(env.hero.get(), 100.0f);
	checkEq(key->chargeNow(), 0, "cursed key gains nothing");
	key->cursed = false;
}

void testKeyRecharge() {
	Fixture env;
	const spd::Ref<TestKey> key = spd::makeRef<TestKey>();
	const spd::Ref<artifacts::SkeletonKey::keyRecharge> recharge =
		std::static_pointer_cast<artifacts::SkeletonKey::keyRecharge>(
			key->passiveBuff());
	check(recharge->key_ == key.get(), "recharge owner");
	recharge->attachTo(*env.hero);

	// charge 0 / cap 3: partial += 1/(120 - 3*7.5) = 1/97.5.
	key->setCharge(0);
	key->setPartial(0.0f);
	check(recharge->act(), "recharge act returns true");
	checkNear(key->partialNow(), 1.0f / 97.5f, "recharge adds 1/97.5");
	checkNear(recharge->cooldown(), 1.0f, "recharge spends one TICK");

	key->setPartial(0.99f);
	recharge->act();
	checkEq(key->chargeNow(), 1, "recharge rolls over");

	// Full: no partial reset (Java has no else here).
	key->setCharge(key->chargeCapNow());
	key->setPartial(0.5f);
	recharge->act();
	checkNear(key->partialNow(), 0.5f,
	          "full key keeps its partial (Java has no reset)");

	// LockedFloor off: the regen gate suppresses the gain.
	const spd::Ref<buffs_ns::LockedFloor> lock =
		buffs_ns::Buff::affect<buffs_ns::LockedFloor>(env.hero, kLockedFloor);
	lock->removeTime(1000.0f);
	key->setCharge(0);
	key->setPartial(0.0f);
	recharge->act();
	checkNear(key->partialNow(), 0.0f, "no regen gain while locked off");
	lock->detach();
}

void testKeyGainExp() {
	const spd::Ref<TestKey> key = spd::makeRef<TestKey>();
	key->setExp(0);
	key->gainExp(4);
	checkEq(key->expNow(), 4, "4 exp stays below the threshold");
	checkEq(key->level(), 0, "no level yet");

	key->gainExp(1);  // exp 5 > 4+0 -> upgrade, exp 1
	checkEq(key->level(), 1, "exp above 4+level upgrades");
	checkEq(key->expNow(), 1, "exp remainder after the level");

	key->level(10);  // levelCap
	key->setExp(0);
	key->gainExp(100);
	checkEq(key->expNow(), 0, "at the cap exp is not gained");
}

void testKeyTargetHeroDoor() {
	Fixture env;
	const spd::Ref<TestKey> key = spd::makeRef<TestKey>();
	env.hero->belongings.misc_ = key;
	env.hero->pos = env.cell(2, 2);
	env.level->visited.assign(env.level->length(), 1);
	key->setCharge(3);

	levels::Level::set(env.cell(2, 3), levels::Terrain::HERO_LKD_DR);

	key->execute(env.hero.get(),
	             spd::String(artifacts::SkeletonKey::AC_INSERT));
	key->onSelectTarget(env.cell(2, 3));

	checkEq(env.level->map[static_cast<size_t>(env.cell(2, 3))],
	        levels::Terrain::DOOR, "hero-locked door opens for free");
	checkEq(key->chargeNow(), 3, "no charge for a hero-locked door");
	key->setCurrent(nullptr);
}

void testKeyTargetDoor() {
	Fixture env;
	const spd::Ref<TestKey> key = spd::makeRef<TestKey>();
	env.hero->belongings.misc_ = key;
	env.hero->pos = env.cell(2, 2);
	env.level->visited.assign(env.level->length(), 1);
	key->setCharge(3);

	levels::Level::set(env.cell(2, 3), levels::Terrain::DOOR);

	key->execute(env.hero.get(),
	             spd::String(artifacts::SkeletonKey::AC_INSERT));
	key->onSelectTarget(env.cell(2, 3));

	checkEq(env.level->map[static_cast<size_t>(env.cell(2, 3))],
	        levels::Terrain::HERO_LKD_DR, "a door is locked by the key");
	checkEq(key->chargeNow(), 1, "locking a door spends two charges");
	checkEq(key->expNow(), 2, "locking a door grants two exp");

	// Below two charges nothing happens.
	levels::Level::set(env.cell(2, 3), levels::Terrain::DOOR);
	key->setCharge(1);
	key->onSelectTarget(env.cell(2, 3));
	checkEq(env.level->map[static_cast<size_t>(env.cell(2, 3))],
	        levels::Terrain::DOOR, "not enough charge leaves the door");
	key->setCurrent(nullptr);
}

void testKeyTargetWall() {
	Fixture env;
	spdn::Dungeon::setObserveHookForTest(&countObserve);
	g_observed = 0;

	const spd::Ref<TestKey> key = spd::makeRef<TestKey>();
	env.hero->belongings.misc_ = key;
	env.hero->pos = env.cell(2, 2);
	env.level->visited.assign(env.level->length(), 1);
	key->setCharge(3);

	// A live KeyWall in the level: Blob.seed reuses it instead of the
	// registry (whose checked-in entry is still a stub).
	const spd::Ref<artifacts::SkeletonKey::KeyWall> wall =
		spd::makeRef<artifacts::SkeletonKey::KeyWall>();
	env.level->blobs.put(spd::findClass(kKeyWall), wall);
	wall->seed(*env.level, env.cell(7, 7), 10);
	checkEq(wall->volume, 10, "wall seeded");

	key->execute(env.hero.get(),
	             spd::String(artifacts::SkeletonKey::AC_INSERT));
	key->onSelectTarget(env.cell(2, 4));

	checkEq(g_observed, 1, "placing a wall observes once");
	checkEq(key->chargeNow(), 1, "placing a wall spends two charges");
	checkEq(wall->volume, 40, "three wall cells seeded (10 each)");
	checkEq(wall->cur[static_cast<size_t>(env.cell(2, 3))], 10,
	        "the closest cell gets a wall");
	check(env.level->solid[static_cast<size_t>(env.cell(2, 3))] != 0,
	      "the wall marks its cell solid");

	// The visited/mapped gate.
	env.level->visited.assign(env.level->length(), 0);
	env.level->mapped.assign(env.level->length(), 0);
	const int volumeBefore = wall->volume;
	key->setCharge(3);
	key->onSelectTarget(env.cell(2, 4));
	checkEq(wall->volume, volumeBefore, "unseen target places nothing");

	// The self-target rejection.
	env.level->visited.assign(env.level->length(), 1);
	key->onSelectTarget(env.hero->pos);
	checkEq(wall->volume, volumeBefore, "self target places nothing");

	key->setCurrent(nullptr);
}

void testKeyWallLifecycle() {
	Fixture env;
	spdn::Dungeon::setObserveHookForTest(&countObserve);
	g_observed = 0;

	const spd::Ref<artifacts::SkeletonKey::KeyWall> wall =
		spd::makeRef<artifacts::SkeletonKey::KeyWall>();
	env.level->blobs.put(spd::findClass(kKeyWall), wall);
	const int cell = env.cell(3, 3);
	wall->seed(*env.level, cell, 10);
	checkEq(wall->cur[static_cast<size_t>(cell)], 10, "seed sets cur");
	checkEq(wall->volume, 10, "seed sets volume");
	check(env.level->solid[static_cast<size_t>(cell)] != 0,
	      "seed marks the cell solid");
	check(env.level->passable[static_cast<size_t>(cell)] == 0,
	      "seed marks the cell impassable");

	// Ten turns decay 10 -> 0; the last one ends the cell and observes.
	for (int i = 0; i < 10; i++) {
		wall->act();
	}
	checkEq(wall->cur[static_cast<size_t>(cell)], 0, "wall decays away");
	checkEq(wall->volume, 0, "wall volume is zero");
	checkEq(g_observed, 1, "the last decay observes once");
	check(env.level->solid[static_cast<size_t>(cell)] == 0,
	      "the expired wall clears solid");

	// clear() drops the cell and refreshes the flags.
	wall->seed(*env.level, cell, 5);
	checkEq(wall->volume, 5, "re-seeded");
	wall->clear(cell);
	checkEq(wall->volume, 0, "clear empties the cell");
	check(env.level->solid[static_cast<size_t>(cell)] == 0,
	      "clear refreshes solid");

	// fullyClear() rebuilds the flag maps.
	wall->seed(*env.level, cell, 5);
	wall->fullyClear();
	checkEq(wall->volume, 0, "fullyClear empties the blob");
	check(env.level->solid[static_cast<size_t>(cell)] == 0,
	      "fullyClear rebuilds the flag maps");

	// Save round trip: Actor keys, then Blob's start/length/cur.
	wall->seed(*env.level, cell, 7);
	spd::Bundle saved;
	wall->storeInBundle(saved);
	const std::vector<std::string> want = {"time", "id", "start", "length",
	                                      "cur"};
	checkKeys(saved, want, "key wall save keys and order");
	const spd::Ref<artifacts::SkeletonKey::KeyWall> restored =
		spd::makeRef<artifacts::SkeletonKey::KeyWall>();
	restored->restoreFromBundle(saved);
	checkEq(restored->volume, 7, "key wall volume restores");
	checkEq(restored->cur[static_cast<size_t>(cell)], 7,
	        "key wall cur restores");
}

void testKeyTracker() {
	Fixture env;
	spdn::Dungeon::depth = 2;

	const int chestCell = env.cell(2, 2);
	const spd::Ref<items_ns::Heap> lockedChest =
		spd::makeRef<items_ns::Heap>();
	lockedChest->type = items_ns::Heap::Type::LOCKED_CHEST;
	env.level->heaps.put(chestCell, lockedChest);

	const int crystalChestCell = env.cell(3, 3);
	const spd::Ref<items_ns::Heap> crystalChest =
		spd::makeRef<items_ns::Heap>();
	crystalChest->type = items_ns::Heap::Type::CRYSTAL_CHEST;
	env.level->heaps.put(crystalChestCell, crystalChest);

	levels::Level::set(env.cell(4, 4), levels::Terrain::LOCKED_DOOR);
	levels::Level::set(env.cell(5, 5), levels::Terrain::CRYSTAL_DOOR);

	const spd::Ref<artifacts::SkeletonKey::KeyReplacementTracker> tracker =
		spd::makeRef<artifacts::SkeletonKey::KeyReplacementTracker>();
	tracker->setupKeysForDepth();

	checkEq(tracker->ironKeysNeeded[2], 1, "one iron key needed");
	checkEq(tracker->goldenKeysNeeded[2], 1, "one golden key needed");
	checkEq(tracker->crystalKeysNeeded[2], 2, "two crystal keys needed");
	checkEq(tracker->ironKeysNeeded[1], -1, "other depths stay unknown");

	tracker->clearDepth();
	checkEq(tracker->ironKeysNeeded[2], -1, "clearDepth resets iron");
	checkEq(tracker->goldenKeysNeeded[2], -1, "clearDepth resets golden");
	checkEq(tracker->crystalKeysNeeded[2], -1, "clearDepth resets crystal");

	// Save round trip with Java's exact keys.
	tracker->setupKeysForDepth();
	spd::Bundle saved;
	tracker->storeInBundle(saved);
	const std::vector<std::string> want = {
		"time", "id", "iron_needed", "golden_needed", "crystal_needed"};
	checkKeys(saved, want, "tracker save keys and order");
	const spd::Ref<artifacts::SkeletonKey::KeyReplacementTracker> restored =
		spd::makeRef<artifacts::SkeletonKey::KeyReplacementTracker>();
	restored->restoreFromBundle(saved);
	checkEq(restored->ironKeysNeeded.size(), 26, "restored iron array size");
	checkEq(restored->ironKeysNeeded[2], 1, "restored iron count");
	checkEq(restored->goldenKeysNeeded[2], 1, "restored golden count");
	checkEq(restored->crystalKeysNeeded[2], 2, "restored crystal count");
}

void testKeyBundle() {
	const spd::Ref<TestKey> key = spd::makeRef<TestKey>();
	key->levelKnown = true;
	key->cursedKnown = true;
	key->upgrade();  // level 1
	key->setCharge(2);
	key->setPartial(0.5f);
	key->setExp(4);

	spd::Bundle saved;
	key->storeInBundle(saved);
	const std::vector<std::string> want = {
		"quantity", "level",   "levelKnown", "cursed",
		"cursedKnown", "kept_lost", "exp",   "charge",
		"partialcharge"};
	checkKeys(saved, want, "skeleton key save keys and order");

	const spd::Ref<TestKey> restored = spd::makeRef<TestKey>();
	restored->restoreFromBundle(saved);
	checkEq(restored->level(), 1, "key level restores");
	checkEq(restored->chargeNow(), 2, "key charge restores");
	checkNear(restored->partialNow(), 0.5f, "key partial restores");
	checkEq(restored->expNow(), 4, "key exp restores");
}

}  // namespace

int main() {
	testRoseIdentity();
	testRoseConstructorAndLevel();
	testRoseCharge();
	testRoseRecharge();
	testRoseActionsAndDesc();
	testRoseBundle();
	testPetal();

	testSandalsIdentity();
	testSandalsConstructorAndCharge();
	testNaturalism();
	testSandalsSeedLogic();
	testSandalsReset();
	testSandalsBundle();

	testKeyIdentity();
	testKeyConstructorAndCharge();
	testKeyRecharge();
	testKeyGainExp();
	testKeyTargetHeroDoor();
	testKeyTargetDoor();
	testKeyTargetWall();
	testKeyWallLifecycle();
	testKeyTracker();
	testKeyBundle();

	if (g_failures == 0) {
		std::printf("test_artifacts_c: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_artifacts_c: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
