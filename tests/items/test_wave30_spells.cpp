// Unit tests for the wave-30B spells batch
// (src/game/.../items/spells/{Spell,TargetedSpell,InventorySpell} and the 11
// concrete spells, including the three nested buff classes).
//
// WHAT THIS PINS:
//  1. Identity and Messages chains for all 14 concrete/nested classes, plus
//     registry resolution of every one of those names.
//  2. Spell's identity: stackable, CAST as the default action, the
//     DROP/THROW/CAST action list (IMBUE added by SummonElemental), always
//     identified, never upgradable, and the MagicImmune guard.
//  3. TargetedSpell: the targeting seam, Ballistica use and PhaseShift's
//     teleport + Paralysis effect.
//  4. InventorySpell: the selector seam and the onItemSelected dispatch.
//  5. Each spell's representable effect: CurseInfusion's curse,
//     MagicalInfusion's upgrade, WildEnergy's buffs, BeaconOfReturning's
//     tracker, ReclaimTrap's stored trap, SummonElemental's imbue and
//     InvisAlly, Alchemize/Recycle/UnstableSpell prices and family predicates.
//  6. Bundle round trips for the classes that override store/restore:
//     BeaconOfReturning, BeaconTracker, ReclaimedTrap, SummonElemental.
//
// All actors stand on interior cells of a 9x9 map (x,y in [1..7]).
// Plain checks and a nonzero exit, like every suite here: no gtest.

#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArtifactRecharge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicImmune.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTransmutation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Alchemize.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/BeaconOfReturning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/CurseInfusion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/InventorySpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/MagicalInfusion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/PhaseShift.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/ReclaimTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Recycle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Spell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/SummonElemental.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/TargetedSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/TelekineticGrab.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/UnstableSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/WildEnergy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/AlarmTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace hero_ns = actors::hero;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace mechanics = spdn::mechanics;
namespace mobs = actors::mobs;
namespace plants = spdn::plants;
namespace potions = items::potions;
namespace scrolls = items::scrolls;
namespace spells = items::spells;
namespace traps = levels::traps;
namespace wands = items::wands;
namespace weapon = items::weapon;
namespace messages = spdn::messages;

const char* const kSpell =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.Spell";
const char* const kTargetedSpell =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.TargetedSpell";
const char* const kInventorySpell =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.InventorySpell";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";

const char* const kAlchemize =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.Alchemize";
const char* const kBeacon =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.BeaconOfReturning";
const char* const kBeaconTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells."
	"BeaconOfReturning$BeaconTracker";
const char* const kCurseInfusion =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.CurseInfusion";
const char* const kMagicalInfusion =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.MagicalInfusion";
const char* const kPhaseShift =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.PhaseShift";
const char* const kReclaimTrap =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.ReclaimTrap";
const char* const kReclaimedTrap =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells."
	"ReclaimTrap$ReclaimedTrap";
const char* const kRecycle =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.Recycle";
const char* const kSummonElemental =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.SummonElemental";
const char* const kInvisAlly =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells."
	"SummonElemental$InvisAlly";
const char* const kTelekineticGrab =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.TelekineticGrab";
const char* const kUnstableSpell =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.UnstableSpell";
const char* const kWildEnergy =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.WildEnergy";

const char* const kBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kRechargingBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Recharging";
const char* const kArtifactRechargeBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArtifactRecharge";
const char* const kAlarmTrap =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.AlarmTrap";

const char* const kAllyNewBornElemental =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	"Elemental$AllyNewBornElemental";
const char* const kFrostElemental =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	"Elemental$FrostElemental";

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
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what.c_str(),
		             got, want);
		++g_failures;
	}
}

void checkStr(const spd::String& got, const char* want,
              const std::string& what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s\n  got  \"%s\"\n  want \"%s\"\n",
		             what.c_str(), got.c_str(), want);
		++g_failures;
	}
}

// The smallest concrete Level (Level is abstract in Java too).
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.Wave30SpellsTestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A concrete Mob whose Java name sits in the real actors.mobs package: the
// port's `instanceof Mob` seam (PhaseShift) is the Java package prefix.
class TestMob : public mobs::Mob {
public:
	using mobs::Mob::target;

	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
		       "Wave30SpellsTestMob";
	}
};

// A concrete Spell that records casts, for the base-class checks.
class ProbeSpell : public spells::Spell {
public:
	int casts = 0;

	void onCast(hero_ns::Hero& hero) override {
		(void)hero;
		++casts;
	}

	// Item::curUser/curItem are protected statics a Java test subclass could
	// reach; the port test does the same.
	static void clearCurrent() {
		curUser = nullptr;
		curItem = nullptr;
	}
};

// A concrete InventorySpell exposing the selector dispatch.
class ProbeInventorySpell : public spells::InventorySpell {
public:
	items::Item* selected = nullptr;

	void onItemSelected(items::Item& item) override { selected = &item; }

	static void clearCurrent() {
		curUser = nullptr;
		curItem = nullptr;
	}
};

// ---------------------------------------------------------------------------
// Environment
// ---------------------------------------------------------------------------

spd::Ref<hero_ns::Hero> g_hero;

actors::Char* heroCharProvider() {
	return g_hero.get();
}

void installHero(const spd::Ref<hero_ns::Hero>& hero) {
	g_hero = hero;
	spdn::Dungeon::hero = hero;
	spdn::Dungeon::setHeroCharProvider(&heroCharProvider);
}

void clearHero() {
	g_hero = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
}

// A square level of EMPTY terrain with every flag map built. Border cells stay
// solid (Level::buildFlagMaps), so tests use interior cells only.
class TestEnv {
public:
	explicit TestEnv(int size = 9) : size_(size) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		clearHero();
		ProbeSpell::clearCurrent();
		ProbeInventorySpell::clearCurrent();
		spells::InventorySpell::setSelectItemHookForTest(nullptr);
		spells::TargetedSpell::setSelectCellHookForTest(nullptr);
		spells::Alchemize::setSelectItemHookForTest(nullptr);
		spells::SummonElemental::setSelectItemHookForTest(nullptr);
		spdn::Dungeon::depth = 1;
		spdn::Dungeon::branch = 0;
		spdn::journal::Notes::reset();
		spdn::Badges::loadGlobal();
		spdn::Badges::reset();

		level = spd::makeRef<TestLevel>();
		level->setSize(size_, size_);
		level->map.assign(static_cast<size_t>(size_ * size_),
		                  levels::Terrain::EMPTY);
		level->buildFlagMaps();
		level->heroFOV.assign(static_cast<size_t>(size_ * size_), 0);
		level->visited.assign(static_cast<size_t>(size_ * size_), 0);
		spdn::Dungeon::level = level;
	}

	~TestEnv() {
		spells::InventorySpell::setSelectItemHookForTest(nullptr);
		spells::TargetedSpell::setSelectCellHookForTest(nullptr);
		spells::Alchemize::setSelectItemHookForTest(nullptr);
		spells::SummonElemental::setSelectItemHookForTest(nullptr);
		ProbeSpell::clearCurrent();
		ProbeInventorySpell::clearCurrent();
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		clearHero();
		spdn::Dungeon::depth = 0;
		spdn::Dungeon::branch = 0;
	}

	TestEnv(const TestEnv&) = delete;
	TestEnv& operator=(const TestEnv&) = delete;

	int cell(int x, int y) const { return y * size_ + x; }

	spd::Ref<TestLevel> level;

private:
	int size_;
};

spd::Ref<hero_ns::Hero> makeHero(TestEnv& env, int x, int y) {
	const spd::Ref<hero_ns::Hero> hero = spd::makeRef<hero_ns::Hero>();
	hero->pos = env.cell(x, y);
	return hero;
}

spd::Ref<TestMob> makeMob(TestEnv& env, int x, int y,
                         actors::Char::Alignment alignment) {
	const spd::Ref<TestMob> mob = spd::makeRef<TestMob>();
	mob->pos = env.cell(x, y);
	mob->HP = mob->HT = 100;
	mob->alignment = alignment;
	env.level->mobs.add(mob);
	actors::Actor::add(mob);
	return mob;
}

// ---------------------------------------------------------------------------
// Identity helpers
// ---------------------------------------------------------------------------

void checkItemChain(items::Item& item, const char* name,
                    const char* directBase) {
	const std::string ctx = name;
	check(std::string(item.javaClassName()) == name, ctx + ": javaClassName");
	check(item.isInstanceOf(name), ctx + ": isInstanceOf itself");
	check(item.isInstanceOf(kItem), ctx + ": isInstanceOf Item");

	const messages::MessageClass* c = item.messageClass();
	check(c != nullptr, ctx + ": messageClass non-null");
	if (c != nullptr) {
		check(std::string(c->name) == name, ctx + ": chain starts at class");
		c = c->superclass;
	}
	if (c != nullptr) {
		check(std::string(c->name) == directBase,
		      ctx + ": chain reaches the direct Java base");
	}
	while (c != nullptr && std::string(c->name) != kItem) {
		c = c->superclass;
	}
	check(c != nullptr, ctx + ": chain reaches Item");
	if (c != nullptr) {
		c = c->superclass;
		check(c != nullptr && std::string(c->name) == "java.lang.Object",
		      ctx + ": chain reaches Object");
	}
}

void checkBuffChain(buffs::Buff& buff, const char* name,
                    const char* directBase) {
	const std::string ctx = name;
	check(std::string(buff.javaClassName()) == name, ctx + ": javaClassName");
	check(buff.isInstanceOf(name), ctx + ": isInstanceOf itself");

	const messages::MessageClass* c = buff.messageClass();
	check(c != nullptr, ctx + ": messageClass non-null");
	if (c != nullptr) {
		check(std::string(c->name) == name, ctx + ": chain starts at class");
		c = c->superclass;
	}
	if (c != nullptr) {
		check(std::string(c->name) == directBase,
		      ctx + ": chain reaches the direct Java base");
	}
	while (c != nullptr && std::string(c->name) != kBuff) {
		c = c->superclass;
	}
	check(c != nullptr, ctx + ": chain reaches Buff");
}

void checkRegistered(const char* name) {
	std::unique_ptr<spd::Bundlable> raw(spd::newInstance(name));
	check(raw != nullptr, std::string(name) + ": registry newInstance");
	if (raw != nullptr) {
		check(std::string(raw->javaClassName()) == name,
		      std::string(name) + ": registry class");
	}
}

// ---------------------------------------------------------------------------
// 1. Identity and registry
// ---------------------------------------------------------------------------
void testIdentity() {
	spells::Alchemize alchemize;
	spells::BeaconOfReturning beacon;
	spells::CurseInfusion curseInfusion;
	spells::MagicalInfusion magicalInfusion;
	spells::PhaseShift phaseShift;
	spells::ReclaimTrap reclaimTrap;
	spells::Recycle recycle;
	spells::SummonElemental summonElemental;
	spells::TelekineticGrab telekineticGrab;
	spells::UnstableSpell unstableSpell;
	spells::WildEnergy wildEnergy;

	checkItemChain(alchemize, kAlchemize, kSpell);
	checkItemChain(beacon, kBeacon, kSpell);
	checkItemChain(curseInfusion, kCurseInfusion, kInventorySpell);
	checkItemChain(magicalInfusion, kMagicalInfusion, kInventorySpell);
	checkItemChain(phaseShift, kPhaseShift, kTargetedSpell);
	checkItemChain(reclaimTrap, kReclaimTrap, kTargetedSpell);
	checkItemChain(recycle, kRecycle, kInventorySpell);
	checkItemChain(summonElemental, kSummonElemental, kSpell);
	checkItemChain(telekineticGrab, kTelekineticGrab, kTargetedSpell);
	checkItemChain(unstableSpell, kUnstableSpell, kSpell);
	checkItemChain(wildEnergy, kWildEnergy, kTargetedSpell);

	spells::BeaconOfReturning::BeaconTracker beaconTracker;
	spells::ReclaimTrap::ReclaimedTrap reclaimedTrap;
	spells::SummonElemental::InvisAlly invisAlly;

	checkBuffChain(beaconTracker, kBeaconTracker, kBuff);
	checkBuffChain(reclaimedTrap, kReclaimedTrap, kBuff);
	checkBuffChain(invisAlly, kInvisAlly, kAllyBuff);
	check(invisAlly.isInstanceOf(kBuff), "InvisAlly is a Buff");
	check(beaconTracker.revivePersists, "BeaconTracker persists on revive");
	check(reclaimedTrap.revivePersists,
	      "ReclaimedTrap persists on revive");
	check(invisAlly.revivePersists, "InvisAlly (AllyBuff) persists on revive");

	const char* const names[] = {
		kAlchemize,       kBeacon,         kBeaconTracker,
		kCurseInfusion,   kMagicalInfusion, kPhaseShift,
		kReclaimTrap,     kReclaimedTrap,  kRecycle,
		kSummonElemental, kInvisAlly,      kTelekineticGrab,
		kUnstableSpell,   kWildEnergy,
	};
	for (const char* name : names) {
		checkRegistered(name);
	}

	// The family's messages are baked: spot checks through the real chain.
	checkStr(messages::Messages::get(alchemize.messageClass(), "name"),
	         "alchemize", "Alchemize name");
	checkStr(messages::Messages::get(beacon.messageClass(), "name"),
	         "beacon of returning", "BeaconOfReturning name");
	checkStr(messages::Messages::get(recycle.messageClass(), "inv_title"),
	         "Recycle an item", "Recycle inv_title");
	checkStr(messages::Messages::get(summonElemental.messageClass(),
	                                 "imbue_prompt"),
	         "Imbue an item", "SummonElemental imbue_prompt");
	checkStr(messages::Messages::get(phaseShift.messageClass(), "prompt"),
	         "Choose a target", "TargetedSpell prompt via PhaseShift");
}

// ---------------------------------------------------------------------------
// 2. Spell base
// ---------------------------------------------------------------------------
void testSpellBase() {
	TestEnv env;

	spells::Alchemize alchemize;
	check(alchemize.stackable, "Spell is stackable");
	checkStr(alchemize.defaultAction(), "CAST", "Spell defaults to CAST");
	const spd::ArrayList<spd::String> actions = alchemize.actions(nullptr);
	checkEq(actions.size(), 3, "Spell actions: DROP, THROW, CAST");
	if (actions.size() == 3) {
		checkStr(actions.get(0), "DROP", "action 0 is DROP");
		checkStr(actions.get(1), "THROW", "action 1 is THROW");
		checkStr(actions.get(2), "CAST", "action 2 is CAST (READ-CAST)");
	}
	check(alchemize.isIdentified(), "Spell is always identified");
	check(!alchemize.isUpgradable(), "Spell is never upgradable");

	spells::SummonElemental summon;
	const spd::ArrayList<spd::String> summonActions =
		summon.actions(nullptr);
	checkEq(summonActions.size(), 4, "SummonElemental adds IMBUE");
	if (summonActions.size() == 4) {
		checkStr(summonActions.get(3), "IMBUE", "last action is IMBUE");
	}

	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	installHero(hero);

	const spd::Ref<ProbeSpell> probe = spd::makeRef<ProbeSpell>();
	probe->execute(hero.get(), spd::String(spells::Spell::AC_CAST));
	checkEq(probe->casts, 1, "a spell with no MagicImmune casts");

	buffs::Buff::affect<buffs::MagicImmune>(
		hero, kMagicImmune, buffs::MagicImmune::DURATION);
	check(hero->buff(kMagicImmune) != nullptr, "MagicImmune attached");
	probe->execute(hero.get(), spd::String(spells::Spell::AC_CAST));
	checkEq(probe->casts, 1, "MagicImmune blocks the cast");

	const spd::Ref<buffs::Buff> immune = hero->buff(kMagicImmune);
	immune->detach();
	probe->execute(hero.get(), spd::String(spells::Spell::AC_CAST));
	checkEq(probe->casts, 2, "the cast resumes after MagicImmune is gone");
}

// ---------------------------------------------------------------------------
// 3. TargetedSpell
// ---------------------------------------------------------------------------

int g_targetCell = -1;

void targetAt(spells::TargetedSpell& spell, hero_ns::Hero& hero) {
	(void)hero;
	spell.onCellSelected(g_targetCell);
}

void testTargeted() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	installHero(hero);
	const spd::Ref<TestMob> mob =
		makeMob(env, 4, 4, actors::Char::Alignment::ENEMY);
	mob->state = mob->HUNTING;

	spells::TargetedSpell::setSelectCellHookForTest(&targetAt);

	const spd::Ref<spells::PhaseShift> spell =
		spd::makeRef<spells::PhaseShift>();
	// Keep the talent hook out of the test (it draws RNG and touches talents).
	spell->talentChance = 0.0f;
	spell->setCurrent(hero.get());

	g_targetCell = mob->pos;
	spell->execute(hero.get(), spd::String(spells::Spell::AC_CAST));

	check(mob->buff(kParalysis) != nullptr,
	      "PhaseShift paralyses a non-boss target");
	check(mob->state == mob->WANDERING,
	      "PhaseShift resets a hunting mob to wandering");

	// Remove the mob from the scheduler so the next bolt cannot collide with
	// it after its random teleport (the no-target branch must be reached).
	actors::Actor::remove(mob);

	// A target cell with no char takes Java's no-target branch and still
	// finishes the spell.
	g_targetCell = env.cell(6, 6);
	spell->execute(hero.get(), spd::String(spells::Spell::AC_CAST));
	check(actors::Actor::findChar(env.cell(6, 6)) == nullptr,
	      "no char is created by the no-target branch");
}

// ---------------------------------------------------------------------------
// 4. InventorySpell
// ---------------------------------------------------------------------------

int g_selections = 0;

void countSelection(spells::InventorySpell&) {
	++g_selections;
}

void testInventorySpell() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	installHero(hero);

	spells::InventorySpell::setSelectItemHookForTest(&countSelection);
	g_selections = 0;

	const spd::Ref<ProbeInventorySpell> probe =
		spd::makeRef<ProbeInventorySpell>();
	probe->setCurrent(hero.get());
	probe->talentChance = 0.0f;

	checkStr(probe->textPrompt(), messages::Messages::NO_TEXT_FOUND,
	         "InventorySpell has no inv_title of its own");
	items::Item plain;
	check(probe->itemSelectable(plain),
	      "the default usableOnItem accepts everything");

	probe->execute(hero.get(), spd::String(spells::Spell::AC_CAST));
	checkEq(g_selections, 1, "CAST opens the selector once");

	items::Item target;
	probe->onSelect(&target);
	check(probe->selected == &target,
	      "onSelect dispatches onItemSelected for an InventorySpell");

	probe->selected = nullptr;
	ProbeInventorySpell::clearCurrent();
	probe->onSelect(&target);
	check(probe->selected == nullptr,
	      "onSelect ignores a null curItem (Java's null instanceof)");
}

// ---------------------------------------------------------------------------
// 5. Concrete effects
// ---------------------------------------------------------------------------
void testCurseInfusion() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	installHero(hero);

	const spd::Ref<spells::CurseInfusion> spell =
		spd::makeRef<spells::CurseInfusion>();
	spell->setCurrent(hero.get());

	weapon::melee::Dagger dagger;
	items::wands::Wand wand;
	items::weapon::SpiritBow bow;
	items::Item plain;
	check(spell->usableOnItem(dagger), "CurseInfusion takes a weapon");
	check(spell->usableOnItem(wand), "CurseInfusion takes a wand");
	check(spell->usableOnItem(bow), "CurseInfusion takes the spirit bow");
	check(!spell->usableOnItem(plain),
	      "CurseInfusion refuses a plain non-equipment item");

	check(!plain.cursed, "plain item starts uncursed");
	spell->onItemSelected(plain);
	check(plain.cursed, "CurseInfusion curses the selected item");

	spell->setCurrent(nullptr);
}

void testMagicalInfusion() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	installHero(hero);

	const spd::Ref<spells::MagicalInfusion> spell =
		spd::makeRef<spells::MagicalInfusion>();
	spell->setCurrent(hero.get());

	items::Item target;
	check(spell->usableOnItem(target),
	      "MagicalInfusion takes an upgradable item");
	const int before = spdn::Statistics::upgradesUsed;
	spell->upgradeItem(target);
	checkEq(target.level(), 1, "MagicalInfusion upgrades the item");
	checkEq(spdn::Statistics::upgradesUsed, before + 1,
	        "MagicalInfusion counts the upgrade");

	spells::MagicalInfusion& selector = spell->getSelector();
	check(&selector == spell.get(),
	      "getSelector returns the spell as the selector");

	spells::InventorySpell::setSelectItemHookForTest(&countSelection);
	g_selections = 0;
	spell->reShowSelector();
	checkEq(g_selections, 1, "reShowSelector reopens the selector");
	spells::InventorySpell::setSelectItemHookForTest(nullptr);

	spell->setCurrent(nullptr);
}

void testWildEnergy() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	installHero(hero);

	const spd::Ref<spells::WildEnergy> spell =
		spd::makeRef<spells::WildEnergy>();
	spell->talentChance = 0.0f;
	spell->setCurrent(hero.get());

	mechanics::Ballistica bolt(hero->pos, hero->pos,
	                          mechanics::Ballistica::PROJECTILE);
	spell->affectTarget(bolt, *hero);

	check(hero->buff(kRechargingBuff) != nullptr,
	      "WildEnergy applies Recharging");
	check(hero->buff(kArtifactRechargeBuff) != nullptr,
	      "WildEnergy applies ArtifactRecharge");

	spell->setCurrent(nullptr);
}

void testBeacon() {
	TestEnv env;
	spdn::Dungeon::depth = 3;
	spdn::Dungeon::branch = 0;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	installHero(hero);

	const spd::Ref<spells::BeaconOfReturning> beacon =
		spd::makeRef<spells::BeaconOfReturning>();
	beacon->setCurrent(hero.get());
	beacon->onCast(*hero);

	const spd::Ref<buffs::Buff> tracker = hero->buff(kBeaconTracker);
	check(tracker != nullptr, "onCast sets the beacon tracker");
	if (tracker != nullptr) {
		const spells::BeaconOfReturning::BeaconTracker& t =
			static_cast<spells::BeaconOfReturning::BeaconTracker&>(
				*tracker);
		checkEq(t.returnDepth, 3, "tracker records Dungeon.depth");
		checkEq(t.returnBranch, 0, "tracker records Dungeon.branch");
		checkEq(t.returnPos, hero->pos, "tracker records the hero cell");
	}

	// The legacy fields are described too.
	beacon->returnDepth = 3;
	const std::string desc = beacon->desc().c_str();
	check(desc.find("floor 3") != std::string::npos,
	      "desc names the set floor");

	// WndOptions.onSelect seam: index 0 sets the beacon again.
	beacon->onOptionSelected(0, *hero);
	check(hero->buff(kBeaconTracker) != nullptr,
	      "the set option keeps a tracker attached");

	beacon->setCurrent(nullptr);
}

void testReclaimTrap() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	installHero(hero);

	const spd::Ref<spells::ReclaimTrap> spell =
		spd::makeRef<spells::ReclaimTrap>();
	spell->talentChance = 0.0f;
	spell->setCurrent(hero.get());

	const int cell = env.cell(3, 3);
	const spd::Ref<spells::ReclaimTrap::ReclaimedTrap> stored =
		spd::makeRef<spells::ReclaimTrap::ReclaimedTrap>();
	check(stored->trap == nullptr, "a fresh ReclaimedTrap holds no trap");

	// The trap branch: a visible active AlarmTrap is disarmed and stored.
	const spd::Ref<traps::AlarmTrap> alarm = spd::makeRef<traps::AlarmTrap>();
	alarm->pos = cell;
	alarm->visible = true;
	alarm->active = true;
	env.level->traps.put(cell, alarm);

	mechanics::Ballistica bolt(
		hero->pos, cell, mechanics::Ballistica::PROJECTILE);
	spell->affectTarget(bolt, *hero);

	check(!alarm->active, "the trapped cell's trap is disarmed");	const spd::Ref<buffs::Buff> attached = hero->buff(kReclaimedTrap);
	check(attached != nullptr, "the trap power is attached to the hero");
	if (attached != nullptr) {
		const spells::ReclaimTrap::ReclaimedTrap& r =
			static_cast<spells::ReclaimTrap::ReclaimedTrap&>(*attached);
		check(r.trap != nullptr &&
		          std::string(r.trap->name) == kAlarmTrap,
		      "the stored trap is the AlarmTrap class");
	}

	spell->setCurrent(nullptr);
}

void testSummonElemental() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	installHero(hero);

	const spd::Ref<spells::SummonElemental> spell =
		spd::makeRef<spells::SummonElemental>();
	spell->setCurrent(hero.get());

	checkStr(spell->summonClassName(), kAllyNewBornElemental,
	         "a fresh SummonElemental summons a newborn elemental");

	spd::Ref<potions::PotionOfFrost> frost =
		spd::makeRef<potions::PotionOfFrost>();
	frost->setKnown();
	check(spell->itemSelectable(*frost),
	      "an identified potion of frost is imbueable");

	spd::Ref<weapon::melee::Dagger> dagger =
		spd::makeRef<weapon::melee::Dagger>();
	check(!spell->itemSelectable(*dagger),
	      "a dagger is not imbueable");

	spell->onSelect(frost.get());
	checkStr(spell->summonClassName(), kFrostElemental,
	         "imbuing frost sets the frost elemental");

	// InvisAlly is an AllyBuff: attaching flips the target to ALLY.
	const spd::Ref<TestMob> mob =
		makeMob(env, 4, 4, actors::Char::Alignment::ENEMY);
	const spd::Ref<spells::SummonElemental::InvisAlly> invis =
		spd::makeRef<spells::SummonElemental::InvisAlly>();
	invis->attachTo(*mob);
	check(mob->alignment == actors::Char::Alignment::ALLY,
	      "InvisAlly turns the target into an ally");
	check(mob->buff(kInvisAlly) != nullptr, "InvisAlly is attached");
	invis->fx(true);  // headless: no sprite, nothing to draw
	invis->detach();

	spell->setCurrent(nullptr);
}

void testSimpleSpells() {
	{
		spells::Alchemize alchemize;
		spells::Alchemize other;
		check(!alchemize.itemSelectable(other),
		      "Alchemize cannot target itself");
		potions::PotionOfHealing healing;
		check(alchemize.itemSelectable(healing),
		      "Alchemize takes an item with an energy value");
		alchemize.quantity(8);
		checkEq(alchemize.value(), 20, "Alchemize value at quantity 8");
		checkEq(alchemize.energyVal(), 4,
		        "Alchemize energyVal at quantity 8");
	}
	{
		spells::Recycle recycle;
		potions::PotionOfHealing potion;
		scrolls::ScrollOfIdentify scroll;
		plants::Plant::Seed seed;
		weapon::melee::Dagger dagger;
		items::Item plain;
		check(recycle.usableOnItem(potion), "Recycle takes a potion");
		check(recycle.usableOnItem(scroll), "Recycle takes a scroll");
		check(recycle.usableOnItem(seed), "Recycle takes a seed");
		check(!recycle.usableOnItem(dagger), "Recycle refuses a dagger");
		check(!recycle.usableOnItem(plain), "Recycle refuses a plain item");
		recycle.quantity(12);
		checkEq(recycle.value(), 60, "Recycle value at quantity 12");
		checkEq(recycle.energyVal(), 12,
		        "Recycle energyVal at quantity 12");
	}
	{
		spells::UnstableSpell unstable;
		unstable.quantity(3);
		checkEq(unstable.value(), 120, "UnstableSpell value");
		checkEq(unstable.energyVal(), 24, "UnstableSpell energyVal");
	}
	{
		spells::PhaseShift phase;
		phase.quantity(6);
		checkEq(phase.value(), 60, "PhaseShift value at quantity 6");
		checkEq(phase.energyVal(), 12, "PhaseShift energyVal at quantity 6");
	}
	{
		spells::TelekineticGrab grab;
		grab.quantity(8);
		checkEq(grab.value(), 50, "TelekineticGrab value at quantity 8");
		checkEq(grab.energyVal(), 10,
		        "TelekineticGrab energyVal at quantity 8");
	}
}

void testTelekineticGrab() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	installHero(hero);

	const spd::Ref<spells::TelekineticGrab> spell =
		spd::makeRef<spells::TelekineticGrab>();
	spell->talentChance = 0.0f;
	spell->setCurrent(hero.get());

	const int empty = env.cell(5, 5);
	mechanics::Ballistica bolt(
		hero->pos, empty, mechanics::Ballistica::PROJECTILE);
	spell->affectTarget(bolt, *hero);

	// A non-HEAP heap on the cell takes the "cannot grab" branch (a plain
	// spend) instead of the item loop.
	const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
	heap->type = items::Heap::Type::FOR_SALE;
	heap->pos = empty;
	env.level->heaps.put(empty, heap);
	spell->affectTarget(bolt, *hero);

	spell->setCurrent(nullptr);
}

// ---------------------------------------------------------------------------
// 6. Save format
// ---------------------------------------------------------------------------

spd::Ref<spd::Bundlable> restoreFrom(const spd::Bundle& inner,
                                    const char* name) {
	spd::Bundle copy = inner;
	copy.putString("__className", name);
	spd::Bundle parent;
	parent.putBundle("it", copy);
	return spd::Ref<spd::Bundlable>(parent.get("it"));
}

void testBeaconBundle() {
	spells::BeaconOfReturning beacon;
	beacon.quantity(2);
	beacon.returnDepth = 4;
	beacon.returnBranch = 1;
	beacon.returnPos = 77;

	spd::Bundle bundle;
	beacon.storeInBundle(bundle);
	const std::vector<std::string> want = {
		"quantity", "level",  "levelKnown", "cursed",
		"cursedKnown", "kept_lost", "depth", "branch", "pos"};
	check(bundle.getKeys() == want, "Beacon: Java's save keys and order");

	const spd::Ref<spd::Bundlable> raw = restoreFrom(bundle, kBeacon);
	check(raw != nullptr, "Beacon restores through the registry");
	if (raw != nullptr) {
		spells::BeaconOfReturning& restored =
			static_cast<spells::BeaconOfReturning&>(*raw);
		checkEq(restored.returnDepth, 4, "Beacon: restored depth");
		checkEq(restored.returnBranch, 1, "Beacon: restored branch");
		checkEq(restored.returnPos, 77, "Beacon: restored pos");
		checkEq(restored.quantity(), 2, "Beacon: restored quantity");
	}
}

void testBeaconTrackerBundle() {
	const spd::Ref<spells::BeaconOfReturning::BeaconTracker> tracker =
		spd::makeRef<spells::BeaconOfReturning::BeaconTracker>();
	tracker->returnDepth = 9;
	tracker->returnBranch = 2;
	tracker->returnPos = 123;

	spd::Bundle bundle;
	tracker->storeInBundle(bundle);
	const std::vector<std::string> want = {"time", "id", "depth", "branch",
	                                       "pos"};
	check(bundle.getKeys() == want,
	      "BeaconTracker: Java's save keys and order");

	const spd::Ref<spd::Bundlable> raw = restoreFrom(bundle, kBeaconTracker);
	check(raw != nullptr, "BeaconTracker restores through the registry");
	if (raw != nullptr) {
		const spells::BeaconOfReturning::BeaconTracker& restored =
			static_cast<spells::BeaconOfReturning::BeaconTracker&>(*raw);
		checkEq(restored.returnDepth, 9, "BeaconTracker: restored depth");
		checkEq(restored.returnBranch, 2, "BeaconTracker: restored branch");
		checkEq(restored.returnPos, 123, "BeaconTracker: restored pos");
	}
}

void testReclaimedTrapBundle() {
	const spd::Ref<spells::ReclaimTrap::ReclaimedTrap> buff =
		spd::makeRef<spells::ReclaimTrap::ReclaimedTrap>();
	buff->trap = spd::findClass(kAlarmTrap);
	check(buff->trap != nullptr, "AlarmTrap is a registered class");

	spd::Bundle bundle;
	buff->storeInBundle(bundle);
	const std::vector<std::string> want = {"time", "id", "trap"};
	check(bundle.getKeys() == want,
	      "ReclaimedTrap: Java's save keys and order");
	checkStr(spd::String(bundle.getString("trap")),
	         "class com.shatteredpixel.shatteredpixeldungeon.levels.traps."
	         "AlarmTrap",
	         "ReclaimedTrap stores Java's Class spelling");

	const spd::Ref<spd::Bundlable> raw = restoreFrom(bundle, kReclaimedTrap);
	check(raw != nullptr, "ReclaimedTrap restores through the registry");
	if (raw != nullptr) {
		const spells::ReclaimTrap::ReclaimedTrap& restored =
			static_cast<spells::ReclaimTrap::ReclaimedTrap&>(*raw);
		check(restored.trap != nullptr &&
		          std::string(restored.trap->name) == kAlarmTrap,
		      "ReclaimedTrap: restored trap class");
	}
}

void testSummonElementalBundle() {
	const spd::Ref<spells::SummonElemental> summon =
		spd::makeRef<spells::SummonElemental>();
	summon->quantity(2);

	spd::Bundle bundle;
	summon->storeInBundle(bundle);
	const std::vector<std::string> want = {
		"quantity", "level", "levelKnown", "cursed",
		"cursedKnown", "kept_lost", "summon_class"};
	check(bundle.getKeys() == want,
	      "SummonElemental: Java's save keys and order");
	checkStr(spd::String(bundle.getString("summon_class")),
	         "class com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	         "Elemental$AllyNewBornElemental",
	         "SummonElemental stores Java's Class spelling");

	const spd::Ref<spd::Bundlable> raw =
		restoreFrom(bundle, kSummonElemental);
	check(raw != nullptr, "SummonElemental restores through the registry");
	if (raw != nullptr) {
		const spells::SummonElemental& restored =
			static_cast<spells::SummonElemental&>(*raw);
		checkStr(restored.summonClassName(), kAllyNewBornElemental,
		         "SummonElemental: restored summon class");
		checkEq(restored.quantity(), 2,
		        "SummonElemental: restored quantity");
	}
}

}  // namespace

int main() {
	// spd_core is a STATIC library: a TU that only registers classes at
	// static-init time is dropped unless something references it. Constructing
	// one object of each class pulls every spell TU into the link.
	{
		spells::Alchemize alchemizeAnchor;
		spells::BeaconOfReturning beaconAnchor;
		spells::CurseInfusion curseInfusionAnchor;
		spells::MagicalInfusion magicalInfusionAnchor;
		spells::PhaseShift phaseShiftAnchor;
		spells::ReclaimTrap reclaimTrapAnchor;
		spells::Recycle recycleAnchor;
		spells::SummonElemental summonElementalAnchor;
		spells::TelekineticGrab telekineticGrabAnchor;
		spells::UnstableSpell unstableSpellAnchor;
		spells::WildEnergy wildEnergyAnchor;
		spells::BeaconOfReturning::BeaconTracker beaconTrackerAnchor;
		spells::ReclaimTrap::ReclaimedTrap reclaimedTrapAnchor;
		spells::SummonElemental::InvisAlly invisAllyAnchor;
		(void)alchemizeAnchor;
		(void)beaconAnchor;
		(void)curseInfusionAnchor;
		(void)magicalInfusionAnchor;
		(void)phaseShiftAnchor;
		(void)reclaimTrapAnchor;
		(void)recycleAnchor;
		(void)summonElementalAnchor;
		(void)telekineticGrabAnchor;
		(void)unstableSpellAnchor;
		(void)wildEnergyAnchor;
		(void)beaconTrackerAnchor;
		(void)reclaimedTrapAnchor;
		(void)invisAllyAnchor;
	}

	testIdentity();
	testSpellBase();
	testTargeted();
	testInventorySpell();
	testCurseInfusion();
	testMagicalInfusion();
	testWildEnergy();
	testBeacon();
	testReclaimTrap();
	testSummonElemental();
	testSimpleSpells();
	testTelekineticGrab();
	testBeaconBundle();
	testBeaconTrackerBundle();
	testReclaimedTrapBundle();
	testSummonElementalBundle();

	if (g_failures == 0) {
		std::printf("test_wave30_spells: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave30_spells: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
