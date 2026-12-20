// Unit tests for the Wave 30A artifacts TalismanOfForesight,
// TimekeepersHourglass and UnstableSpellbook plus their nested buffs
// (src/game/.../items/artifacts/{TalismanOfForesight,TimekeepersHourglass,
// UnstableSpellbook}.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity: the JVM binary names, the isInstanceOf chains artifact ->
//     Artifact -> KindofMisc -> EquipableItem -> Item and *Buff ->
//     ArtifactBuff/FlavourBuff -> Buff, and the Messages chains with real text.
//  2. TalismanOfForesight: the initializer (levelCap 10, chargeCap 100, SCRY),
//     charge()'s 2x rollover and cap, Foresight::act()'s charge curve (and the
//     LockedFloor regen gate), Foresight::charge(int), checkAwareness()'s
//     searchable-secret scan and warn icon, the scry cone (charge spend,
//     mapped cells, CharAwareness/HeapAwareness/CharDetectTracker appends),
//     and the outer "warn" bundle key.
//  3. TimekeepersHourglass: the initializer (levelCap 5, charge = cap = 5,
//     ACTIVATE), upgrade()'s cap/sand-bag growth, charge(), hourglassRecharge's
//     curve, timeStasis (attach counters, hunger, charge, detach) and
//     timeFreeze (processTime float math, press dedup, Bundle, detach), plus
//     sandBag's upgrade path and the outer "sandbags"/"buff" save keys.
//  4. UnstableSpellbook: the initializer (charge = cap = 2), setupScrolls()
//     (the SCROLL deck minus Upgrade's zero weight and Transmutation), charge(),
//     upgrade()'s cap/trim math, bookRecharge's curve, ExploitHandler's act
//     (forced read) and "scroll" Bundle key, the selector decisions, desc() and
//     the "scrolls" Bundle round trip.
//
// The three artifacts still have generated unportedClass() stubs in
// src/compat/bundle_class_registry.generated.cpp (regenerated on integration),
// so every save round trip here is a DIRECT storeInBundle/restoreFromBundle,
// never parent.get() or newInstance() for our own classes.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TalismanOfForesight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TimekeepersHourglass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/UnstableSpellbook.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/ScrollHolder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfLullaby.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMirrorImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRetribution.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTerror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTransmutation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs_ns = actors::buffs;
namespace hero_ns = actors::hero;
namespace mobs_ns = actors::mobs;
namespace items_ns = spdn::items;
namespace artifacts = items_ns::artifacts;
namespace scrolls_ns = items_ns::scrolls;
namespace levels_ns = spdn::levels;
namespace traps_ns = levels_ns::traps;
namespace plants_ns = spdn::plants;
namespace messages = spdn::messages;
namespace ui_ns = spdn::ui;
namespace random_ns = spd::game::com::watabou::utils;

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
const char* const kFlavourBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";

const char* const kTalisman =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight";
const char* const kForesight =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$Foresight";
const char* const kCharDetectTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$CharDetectTracker";
const char* const kCharAwareness =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$CharAwareness";
const char* const kHeapAwareness =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$HeapAwareness";

const char* const kHourglass =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass";
const char* const kHourglassRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$hourglassRecharge";
const char* const kTimeStasis =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeStasis";
const char* const kTimeFreeze =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeFreeze";
const char* const kSandBag =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$sandBag";

const char* const kSpellbook =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook";
const char* const kExploitHandler =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook$ExploitHandler";
const char* const kBookRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook$bookRecharge";

const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";
const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
const char* const kProbeScroll = "com.testartifactsd.ProbeScroll";

int g_failures = 0;
int g_checks = 0;
int g_observed = 0;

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

void checkContains(const spd::String& got, const char* part,
                   const char* what) {
	++g_checks;
	if (!got.contains(part)) {
		std::fprintf(stderr, "FAIL: %s (\"%s\" not in \"%s\")\n", what, part,
		             got.c_str());
		++g_failures;
	}
}

void countObserve() { ++g_observed; }

// The smallest concrete Level (Level is abstract in Java too).
class TestLevel : public levels_ns::Level {
public:
	const char* javaClassName() const override {
		return "com.testartifactsd.TestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A mob with a controllable identity; nothing else is needed.
class ProbeMob : public mobs_ns::Mob {
public:
	const char* javaClassName() const override {
		return "com.testartifactsd.ProbeMob";
	}
};

// A scroll whose read is observable and whose effect is a no-op.
class ProbeScroll : public scrolls_ns::Scroll {
public:
	int reads = 0;
	const char* javaClassName() const override { return kProbeScroll; }
	void doRead() override { ++reads; }
};

// A trap whose activation is observable.
class ProbeTrap : public traps_ns::Trap {
public:
	int activations = 0;
	const char* javaClassName() const override {
		return "com.testartifactsd.ProbeTrap";
	}
	void activate() override { ++activations; }
};

// A plant whose identity is concrete; Plant itself is abstract in the port.
class ProbePlant : public plants_ns::Plant {
public:
	const char* javaClassName() const override {
		return "com.testartifactsd.ProbePlant";
	}

	// Plant.activate() is Java-abstract. This probe is only ever uprooted by
	// timeFreeze::disarmPresses(), never activated, so the body is empty.
	void activate(actors::Char* ch) override { (void)ch; }
};

// A stand-in for MagicImmune: buff(name) is an exact javaClassName match.
class FakeMagicImmune : public buffs_ns::Buff {
public:
	const char* javaClassName() const override { return kMagicImmune; }
};

actors::Char* heroProvider() { return spdn::Dungeon::hero.get(); }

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
		g_observed = 0;

		level = spd::makeRef<TestLevel>();
		level->setSize(size, size);
		const size_t len = static_cast<size_t>(size * size);
		level->map.assign(len, levels_ns::Terrain::EMPTY);
		level->buildFlagMaps();
		level->heroFOV.assign(len, 0);
		level->visited.assign(len, 0);
		level->mapped.assign(len, 0);
		level->discoverable.assign(len, 1);
		spdn::Dungeon::level = level;
		spdn::Dungeon::depth = 1;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::gold = 0;
		spdn::Dungeon::setObserveHookForTest(&countObserve);

		hero = spd::makeRef<hero_ns::Hero>();
		hero->pos = cell(4, 4);
		hero->fieldOfView.assign(len, 0);
		if (installHero) {
			spdn::Dungeon::hero = hero;
			spdn::Dungeon::setHeroCharProvider(&heroProvider);
		}
	}

	~Fixture() {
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

int mappedCount(const TestLevel& level) {
	int n = 0;
	for (const uint8_t m : level.mapped) {
		if (m != 0) ++n;
	}
	return n;
}

void clearMapped(TestLevel& level) {
	std::fill(level.mapped.begin(), level.mapped.end(), 0);
}

// ---------------------------------------------------------------------------
// Accessor subclasses: only the protected Artifact state, for assertions.
// ---------------------------------------------------------------------------

class TestTalisman : public artifacts::TalismanOfForesight {
public:
	int chargeNow() const { return charge_; }
	void setCharge(int v) { charge_ = v; }
	int chargeCapNow() const { return chargeCap; }
	float partialNow() const { return partialCharge; }
	void setPartial(float v) { partialCharge = v; }
	int expNow() const { return exp; }
	int levelCapNow() const { return levelCap; }
};

class TestHourglass : public artifacts::TimekeepersHourglass {
public:
	int chargeNow() const { return charge_; }
	void setCharge(int v) { charge_ = v; }
	int chargeCapNow() const { return chargeCap; }
	float partialNow() const { return partialCharge; }
	void setPartial(float v) { partialCharge = v; }
	int expNow() const { return exp; }
	int levelCapNow() const { return levelCap; }
	spd::Ref<artifacts::Artifact::ArtifactBuff> activeNow() const {
		return activeBuff_;
	}
	void setActive(
		const spd::Ref<artifacts::Artifact::ArtifactBuff>& buff) {
		activeBuff_ = buff;
	}
};

class TestSpellbook : public artifacts::UnstableSpellbook {
public:
	int chargeNow() const { return charge_; }
	void setCharge(int v) { charge_ = v; }
	int chargeCapNow() const { return chargeCap; }
	float partialNow() const { return partialCharge; }
	void setPartial(float v) { partialCharge = v; }
	int expNow() const { return exp; }
	void setExp(int v) { exp = v; }
	int levelCapNow() const { return levelCap; }
};

// The stored scroll list is private; the Bundle pair is its public seam.
std::vector<std::string> scrollNames(const artifacts::UnstableSpellbook& book) {
	spd::Bundle bundle;
	book.storeInBundle(bundle);
	std::vector<std::string> names;
	for (spd::Class* const cls : bundle.getClassArray("scrolls")) {
		names.push_back(cls != nullptr ? cls->name : "<null>");
	}
	return names;
}

// Forces the whole scroll family into the test link so setupScrolls() can
// resolve every SCROLL category class through the registry.
void linkScrollFamily() {
	const spd::Ref<scrolls_ns::Scroll> family[] = {
		spd::makeRef<scrolls_ns::ScrollOfUpgrade>(),
		spd::makeRef<scrolls_ns::ScrollOfIdentify>(),
		spd::makeRef<scrolls_ns::ScrollOfRemoveCurse>(),
		spd::makeRef<scrolls_ns::ScrollOfMirrorImage>(),
		spd::makeRef<scrolls_ns::ScrollOfRecharging>(),
		spd::makeRef<scrolls_ns::ScrollOfTeleportation>(),
		spd::makeRef<scrolls_ns::ScrollOfLullaby>(),
		spd::makeRef<scrolls_ns::ScrollOfMagicMapping>(),
		spd::makeRef<scrolls_ns::ScrollOfRage>(),
		spd::makeRef<scrolls_ns::ScrollOfRetribution>(),
		spd::makeRef<scrolls_ns::ScrollOfTerror>(),
		spd::makeRef<scrolls_ns::ScrollOfTransmutation>(),
	};
	(void)family;
}

void seedRandom() {
	random_ns::Random::resetGenerators();
	random_ns::Random::pushGenerator(static_cast<int64_t>(0x5EED));
}

void resetRandom() { random_ns::Random::resetGenerators(); }

// ---------------------------------------------------------------------------
// TalismanOfForesight
// ---------------------------------------------------------------------------

void testTalismanIdentity() {
	artifacts::TalismanOfForesight talisman;
	checkStr(spd::String(talisman.javaClassName()), kTalisman,
	         "talisman javaClassName");
	check(talisman.isInstanceOf(kTalisman), "talisman is itself");
	check(talisman.isInstanceOf(kArtifact), "talisman is Artifact");
	check(talisman.isInstanceOf(kKindofMisc), "talisman is KindofMisc");
	check(talisman.isInstanceOf(kEquipable), "talisman is EquipableItem");
	check(talisman.isInstanceOf(kItem), "talisman is Item");
	check(!talisman.isInstanceOf(kBuff), "talisman is not a Buff");

	checkStr(messages::Messages::get(talisman.messageClass(), "name"),
	         "talisman of foresight", "Messages: talisman name");
	checkStr(messages::Messages::get(talisman.messageClass(), "ac_scry"),
	         "SCRY", "Messages: ac_scry");

	const spd::Ref<artifacts::TalismanOfForesight::Foresight> foresight =
		spd::makeRef<artifacts::TalismanOfForesight::Foresight>();
	checkStr(spd::String(foresight->javaClassName()), kForesight,
	         "Foresight javaClassName");
	check(foresight->isInstanceOf(kForesight), "Foresight is itself");
	check(foresight->isInstanceOf(kArtifactBuff),
	      "Foresight is ArtifactBuff");
	check(foresight->isInstanceOf(kBuff), "Foresight is Buff");
	checkStr(messages::Messages::get(foresight->messageClass(), "uneasy"),
	         "You feel uneasy.", "Messages: Foresight uneasy");

	const spd::Ref<artifacts::TalismanOfForesight::CharDetectTracker> tracker =
		spd::makeRef<artifacts::TalismanOfForesight::CharDetectTracker>();
	checkStr(spd::String(tracker->javaClassName()), kCharDetectTracker,
	         "CharDetectTracker javaClassName");
	check(tracker->isInstanceOf(kCharDetectTracker),
	      "CharDetectTracker is itself");
	check(tracker->isInstanceOf(kBuff), "CharDetectTracker is Buff");

	const spd::Ref<artifacts::TalismanOfForesight::CharAwareness> awareness =
		spd::makeRef<artifacts::TalismanOfForesight::CharAwareness>();
	checkStr(spd::String(awareness->javaClassName()), kCharAwareness,
	         "CharAwareness javaClassName");
	check(awareness->isInstanceOf(kCharAwareness), "CharAwareness is itself");
	check(awareness->isInstanceOf(kFlavourBuff),
	      "CharAwareness is FlavourBuff");
	check(awareness->isInstanceOf(kBuff), "CharAwareness is Buff");

	const spd::Ref<artifacts::TalismanOfForesight::HeapAwareness> heap =
		spd::makeRef<artifacts::TalismanOfForesight::HeapAwareness>();
	checkStr(spd::String(heap->javaClassName()), kHeapAwareness,
	         "HeapAwareness javaClassName");
	check(heap->isInstanceOf(kHeapAwareness), "HeapAwareness is itself");
	check(heap->isInstanceOf(kFlavourBuff), "HeapAwareness is FlavourBuff");
	check(heap->isInstanceOf(kBuff), "HeapAwareness is Buff");
}

void testTalismanInitializer() {
	const spd::Ref<TestTalisman> talisman = spd::makeRef<TestTalisman>();
	checkEq(talisman->level(), 0, "talisman level 0");
	checkEq(talisman->chargeNow(), 0, "talisman charge 0");
	checkEq(talisman->chargeCapNow(), 100, "talisman chargeCap 100");
	checkNear(talisman->partialNow(), 0.0f, "talisman partial 0");
	checkEq(talisman->expNow(), 0, "talisman exp 0");
	checkEq(talisman->levelCapNow(), 10, "talisman levelCap 10");
	checkStr(talisman->defaultAction(), "SCRY", "talisman default SCRY");

	const spd::Ref<artifacts::TalismanOfForesight::Foresight> foresight =
		std::static_pointer_cast<artifacts::TalismanOfForesight::Foresight>(
			talisman->passiveBuff());
	check(foresight->talisman_ == talisman.get(),
	      "Foresight points at its talisman");
}

void testTalismanCharge() {
	const spd::Ref<TestTalisman> talisman = spd::makeRef<TestTalisman>();
	const spd::Ref<hero_ns::Hero> hero = spd::makeRef<hero_ns::Hero>();

	talisman->charge(hero.get(), 0.25f);  // 0.5 partial
	checkEq(talisman->chargeNow(), 0, "0.5 partial is no charge");
	checkNear(talisman->partialNow(), 0.5f, "partial 0.5");

	talisman->charge(hero.get(), 0.5f);  // +1.0 -> 1.5 -> one charge
	checkEq(talisman->chargeNow(), 1, "partial rolls into a charge");
	checkNear(talisman->partialNow(), 0.5f, "remainder 0.5");

	talisman->setCharge(99);
	talisman->charge(hero.get(), 100.0f);
	checkEq(talisman->chargeNow(), 100, "talisman clamps to the cap");
	checkNear(talisman->partialNow(), 0.0f, "full talisman resets partial");

	talisman->setCharge(0);
	talisman->cursed = true;
	talisman->charge(hero.get(), 100.0f);
	checkEq(talisman->chargeNow(), 0, "cursed talisman gains nothing");
	talisman->cursed = false;

	const spd::Ref<FakeMagicImmune> immune = spd::makeRef<FakeMagicImmune>();
	immune->attachTo(*hero);
	talisman->charge(hero.get(), 100.0f);
	checkEq(talisman->chargeNow(), 0, "MagicImmune suppresses the gain");
	immune->detach();
}

void testForesightCharge() {
	Fixture env;
	const spd::Ref<TestTalisman> talisman = spd::makeRef<TestTalisman>();
	const spd::Ref<artifacts::TalismanOfForesight::Foresight> foresight =
		std::static_pointer_cast<artifacts::TalismanOfForesight::Foresight>(
			talisman->passiveBuff());
	foresight->attachTo(*env.hero);

	// act(): spend(TICK), then 0.067 at level 0 (multiplier 1).
	check(foresight->act(), "Foresight act returns true");
	checkNear(talisman->partialNow(), 0.067f, "act adds the level-0 curve");
	checkNear(foresight->cooldown(), 1.0f, "act spends one TICK");

	// Twenty acts accumulate 20*0.067 = 1.34 -> one charge.
	for (int i = 0; i < 19; ++i) foresight->act();
	checkEq(talisman->chargeNow(), 1, "20 acts roll into one charge");
	check(talisman->partialNow() < 1.0f, "partial stays below 1");

	// LockedFloor off: Regeneration.regenOn() gates the gain.
	const spd::Ref<buffs_ns::LockedFloor> lock =
		buffs_ns::Buff::affect<buffs_ns::LockedFloor>(
			env.hero, kLockedFloor);
	lock->removeTime(1000.0f);
	const float before = talisman->partialNow();
	foresight->act();
	checkNear(talisman->partialNow(), before, "no regen gain while locked");
	lock->detach();

	// charge(int boost): add and clamp to the cap.
	talisman->setCharge(50);
	foresight->charge(10);
	checkEq(talisman->chargeNow(), 60, "Foresight charge adds the boost");
	foresight->charge(1000);
	checkEq(talisman->chargeNow(), 100, "Foresight charge clamps to cap");

	talisman->cursed = true;
	foresight->charge(10);
	checkEq(talisman->chargeNow(), 100, "cursed Foresight charge is a no-op");
	talisman->cursed = false;

	foresight->detach();
}

void testTalismanAwareness() {
	Fixture env;
	const spd::Ref<TestTalisman> talisman = spd::makeRef<TestTalisman>();
	const spd::Ref<artifacts::TalismanOfForesight::Foresight> foresight =
		std::static_pointer_cast<artifacts::TalismanOfForesight::Foresight>(
			talisman->passiveBuff());
	foresight->attachTo(*env.hero);

	const int trapCell = env.cell(3, 3);
	const spd::Ref<ProbeTrap> trap = spd::makeRef<ProbeTrap>();
	trap->pos = trapCell;
	env.level->traps.put(trapCell, trap);
	env.level->secret[static_cast<size_t>(trapCell)] = 1;
	env.level->map[static_cast<size_t>(trapCell)] =
		levels_ns::Terrain::SECRET_TRAP;
	env.level->heroFOV[static_cast<size_t>(trapCell)] = 1;

	foresight->checkAwareness();
	checkEq(foresight->icon(), ui_ns::BuffIndicator::FORESIGHT,
	        "a searchable secret trap sets warn (icon)");

	// Clearing both the trap and the secret resets warn.
	env.level->traps.remove(trapCell);
	env.level->secret[static_cast<size_t>(trapCell)] = 0;
	foresight->checkAwareness();
	checkEq(foresight->icon(), ui_ns::BuffIndicator::NONE,
	        "warn clears when nothing is found");

	// CharAwareness: duration 5 + 2*level, char id, "char_id" save key.
	const spd::Ref<artifacts::TalismanOfForesight::CharAwareness> awareness =
		buffs_ns::Buff::append<artifacts::TalismanOfForesight::CharAwareness>(
			env.hero, kCharAwareness, 5.0f);
	awareness->charID = 42;
	checkNear(awareness->cooldown(), 5.0f, "CharAwareness duration");
	spd::Bundle awareBundle;
	awareness->storeInBundle(awareBundle);
	const std::vector<std::string> awareKeys = {"time", "id", "char_id"};
	check(awareBundle.getKeys() == awareKeys, "CharAwareness save keys");

	const spd::Ref<artifacts::TalismanOfForesight::CharAwareness> awareBack =
		spd::makeRef<artifacts::TalismanOfForesight::CharAwareness>();
	spd::Bundle awareCopy = awareBundle;
	awareBack->restoreFromBundle(awareCopy);
	checkEq(awareBack->charID, 42, "CharAwareness charID round-trips");

	g_observed = 0;
	awareness->detach();
	checkEq(g_observed, 1, "CharAwareness detach observes once");

	// HeapAwareness: the field initializers read depth/branch, and all three
	// fields round-trip in Java's key order.
	spdn::Dungeon::depth = 3;
	spdn::Dungeon::branch = 1;
	const spd::Ref<artifacts::TalismanOfForesight::HeapAwareness> heap =
		spd::makeRef<artifacts::TalismanOfForesight::HeapAwareness>();
	checkEq(heap->depth, 3, "HeapAwareness initial depth");
	checkEq(heap->branch, 1, "HeapAwareness initial branch");
	heap->pos = 77;
	spd::Bundle heapBundle;
	heap->storeInBundle(heapBundle);
	const std::vector<std::string> heapKeys = {"time", "id", "pos", "depth",
	                                          "branch"};
	check(heapBundle.getKeys() == heapKeys, "HeapAwareness save keys");

	spdn::Dungeon::depth = 9;
	spdn::Dungeon::branch = 2;
	const spd::Ref<artifacts::TalismanOfForesight::HeapAwareness> heapBack =
		spd::makeRef<artifacts::TalismanOfForesight::HeapAwareness>();
	spd::Bundle heapCopy = heapBundle;
	heapBack->restoreFromBundle(heapCopy);
	checkEq(heapBack->pos, 77, "HeapAwareness pos round-trips");
	checkEq(heapBack->depth, 3, "HeapAwareness depth round-trips");
	checkEq(heapBack->branch, 1, "HeapAwareness branch round-trips");
	spdn::Dungeon::depth = 1;
	spdn::Dungeon::branch = 0;

	foresight->detach();
}

void testTalismanScry() {
	Fixture env;
	const spd::Ref<TestTalisman> talisman = spd::makeRef<TestTalisman>();
	env.hero->belongings.misc_ = talisman;
	talisman->setCurrent(env.hero.get());
	talisman->setCharge(2);

	// A mob in the cone: the append branch records it and attaches the
	// detect tracker (the hero cannot see it).
	const int mobCell = env.cell(4, 6);
	const spd::Ref<ProbeMob> mob = spd::makeRef<ProbeMob>();
	mob->pos = mobCell;
	mob->alignment = actors::Char::Alignment::ENEMY;
	mob->fieldOfView.assign(static_cast<size_t>(env.size_ * env.size_), 0);
	actors::Actor::add(mob);
	env.level->mobs.add(mob);

	// A heap in the cone: HeapAwareness records its cell.
	const spd::Ref<items_ns::Heap> heap = spd::makeRef<items_ns::Heap>();
	heap->pos = env.cell(4, 5);
	heap->seen = false;
	env.level->heaps.put(heap->pos, heap);

	g_observed = 0;
	talisman->onSelectScry(env.cell(4, 8));

	check(mappedCount(*env.level) > 0, "scry maps cells");
	checkEq(talisman->chargeNow(), 0, "scry spends the clamped distance");
	checkEq(g_observed, 1, "scry observes exactly once");
	check(env.hero->buff(kCharAwareness) != nullptr,
	      "scry appends CharAwareness to the hero");
	check(env.hero->buff(kHeapAwareness) != nullptr,
	      "scry appends HeapAwareness to the hero");
	check(mob->buff(kCharDetectTracker) != nullptr,
	      "scry attaches CharDetectTracker to an unseen enemy");
	check(talisman->expNow() > 0, "scry grants exp");

	// A null selection is Java's early return.
	clearMapped(*env.level);
	talisman->setCharge(5);
	talisman->onSelectScry(std::nullopt);
	checkEq(mappedCount(*env.level), 0, "null selection maps nothing");
	checkEq(talisman->chargeNow(), 5, "null selection spends nothing");

	talisman->setCurrent(nullptr);
}

void testTalismanBundle() {
	Fixture env;
	const spd::Ref<TestTalisman> talisman = spd::makeRef<TestTalisman>();
	talisman->levelKnown = true;
	talisman->cursedKnown = true;
	talisman->upgrade();
	talisman->setCharge(40);
	talisman->setPartial(0.25f);

	// warn is private: set it through checkAwareness (a searchable secret).
	const spd::Ref<artifacts::TalismanOfForesight::Foresight> foresight =
		std::static_pointer_cast<artifacts::TalismanOfForesight::Foresight>(
			talisman->passiveBuff());
	foresight->attachTo(*env.hero);
	const int trapCell = env.cell(3, 3);
	const spd::Ref<ProbeTrap> trap = spd::makeRef<ProbeTrap>();
	trap->pos = trapCell;
	env.level->traps.put(trapCell, trap);
	env.level->secret[static_cast<size_t>(trapCell)] = 1;
	env.level->map[static_cast<size_t>(trapCell)] =
		levels_ns::Terrain::SECRET_TRAP;
	env.level->heroFOV[static_cast<size_t>(trapCell)] = 1;
	foresight->checkAwareness();

	spd::Bundle saved;
	talisman->storeInBundle(saved);
	const std::vector<std::string> want = {
		"quantity", "level",   "levelKnown", "cursed", "cursedKnown",
		"kept_lost", "exp",     "charge",     "partialcharge", "warn"};
	check(saved.getKeys() == want, "talisman save keys and order");
	check(saved.getBoolean("warn"), "talisman saves warn");

	const spd::Ref<TestTalisman> restored = spd::makeRef<TestTalisman>();
	spd::Bundle copy = saved;
	restored->restoreFromBundle(copy);
	checkEq(restored->level(), 1, "talisman restored level");
	checkEq(restored->chargeNow(), 40, "talisman restored charge");
	checkNear(restored->partialNow(), 0.25f, "talisman restored partial");

	foresight->detach();
}

// ---------------------------------------------------------------------------
// TimekeepersHourglass
// ---------------------------------------------------------------------------

void testHourglassIdentity() {
	artifacts::TimekeepersHourglass hourglass;
	checkStr(spd::String(hourglass.javaClassName()), kHourglass,
	         "hourglass javaClassName");
	check(hourglass.isInstanceOf(kHourglass), "hourglass is itself");
	check(hourglass.isInstanceOf(kArtifact), "hourglass is Artifact");
	check(hourglass.isInstanceOf(kItem), "hourglass is Item");
	check(!hourglass.isInstanceOf(kBuff), "hourglass is not a Buff");

	checkStr(messages::Messages::get(hourglass.messageClass(), "name"),
	         "timekeeper's hourglass", "Messages: hourglass name");
	checkStr(
		messages::Messages::get(hourglass.messageClass(), "ac_activate"),
		"ACTIVATE", "Messages: ac_activate");

	const spd::Ref<artifacts::TimekeepersHourglass::timeStasis> stasis =
		spd::makeRef<artifacts::TimekeepersHourglass::timeStasis>();
	checkStr(spd::String(stasis->javaClassName()), kTimeStasis,
	         "timeStasis javaClassName");
	check(stasis->isInstanceOf(kTimeStasis), "timeStasis is itself");
	check(stasis->isInstanceOf(kArtifactBuff), "timeStasis is ArtifactBuff");
	check(stasis->isInstanceOf(kBuff), "timeStasis is Buff");
	checkEq(stasis->actPriority(), actors::Actor::BUFF_PRIO - 3,
	        "timeStasis acts after other buffs");

	const spd::Ref<artifacts::TimekeepersHourglass::timeFreeze> freeze =
		spd::makeRef<artifacts::TimekeepersHourglass::timeFreeze>();
	checkStr(spd::String(freeze->javaClassName()), kTimeFreeze,
	         "timeFreeze javaClassName");
	check(freeze->isInstanceOf(kTimeFreeze), "timeFreeze is itself");
	check(freeze->isInstanceOf(kArtifactBuff), "timeFreeze is ArtifactBuff");
	check(freeze->isInstanceOf(kBuff), "timeFreeze is Buff");
	checkNear(freeze->turnsToCost, 2.0f, "timeFreeze starts at 2 turns");
	checkEq(freeze->icon(), ui_ns::BuffIndicator::TIME,
	        "timeFreeze icon is TIME");
	checkContains(freeze->desc(), "Turns until charge use: 2",
	              "timeFreeze desc carries the turns");

	const spd::Ref<artifacts::TimekeepersHourglass::hourglassRecharge>
		recharge = spd::makeRef<
			artifacts::TimekeepersHourglass::hourglassRecharge>();
	checkStr(spd::String(recharge->javaClassName()), kHourglassRecharge,
	         "hourglassRecharge javaClassName");
	check(recharge->isInstanceOf(kHourglassRecharge),
	      "hourglassRecharge is itself");
	check(recharge->isInstanceOf(kArtifactBuff),
	      "hourglassRecharge is ArtifactBuff");

	const spd::Ref<artifacts::TimekeepersHourglass::sandBag> sand =
		spd::makeRef<artifacts::TimekeepersHourglass::sandBag>();
	checkStr(spd::String(sand->javaClassName()), kSandBag,
	         "sandBag javaClassName");
	check(sand->isInstanceOf(kSandBag), "sandBag is itself");
	check(sand->isInstanceOf(kItem), "sandBag is Item");
	checkStr(messages::Messages::get(sand->messageClass(), "name"),
	         "bag of magic sand", "Messages: sandbag name");
}

void testHourglassInitializerAndUpgrade() {
	Fixture env;
	const spd::Ref<TestHourglass> hourglass = spd::makeRef<TestHourglass>();
	checkEq(hourglass->level(), 0, "hourglass level 0");
	checkEq(hourglass->chargeNow(), 5, "hourglass charge 5");
	checkEq(hourglass->chargeCapNow(), 5, "hourglass chargeCap 5");
	checkEq(hourglass->sandBags, 0, "hourglass sandBags 0");
	checkEq(hourglass->levelCapNow(), 5, "hourglass levelCap 5");
	checkStr(hourglass->defaultAction(), "ACTIVATE",
	         "hourglass default ACTIVATE");

	spd::ArrayList<spd::String> actions = hourglass->actions(env.hero.get());
	checkEq(actions.size(), 3, "unequipped hourglass: DROP/THROW/EQUIP");

	env.hero->belongings.misc_ = hourglass;
	actions = hourglass->actions(env.hero.get());
	checkEq(actions.size(), 4, "equipped charged hourglass adds ACTIVATE");
	checkEq(actions.get(3).equals("ACTIVATE") ? 1 : 0, 1, "action ACTIVATE");

	// upgrade(): chargeCap++, sandBags follows the pre-upgrade level.
	hourglass->upgrade();
	checkEq(hourglass->level(), 1, "hourglass upgrade level");
	checkEq(hourglass->chargeCapNow(), 6, "hourglass upgrade raises the cap");
	checkEq(hourglass->sandBags, 1, "hourglass upgrade grows sandBags");
	hourglass->upgrade();
	checkEq(hourglass->chargeCapNow(), 7, "second upgrade raises the cap");
	checkEq(hourglass->sandBags, 2, "second upgrade grows sandBags");

	// charge(): 0.25x rollover, clamped to the cap.
	hourglass->setCharge(4);
	hourglass->setPartial(0.0f);
	hourglass->charge(env.hero.get(), 10.0f);  // 2.5 -> +2 charges
	checkEq(hourglass->chargeNow(), 6, "hourglass charge rolls over");
	checkNear(hourglass->partialNow(), 0.5f, "hourglass keeps the remainder");

	hourglass->charge(env.hero.get(), 2.0f);  // partial 0.5 -> one charge
	checkEq(hourglass->chargeNow(), 7, "hourglass charge rolls over");
	checkNear(hourglass->partialNow(), 0.0f, "hourglass cap resets partial");

	hourglass->cursed = true;
	hourglass->setCharge(0);
	hourglass->charge(env.hero.get(), 100.0f);
	checkEq(hourglass->chargeNow(), 0, "cursed hourglass gains nothing");
	hourglass->cursed = false;

	// desc(): the hint below the cap, the cursed text when cursed.
	checkContains(hourglass->desc(), "lost some sand", "hourglass desc hint");
	hourglass->cursed = true;
	checkContains(hourglass->desc(), "cursed hourglass",
	              "hourglass cursed desc");
	hourglass->cursed = false;

	// resetForTrinity(): base body plus charge = visibleLevel/2 - 1.
	hourglass->resetForTrinity(10);
	checkEq(hourglass->level(), 5, "resetForTrinity sets the level");
	checkEq(hourglass->chargeNow(), 4, "resetForTrinity sets the charge");
	checkEq(hourglass->expNow(), spd::Integer::MIN_VALUE,
	        "resetForTrinity pins exp");
}

void testHourglassRecharge() {
	Fixture env;
	const spd::Ref<TestHourglass> hourglass = spd::makeRef<TestHourglass>();
	const spd::Ref<artifacts::TimekeepersHourglass::hourglassRecharge>
		recharge = std::static_pointer_cast<
			artifacts::TimekeepersHourglass::hourglassRecharge>(
			hourglass->passiveBuff());
	check(recharge->hourglass_ == hourglass.get(),
	      "hourglassRecharge points at its hourglass");
	recharge->attachTo(*env.hero);

	// charge 0 / cap 5: 1/(90 - 5*3) = 1/75.
	hourglass->setCharge(0);
	hourglass->setPartial(0.0f);
	check(recharge->act(), "hourglassRecharge act returns true");
	checkNear(hourglass->partialNow(), 1.0f / 75.0f,
	          "recharge adds 1/75");
	checkNear(recharge->cooldown(), 1.0f, "recharge spends one TICK");

	// A near-full partial rolls into one charge.
	hourglass->setPartial(0.99f);
	recharge->act();
	checkEq(hourglass->chargeNow(), 1, "recharge rolls over");

	// Full: Java has no else, so the partial is kept.
	hourglass->setCharge(hourglass->chargeCapNow());
	hourglass->setPartial(0.5f);
	recharge->act();
	checkNear(hourglass->partialNow(), 0.5f,
	          "full hourglass keeps its partial");

	// LockedFloor off suppresses the gain.
	const spd::Ref<buffs_ns::LockedFloor> lock =
		buffs_ns::Buff::affect<buffs_ns::LockedFloor>(
			env.hero, kLockedFloor);
	lock->removeTime(1000.0f);
	hourglass->setCharge(0);
	hourglass->setPartial(0.0f);
	recharge->act();
	checkNear(hourglass->partialNow(), 0.0f, "no regen gain while locked");
	lock->detach();
}

void testHourglassStasis() {
	Fixture env;
	const spd::Ref<TestHourglass> hourglass = spd::makeRef<TestHourglass>();
	const spd::Ref<artifacts::TimekeepersHourglass::timeStasis> stasis =
		spd::makeRef<artifacts::TimekeepersHourglass::timeStasis>();
	stasis->hourglass_ = hourglass.get();
	hourglass->setActive(stasis);
	hourglass->setCharge(5);

	g_observed = 0;
	check(stasis->attachTo(*env.hero), "timeStasis attaches");
	checkEq(hourglass->chargeNow(), 3, "stasis spends two charges");
	checkEq(env.hero->invisible, 1, "stasis counts invisibility");
	checkEq(env.hero->paralysed, 1, "stasis counts paralysis");
	checkNear(stasis->cooldown(), 10.0f, "stasis spends 5*2 turns");
	check(env.hero->buff(kHunger) != nullptr, "stasis ensures Hunger");
	checkEq(g_observed, 1, "stasis attach observes once");

	// act() detaches: both counters released, active buff cleared.
	check(stasis->act(), "timeStasis act returns true");
	checkEq(env.hero->invisible, 0, "detach releases invisibility");
	checkEq(env.hero->paralysed, 0, "detach releases paralysis");
	check(hourglass->activeNow() == nullptr, "detach clears the active buff");
	checkEq(g_observed, 2, "detach observes once");
}

void testHourglassFreeze() {
	Fixture env;
	const spd::Ref<TestHourglass> hourglass = spd::makeRef<TestHourglass>();
	const spd::Ref<artifacts::TimekeepersHourglass::timeFreeze> freeze =
		spd::makeRef<artifacts::TimekeepersHourglass::timeFreeze>();
	freeze->hourglass_ = hourglass.get();
	hourglass->setCharge(5);

	// processTime: 2 - 0.5 = 1.5; then 1.5 - 2 = -0.5 -> +2 and one charge.
	freeze->processTime(0.5f);
	checkNear(freeze->turnsToCost, 1.5f, "processTime subtracts");
	checkEq(hourglass->chargeNow(), 5, "no charge spent yet");
	freeze->processTime(2.0f);
	checkNear(freeze->turnsToCost, 1.5f, "processTime wraps by 2");
	checkEq(hourglass->chargeNow(), 4, "processTime spends a charge");

	// press dedup.
	freeze->setDelayedPress(10);
	freeze->setDelayedPress(10);
	freeze->setDelayedPress(20);
	checkEq(freeze->presses.size(), 2, "presses dedup");

	// Bundle: Buff/Actor keys then presses/turnsToCost.
	spd::Bundle saved;
	freeze->storeInBundle(saved);
	const std::vector<std::string> want = {"time", "id", "presses",
	                                      "turnsToCost"};
	check(saved.getKeys() == want, "timeFreeze save keys and order");

	const spd::Ref<artifacts::TimekeepersHourglass::timeFreeze> restored =
		spd::makeRef<artifacts::TimekeepersHourglass::timeFreeze>();
	spd::Bundle copy = saved;
	restored->restoreFromBundle(copy);
	checkEq(restored->presses.size(), 2, "presses round-trip");
	checkNear(restored->turnsToCost, 1.5f, "turnsToCost round-trips");

	// disarmPresses: a plant is uprooted, an armed trap is disarmed.
	const int plantCell = env.cell(2, 2);
	env.level->plants.put(plantCell, spd::makeRef<ProbePlant>());
	const int trapCell = env.cell(3, 3);
	const spd::Ref<ProbeTrap> trap = spd::makeRef<ProbeTrap>();
	trap->pos = trapCell;
	env.level->traps.put(trapCell, trap);
	freeze->setDelayedPress(plantCell);
	freeze->setDelayedPress(trapCell);
	freeze->disarmPresses();
	check(!env.level->plants.containsKey(plantCell), "plant is uprooted");
	checkEq(freeze->presses.size(), 0, "disarmPresses clears the list");
	check(!trap->active, "armed trap is disarmed");
	check(env.level->traps.containsKey(trapCell),
	      "disarm keeps the trap entry (Java does)");

	// detach: clears the outer active buff and advances the target.
	const spd::Ref<artifacts::TimekeepersHourglass::timeFreeze> attached =
		spd::makeRef<artifacts::TimekeepersHourglass::timeFreeze>();
	attached->hourglass_ = hourglass.get();
	hourglass->setActive(attached);
	attached->attachTo(*env.hero);
	attached->detach();
	actors::Actor::processOne();  // drain the press-trigger actor
	check(hourglass->activeNow() == nullptr, "freeze detach clears active");
}

void testHourglassBundle() {
	const spd::Ref<TestHourglass> hourglass = spd::makeRef<TestHourglass>();
	hourglass->levelKnown = true;
	hourglass->cursedKnown = true;
	hourglass->upgrade();  // level 1, cap 6, sandBags 1
	hourglass->setCharge(3);
	hourglass->setPartial(0.5f);

	const spd::Ref<artifacts::TimekeepersHourglass::timeFreeze> freeze =
		spd::makeRef<artifacts::TimekeepersHourglass::timeFreeze>();
	freeze->setDelayedPress(11);
	hourglass->setActive(freeze);

	spd::Bundle saved;
	hourglass->storeInBundle(saved);
	const std::vector<std::string> want = {
		"quantity", "level", "levelKnown", "cursed", "cursedKnown",
		"kept_lost", "exp", "charge", "partialcharge", "sandbags", "buff"};
	check(saved.getKeys() == want, "hourglass save keys and order");
	checkEq(saved.getInt("sandbags"), 1, "hourglass saves sandBags");

	const spd::Ref<TestHourglass> restored = spd::makeRef<TestHourglass>();
	spd::Bundle copy = saved;
	restored->restoreFromBundle(copy);
	checkEq(restored->level(), 1, "hourglass restored level");
	checkEq(restored->chargeCapNow(), 6, "hourglass restored cap");
	checkEq(restored->chargeNow(), 3, "hourglass restored charge");
	checkEq(restored->sandBags, 1, "hourglass restored sandBags");
	check(restored->activeNow() != nullptr, "hourglass restored its buff");
	if (restored->activeNow() != nullptr) {
		check(restored->activeNow()->isInstanceOf(kTimeFreeze),
		      "restored buff is a timeFreeze (PRESSES key)");
	}

	// A stasis bundle has no presses key, so restore picks timeStasis.
	const spd::Ref<TestHourglass> stasisOwner =
		spd::makeRef<TestHourglass>();
	const spd::Ref<artifacts::TimekeepersHourglass::timeStasis> stasis =
		spd::makeRef<artifacts::TimekeepersHourglass::timeStasis>();
	stasisOwner->setActive(stasis);
	spd::Bundle stasisSaved;
	stasisOwner->storeInBundle(stasisSaved);
	const spd::Ref<TestHourglass> stasisRestored =
		spd::makeRef<TestHourglass>();
	spd::Bundle stasisCopy = stasisSaved;
	stasisRestored->restoreFromBundle(stasisCopy);
	check(stasisRestored->activeNow() != nullptr,
	      "stasis buff restored");
	if (stasisRestored->activeNow() != nullptr) {
		check(stasisRestored->activeNow()->isInstanceOf(kTimeStasis),
		      "restored buff is a timeStasis");
	}
}

void testSandBag() {
	Fixture env;
	const spd::Ref<artifacts::TimekeepersHourglass::sandBag> sand =
		spd::makeRef<artifacts::TimekeepersHourglass::sandBag>();
	checkEq(sand->value(), 30, "sandbag value 30");
	check(!sand->isUpgradable(), "sandbag is not upgradable");
	check(sand->isIdentified(), "sandbag is identified");

	// No hourglass: nothing is picked up.
	env.hero->belongings.misc_ = nullptr;
	check(!sand->doPickUp(env.hero.get(), env.cell(4, 4)),
	      "sandbag refuses without an hourglass");

	// With an uncursed hourglass: it upgrades and the turn is spent.
	const spd::Ref<TestHourglass> hourglass = spd::makeRef<TestHourglass>();
	env.hero->belongings.misc_ = hourglass;
	check(sand->doPickUp(env.hero.get(), env.cell(4, 4)),
	      "sandbag is picked up with an hourglass");
	checkEq(hourglass->level(), 1, "sandbag upgrades the hourglass");
	checkEq(hourglass->chargeCapNow(), 6, "sandbag raises the charge cap");
	checkEq(hourglass->sandBags, 1, "sandbag grows the sandbag count");

	// A cursed hourglass refuses.
	hourglass->cursed = true;
	check(!sand->doPickUp(env.hero.get(), env.cell(4, 4)),
	      "cursed hourglass refuses the sandbag");
	hourglass->cursed = false;
}

// ---------------------------------------------------------------------------
// UnstableSpellbook
// ---------------------------------------------------------------------------

void testSpellbookIdentity() {
	artifacts::UnstableSpellbook book;
	checkStr(spd::String(book.javaClassName()), kSpellbook,
	         "spellbook javaClassName");
	check(book.isInstanceOf(kSpellbook), "spellbook is itself");
	check(book.isInstanceOf(kArtifact), "spellbook is Artifact");
	check(book.isInstanceOf(kItem), "spellbook is Item");
	check(!book.isInstanceOf(kBuff), "spellbook is not a Buff");

	checkStr(messages::Messages::get(book.messageClass(), "name"),
	         "unstable spellbook", "Messages: spellbook name");
	checkStr(messages::Messages::get(book.messageClass(), "ac_read"),
	         "READ", "Messages: ac_read");
	checkStr(messages::Messages::get(book.messageClass(), "ac_add"),
	         "ADD", "Messages: ac_add");
	checkStr(book.textPrompt(), "Select a scroll", "selector prompt");

	const spd::Ref<artifacts::UnstableSpellbook::ExploitHandler> exploit =
		spd::makeRef<artifacts::UnstableSpellbook::ExploitHandler>();
	checkStr(spd::String(exploit->javaClassName()), kExploitHandler,
	         "ExploitHandler javaClassName");
	check(exploit->isInstanceOf(kExploitHandler), "ExploitHandler is itself");
	check(exploit->isInstanceOf(kBuff), "ExploitHandler is Buff");
	checkEq(exploit->actPriority(), actors::Actor::VFX_PRIO,
	        "ExploitHandler runs at VFX priority");

	const spd::Ref<artifacts::UnstableSpellbook::bookRecharge> recharge =
		spd::makeRef<artifacts::UnstableSpellbook::bookRecharge>();
	checkStr(spd::String(recharge->javaClassName()), kBookRecharge,
	         "bookRecharge javaClassName");
	check(recharge->isInstanceOf(kBookRecharge), "bookRecharge is itself");
	check(recharge->isInstanceOf(kArtifactBuff),
	      "bookRecharge is ArtifactBuff");
}

void testSpellbookInitializerAndUpgrade() {
	seedRandom();
	Fixture env;
	const spd::Ref<TestSpellbook> book = spd::makeRef<TestSpellbook>();
	resetRandom();

	checkEq(book->level(), 0, "spellbook level 0");
	checkEq(book->chargeNow(), 2, "spellbook charge 2");
	checkEq(book->chargeCapNow(), 2, "spellbook chargeCap 2");
	checkEq(book->levelCapNow(), 10, "spellbook levelCap 10");
	checkStr(book->defaultAction(), "READ", "spellbook default READ");

	// setupScrolls(): every positive-weight SCROLL class, minus Transmutation
	// (ScrollOfUpgrade has weight 0 in the total table, so 10 remain).
	std::vector<std::string> names = scrollNames(*book);
	checkEq(static_cast<long long>(names.size()), 10,
	        "spellbook starts with 10 scroll classes");
	bool hasTransmutation = false;
	bool hasUpgrade = false;
	for (const std::string& name : names) {
		if (name == "com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		            "ScrollOfTransmutation") {
			hasTransmutation = true;
		}
		if (name == "com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		            "ScrollOfUpgrade") {
			hasUpgrade = true;
		}
	}
	check(!hasTransmutation, "Transmutation is removed from the list");
	check(!hasUpgrade, "zero-weight Upgrade is never selected");

	// upgrade(): chargeCap = (int)((level+1)*0.6)+2 and one scroll trimmed.
	book->upgrade();
	checkEq(book->level(), 1, "spellbook upgrade level");
	checkEq(book->chargeCapNow(), 2, "level 0 -> (1*0.6)+2 = 2");
	checkEq(static_cast<long long>(scrollNames(*book).size()), 9,
	        "upgrade trims one scroll");
	book->upgrade();
	checkEq(book->chargeCapNow(), 3, "level 1 -> (2*0.6)+2 = 3");
	checkEq(static_cast<long long>(scrollNames(*book).size()), 8,
	        "second upgrade trims another scroll");

	// charge(): 0.1x rollover; reaching the cap only clears the partial.
	book->setCharge(0);
	book->setPartial(0.0f);
	book->charge(env.hero.get(), 10.0f);
	checkEq(book->chargeNow(), 1, "spellbook charge rolls over");
	book->setCharge(book->chargeCapNow() - 1);  // 2
	book->setPartial(0.95f);
	book->charge(env.hero.get(), 1.0f);  // 1.05 -> +1, then cap reset
	checkEq(book->chargeNow(), 3, "spellbook reaches the cap");
	checkNear(book->partialNow(), 0.0f, "cap clears the partial");
}

void testSpellbookRecharge() {
	Fixture env;
	const spd::Ref<TestSpellbook> book = spd::makeRef<TestSpellbook>();
	const spd::Ref<artifacts::UnstableSpellbook::bookRecharge> recharge =
		std::static_pointer_cast<artifacts::UnstableSpellbook::bookRecharge>(
			book->passiveBuff());
	check(recharge->book_ == book.get(), "bookRecharge owner");
	recharge->attachTo(*env.hero);

	// charge 0 / cap 2: 1/(120 - 2*5) = 1/110.
	book->setCharge(0);
	book->setPartial(0.0f);
	check(recharge->act(), "bookRecharge act returns true");
	checkNear(book->partialNow(), 1.0f / 110.0f, "bookRecharge adds 1/110");
	checkNear(recharge->cooldown(), 1.0f, "bookRecharge spends one TICK");

	// Near-full partial rolls into a charge.
	book->setPartial(0.995f);
	recharge->act();
	checkEq(book->chargeNow(), 1, "bookRecharge rolls over");

	// LockedFloor off suppresses the gain.
	const spd::Ref<buffs_ns::LockedFloor> lock =
		buffs_ns::Buff::affect<buffs_ns::LockedFloor>(
			env.hero, kLockedFloor);
	lock->removeTime(1000.0f);
	book->setCharge(0);
	book->setPartial(0.0f);
	recharge->act();
	checkNear(book->partialNow(), 0.0f, "no regen gain while locked");
	lock->detach();
}

void testExploitHandler() {
	Fixture env;
	const spd::Ref<artifacts::UnstableSpellbook::ExploitHandler> handler =
		spd::makeRef<artifacts::UnstableSpellbook::ExploitHandler>();
	const spd::Ref<ProbeScroll> probe = spd::makeRef<ProbeScroll>();
	probe->talentChance = 1.0f;
	handler->scroll_ = probe;
	handler->attachTo(*env.hero);

	check(handler->act(), "ExploitHandler act returns true");
	checkEq(probe->reads, 1, "the pending scroll is read");
	checkNear(probe->talentChance, 0.0f, "talentChance is cleared");
	check(env.hero->buff(kExploitHandler) == nullptr,
	      "ExploitHandler detaches itself");

	// Bundle: the "scroll" member round-trips through the registry.
	const spd::Ref<artifacts::UnstableSpellbook::ExploitHandler> saved =
		spd::makeRef<artifacts::UnstableSpellbook::ExploitHandler>();
	saved->scroll_ = spd::makeRef<scrolls_ns::ScrollOfIdentify>();
	spd::Bundle bundle;
	saved->storeInBundle(bundle);
	const std::vector<std::string> want = {"time", "id", "scroll"};
	check(bundle.getKeys() == want, "ExploitHandler save keys");

	const spd::Ref<artifacts::UnstableSpellbook::ExploitHandler> restored =
		spd::makeRef<artifacts::UnstableSpellbook::ExploitHandler>();
	spd::Bundle copy = bundle;
	restored->restoreFromBundle(copy);
	check(restored->scroll_ != nullptr, "ExploitHandler scroll restored");
	if (restored->scroll_ != nullptr) {
		checkStr(spd::String(restored->scroll_->javaClassName()),
		         "com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		         "ScrollOfIdentify",
		         "restored scroll class");
	}
}

void testSpellbookSelectorAndDesc() {
	Fixture env;
	const spd::Ref<TestSpellbook> book = spd::makeRef<TestSpellbook>();
	env.hero->belongings.misc_ = book;

	// The first stored scroll class is the only one onSelectScroll inspects
	// (it loops over indices 0..1).
	const std::vector<std::string> names = scrollNames(*book);
	check(!names.empty(), "spellbook has a first scroll");
	if (names.empty()) return;

	spd::Bundlable* const raw = spd::newInstance(names[0].c_str());
	check(raw != nullptr, "the first scroll class constructs");
	if (raw == nullptr) return;
	const spd::Ref<items_ns::Item> scrollItem(static_cast<items_ns::Item*>(raw));
	scrollItem->quantity(2);  // detach splits instead of detachAll()
	// A Hero is installed here, and identify()'s by-hero branch (Catalog and
	// Statistics.itemTypesDiscovered) is unported; identify(false) is the
	// ported effect the selector needs.
	scrollItem->identify(false);

	check(book->itemSelectable(*scrollItem), "stored scroll is selectable");
	check(!book->itemSelectable(*spd::makeRef<items_ns::Item>()),
	      "plain item is not selectable");
	checkStr(spd::String(book->preferredBag()),
	         "com.shatteredpixel.shatteredpixeldungeon.items.bags.ScrollHolder",
	         "preferred bag is ScrollHolder");

	// desc(): the index lines while equipped below the cap.
	const spd::String desc = book->desc();
	checkContains(desc, "The book is incomplete", "desc index text");
	checkContains(desc, "_", "desc lists scroll names in underscores");

	// onSelectScroll(): the matching scroll is consumed, the book upgrades.
	const int levelBefore = book->level();
	book->onSelectScroll(scrollItem.get());
	checkEq(book->level(), levelBefore + 1, "infusing upgrades the book");
	checkEq(static_cast<long long>(scrollNames(*book).size()), 9,
	        "infusing trims the scroll list");

	// desc_empowered appears above level 0.
	checkContains(book->desc(), "glowing with power",
	              "empowered desc above level 0");

	// Cursed desc.
	book->cursed = true;
	checkContains(book->desc(), "cursed book", "cursed desc");
	book->cursed = false;
}

void testSpellbookBundle() {
	seedRandom();
	const spd::Ref<TestSpellbook> book = spd::makeRef<TestSpellbook>();
	book->levelKnown = true;
	book->cursedKnown = true;
	book->setCharge(1);
	book->setPartial(0.5f);
	book->setExp(7);
	book->upgrade();  // level 1, 9 scrolls
	resetRandom();

	spd::Bundle saved;
	book->storeInBundle(saved);
	const std::vector<std::string> want = {
		"quantity", "level",     "levelKnown", "cursed", "cursedKnown",
		"kept_lost", "exp",      "charge",     "partialcharge", "scrolls"};
	check(saved.getKeys() == want, "spellbook save keys and order");

	std::vector<std::string> savedScrolls;
	for (spd::Class* const cls : saved.getClassArray("scrolls")) {
		savedScrolls.push_back(cls != nullptr ? cls->name : "<null>");
	}
	checkEq(static_cast<long long>(savedScrolls.size()), 9,
	        "spellbook saves its scroll list");

	seedRandom();
	const spd::Ref<TestSpellbook> restored = spd::makeRef<TestSpellbook>();
	resetRandom();
	spd::Bundle copy = saved;
	restored->restoreFromBundle(copy);
	checkEq(restored->level(), 1, "spellbook restored level");
	checkEq(restored->chargeCapNow(), 2, "spellbook restored cap");
	checkEq(restored->chargeNow(), 1, "spellbook restored charge");
	checkEq(restored->expNow(), 7, "spellbook restored exp");
	check(scrollNames(*restored) == savedScrolls,
	      "spellbook scroll list round-trips in order");
}

}  // namespace

int main() {
	linkScrollFamily();

	testTalismanIdentity();
	testTalismanInitializer();
	testTalismanCharge();
	testForesightCharge();
	testTalismanAwareness();
	testTalismanScry();
	testTalismanBundle();

	testHourglassIdentity();
	testHourglassInitializerAndUpgrade();
	testHourglassRecharge();
	testHourglassStasis();
	testHourglassFreeze();
	testHourglassBundle();
	testSandBag();

	testSpellbookIdentity();
	testSpellbookInitializerAndUpgrade();
	testSpellbookRecharge();
	testExploitHandler();
	testSpellbookSelectorAndDesc();
	testSpellbookBundle();

	if (g_failures == 0) {
		std::printf("test_artifacts_d: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_artifacts_d: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
