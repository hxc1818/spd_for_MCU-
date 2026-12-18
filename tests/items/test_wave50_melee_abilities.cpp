// Wave 50 lane B tests: the MeleeWeapon ability hooks.
//
// WHAT THIS PINS
//  1. Hook order on a real Sickle harvest: beforeAbilityUsed runs first,
//     afterAbilityUsed last. beforeAbilityUsed borrows the weapon as
//     belongings.abilityWeapon and drains one Charger charge (charges 2 -> 1);
//     afterAbilityUsed returns the weapon (abilityWeapon == null). A second
//     harvest drains the last charge (1 -> 0), and a third leaves
//     partialCharge at -1 exactly like Java's while loop.
//  2. The kill tail (MeleeWeapon::onAbilityKill): an ENEMY kill with LETHAL
//     HASTE attaches GreaterHaste for 2 + 2*points turns, an ally kill does
//     nothing, and a hero without the talent gets no buff.
//  3. A full harvest flow with every afterAbilityUsed branch live:
//     Aggressive Barrier (duelist at half HP gets a 1+2*points shield),
//     Precise Assault (the tracker is prolonged by cooldown()+4), Varied
//     Charge (a tracker naming another weapon is consumed for 1/6 charge),
//     Combined Lethality (a fresh tracker remembers this weapon), Combined
//     Energy (a monk-used tracker pays out MonkEnergy) and Counter Ability
//     (the charger gains 0.375 and the tracker detaches).
//
// SEAMS (documented, not exercised here)
//  * The test weapon overrides damageRoll/proc with fixed values so the
//    harvest bookkeeping around the attack is the only thing under test
//    (Weapon::proc is real since Wave 52, but its full combat path is pinned
//    by tests/items/test_wave52_cast_proc.cpp).
//  * The hero has no sprite: the Aggressive Barrier floating text is skipped.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/GreaterHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MonkEnergy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sickle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkInt(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	if ((diff < 0 ? -diff : diff) > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

}  // namespace

// ---------------------------------------------------------------------------
// Test doubles, inside the real namespaces. Every name carries a test-only
// Wave50 prefix so nothing can collide with a production class.
// ---------------------------------------------------------------------------

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {

class Wave50TestLevel : public Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave50.TestLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

}  // namespace levels

namespace actors {

// A bare Char for the harvest target.
class Wave50TestChar : public Char {
public:
	bool act() override { return false; }
	const char* javaClassName() const override {
		return "com.spdtest.wave50.TestChar";
	}
};

}  // namespace actors

namespace items {
namespace weapon {
namespace melee {

// A real Sickle that records the hook order and fixes the two weapon methods
// whose combat rolls are out of scope here (see the header note).
class Wave50RecordingSickle : public Sickle {
public:
	std::vector<std::string> events;
	int fixedDamage = 6;

	void beforeAbilityUsed(actors::hero::Hero* hero,
	                       actors::Char* target) override {
		events.push_back("before");
		Sickle::beforeAbilityUsed(hero, target);
	}

	void afterAbilityUsed(actors::hero::Hero* hero) override {
		events.push_back("after");
		Sickle::afterAbilityUsed(hero);
	}

	int damageRoll(actors::Char* owner) override {
		(void)owner;
		return fixedDamage;
	}

	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override {
		(void)attacker;
		(void)defender;
		return damage;
	}
};

}  // namespace melee
}  // namespace weapon
}  // namespace items

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace melee = items::weapon::melee;
namespace talent = heroes::talent;

using actors::Char;
using actors::Wave50TestChar;
using melee::Wave50RecordingSickle;

const char* const kCharger = "com.shatteredpixel.shatteredpixeldungeon."
                             "items.weapon.melee.MeleeWeapon$Charger";
const char* const kHarvestBleedTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sickle$HarvestBleedTracker";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kGreaterHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.GreaterHaste";
const char* const kMonkEnergy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy";
const char* const kPreciseAssault =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"PreciseAssaultTracker";
const char* const kVariedCharge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"VariedChargeTracker";
const char* const kCombinedLethality =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CombinedLethalityAbilityTracker";
const char* const kCombinedEnergy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CombinedEnergyAbilityTracker";
const char* const kCounterAbility =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CounterAbilityTacker";

// The 7x7 world: interior cells only, heroFOV all dark until a case lights a
// cell.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<heroes::Hero> oldHero;
	int32_t oldDepth;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level),
	      oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::depth = 1;
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::depth = oldDepth;
	}
};

actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

spd::Ref<levels::Wave50TestLevel> installLevel() {
	const spd::Ref<levels::Wave50TestLevel> level =
		spd::makeRef<levels::Wave50TestLevel>();
	level->setSize(7, 7);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

spd::Ref<heroes::Hero> makeHero(int hp = 40, int ht = 40) {
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->pos = 24;
	hero->HP = hp;
	hero->HT = ht;
	spdn::Dungeon::hero = hero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	return hero;
}

spd::Ref<Wave50TestChar> addEnemy(int pos, int hp = 100) {
	const spd::Ref<Wave50TestChar> enemy = spd::makeRef<Wave50TestChar>();
	enemy->pos = pos;
	enemy->HP = hp;
	enemy->HT = hp;
	actors::Actor::add(enemy);
	return enemy;
}

void learnTalent(const spd::Ref<heroes::Hero>& hero, heroes::Talent t,
                 int points) {
	if (hero->talents.isEmpty()) {
		hero->talents.add(spd::LinkedHashMap<heroes::Talent, int32_t>());
	}
	hero->talents.get(0).put(t, points);
}

// ---------------------------------------------------------------------------
// 1. Hook order and the charger drain on a plain harvest.
// ---------------------------------------------------------------------------
void testHookOrderAndCharge() {
	WorldScope world;
	const spd::Ref<levels::Wave50TestLevel> level = installLevel();
	(void)level;
	const spd::Ref<heroes::Hero> hero = makeHero();
	const spd::Ref<Wave50TestChar> enemy = addEnemy(25);
	spdn::Dungeon::level->heroFOV[25] = 1;

	const spd::Ref<Wave50RecordingSickle> wep =
		spd::makeRef<Wave50RecordingSickle>();

	melee::Sickle::harvestAbility(hero.get(), 25, 0.0f, 5, *wep);

	checkInt(static_cast<long long>(wep->events.size()), 2,
	         "harvest records exactly two hook events");
	if (wep->events.size() == 2) {
		check(wep->events[0] == "before", "beforeAbilityUsed runs first");
		check(wep->events[1] == "after", "afterAbilityUsed runs last");
	}

	const spd::Ref<buffs::Buff> chargerBuff = hero->buff(kCharger);
	check(chargerBuff != nullptr, "beforeAbilityUsed attaches the Charger");
	if (chargerBuff != nullptr) {
		auto* const charger =
			static_cast<melee::MeleeWeapon::Charger*>(chargerBuff.get());
		checkInt(charger->charges, 1,
		         "one harvest drains one Charger charge (2 -> 1)");
		checkNear(charger->partialCharge, 0.0f,
		          "the drained charge leaves no partial charge");
	}

	check(hero->belongings.abilityWeapon == nullptr,
	      "afterAbilityUsed returns the borrowed ability weapon");
	check(hero->buff(kHarvestBleedTracker) == nullptr,
	      "the harvest tracker is consumed by the bleed conversion");
	check(enemy->buff(kBleeding) != nullptr,
	      "the harvest hit lands as Bleeding");

	// A second harvest drains the last charge; a third leaves the partial
	// charge negative, exactly like Java's while loop with charges == 0.
	melee::Sickle::harvestAbility(hero.get(), 25, 0.0f, 5, *wep);
	checkInt(static_cast<melee::MeleeWeapon::Charger*>(chargerBuff.get())
	             ->charges,
	         0, "a second harvest drains the last charge (1 -> 0)");
	melee::Sickle::harvestAbility(hero.get(), 25, 0.0f, 5, *wep);
	checkNear(static_cast<melee::MeleeWeapon::Charger*>(chargerBuff.get())
	              ->partialCharge,
	          -1.0f,
	          "with no charges left the partial charge stays at -1");
}

// ---------------------------------------------------------------------------
// 2. The kill tail.
// ---------------------------------------------------------------------------
void testKillTail() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = makeHero();
	const spd::Ref<Wave50TestChar> enemy = addEnemy(25);
	enemy->alignment = Char::Alignment::ENEMY;

	// No talent: no Greater Haste.
	melee::MeleeWeapon::onAbilityKill(hero.get(), enemy.get());
	check(hero->buff(kGreaterHaste) == nullptr,
	      "without LETHAL HASTE the kill tail does nothing");

	learnTalent(hero, heroes::Talent::LETHAL_HASTE, 1);
	melee::MeleeWeapon::onAbilityKill(hero.get(), enemy.get());
	const spd::Ref<buffs::Buff> haste = hero->buff(kGreaterHaste);
	check(haste != nullptr, "an enemy kill with LETHAL HASTE 1 grants haste");
	if (haste != nullptr) {
		check(static_cast<buffs::GreaterHaste*>(haste.get())
		          ->iconTextDisplay()
		          .equals("4"),
		      "LETHAL HASTE 1 is 4 turns of Greater Haste");
	}

	learnTalent(hero, heroes::Talent::LETHAL_HASTE, 2);
	melee::MeleeWeapon::onAbilityKill(hero.get(), enemy.get());
	check(hero->buff(kGreaterHaste) != nullptr,
	      "the existing haste buff is reused");
	if (hero->buff(kGreaterHaste) != nullptr) {
		check(static_cast<buffs::GreaterHaste*>(
		          hero->buff(kGreaterHaste).get())
		          ->iconTextDisplay()
		          .equals("6"),
		      "LETHAL HASTE 2 is 6 turns of Greater Haste");
	}

	// An ally is not a kill for the tail: the buff keeps its old duration.
	enemy->alignment = Char::Alignment::ALLY;
	melee::MeleeWeapon::onAbilityKill(hero.get(), enemy.get());
	check(static_cast<buffs::GreaterHaste*>(
	          hero->buff(kGreaterHaste).get())
	          ->iconTextDisplay()
	          .equals("6"),
	      "an ally kill does not refresh Greater Haste");
}

// ---------------------------------------------------------------------------
// 3. The full harvest flow with every afterAbilityUsed branch.
// ---------------------------------------------------------------------------
void testFullHarvestFlow() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = makeHero(5, 10);
	hero->heroClass = heroes::HeroClass::DUELIST;
	const spd::Ref<Wave50TestChar> enemy = addEnemy(25);
	spdn::Dungeon::level->heroFOV[25] = 1;

	learnTalent(hero, heroes::Talent::AGGRESSIVE_BARRIER, 1);
	learnTalent(hero, heroes::Talent::PRECISE_ASSAULT, 1);
	learnTalent(hero, heroes::Talent::VARIED_CHARGE, 1);
	learnTalent(hero, heroes::Talent::COMBINED_LETHALITY, 1);
	learnTalent(hero, heroes::Talent::COMBINED_ENERGY, 1);
	learnTalent(hero, heroes::Talent::COUNTER_ABILITY, 1);

	// Seeds: a varied-charge tracker that names a different weapon (so the
	// payout branch runs), a monk-used combined-energy tracker, and a counter
	// ability tracker.
	buffs::Buff::affect<talent::VariedChargeTracker>(hero, kVariedCharge)
		->weapon = spd::findClass(kBarrier);
	const spd::Ref<talent::CombinedEnergyAbilityTracker> energyTracker =
		buffs::Buff::affect<talent::CombinedEnergyAbilityTracker>(
			hero, kCombinedEnergy);
	energyTracker->monkAbilused = true;
	buffs::Buff::affect<talent::CounterAbilityTacker>(hero, kCounterAbility);

	const spd::Ref<Wave50RecordingSickle> wep =
		spd::makeRef<Wave50RecordingSickle>();

	// Static-library anchor (MeleeWeapon's kLink* pattern): the Barrier calls
	// are all virtual, so nothing else in this binary would reference
	// Barrier's TU and the linker would drop its SPD_REGISTER_CLASS
	// initializer.
	const spd::Ref<buffs::Barrier> barrierAnchor =
		spd::makeRef<buffs::Barrier>();
	(void)barrierAnchor;

	melee::Sickle::harvestAbility(hero.get(), 25, 0.0f, 5, *wep);

	// Aggressive Barrier: 1 + 2*1 shield at exactly half HP.
	const spd::Ref<buffs::Buff> barrier = hero->buff(kBarrier);
	check(barrier != nullptr, "Aggressive Barrier attaches a Barrier");
	if (barrier != nullptr) {
		checkInt(static_cast<buffs::Barrier*>(barrier.get())->shielding(), 3,
		         "Aggressive Barrier 1 shields 1 + 2*1");
	}

	// Precise Assault: prolonged by the hero's cooldown + 4. The hero's own
	// cooldown is measured after the test's attack, so compare against it
	// rather than a constant.
	const spd::Ref<buffs::Buff> precise = hero->buff(kPreciseAssault);
	check(precise != nullptr, "Precise Assault prolongs its tracker");
	if (precise != nullptr) {
		checkNear(precise->cooldown(), hero->cooldown() + 4.0f,
		          "the tracker is prolonged by cooldown()+4");
	}

	// Varied Charge: the other-weapon tracker is consumed for 1/6 charge.
	check(hero->buff(kVariedCharge) == nullptr,
	      "Varied Charge consumes the mismatched tracker");
	const spd::Ref<buffs::Buff> chargerBuff = hero->buff(kCharger);
	check(chargerBuff != nullptr, "the harvest attached the Charger");
	if (chargerBuff != nullptr) {
		auto* const charger =
			static_cast<melee::MeleeWeapon::Charger*>(chargerBuff.get());
		checkInt(charger->charges, 1,
		         "the harvest drained one charge (2 -> 1)");
		checkNear(charger->partialCharge, 1.0f / 6.0f + 0.375f,
		          "Varied Charge 1 (1/6) and Counter Ability (0.375) "
		          "both fed the charger");
	}

	// Combined Lethality: a fresh tracker remembers this weapon.
	const spd::Ref<buffs::Buff> lethality = hero->buff(kCombinedLethality);
	check(lethality != nullptr,
	      "Combined Lethality attaches its ability tracker");
	if (lethality != nullptr) {
		check(static_cast<talent::CombinedLethalityAbilityTracker*>(
		          lethality.get())
		              ->weapon.get() == wep.get(),
		      "the tracker remembers the weapon that paid out");
	}

	// Combined Energy: the monk-used tracker is paid out and detached.
	check(hero->buff(kCombinedEnergy) == nullptr,
	      "Combined Energy consumes its tracker");
	const spd::Ref<buffs::Buff> monk = hero->buff(kMonkEnergy);
	check(monk != nullptr, "Combined Energy attaches MonkEnergy");
	if (monk != nullptr) {
		checkNear(static_cast<buffs::MonkEnergy*>(monk.get())->energy, 1.0f,
		          "processCombinedEnergy adds one energy");
	}

	// Counter Ability: the tracker is consumed and detached.
	check(hero->buff(kCounterAbility) == nullptr,
	      "Counter Ability detaches its tracker");
}

}  // namespace

int main() {
	testHookOrderAndCharge();
	testKillTail();
	testFullHarvestFlow();

	if (g_failures == 0) {
		std::printf("test_wave50_melee_abilities: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave50_melee_abilities: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
