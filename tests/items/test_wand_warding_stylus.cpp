// Unit tests for the hand-ported WandOfWarding / Ward / WardSentry and Stylus
// (src/game/.../items/wands/WandOfWarding.{h,cpp}, items/Stylus.{h,cpp}).
//
// WHAT THIS PINS
//   1. WandOfWarding construction (targeting off) and collisionProperties()
//      (fog -> PROJECTILE, visible -> STOP_TARGET, cursed -> Wand's bolt);
//   2. the ward-energy budget in tryToZap(): a charger-owned wand sustains
//      2+level energy, an existing ward spends its tier, and the two refusal
//      branches;
//   3. onZap(Ballistica): a new Ward is placed and occupied, a second zap
//      upgrades it, a full budget heals it instead, and a blocked location is
//      pressed without spawning anything;
//   4. Ward tiering 1..6: HP/HT and viewDistance at every step, the heal table
//      (tier 2..6 and the cap), and the tier-3 death teardown;
//   5. Ward combat: canAttack() through the magic bolt, doAttack()'s
//      non-visible instant zap, the self-damage tiers, defenseSkill()/drRoll();
//   6. Ward/WardSentry identity, the registry, and Bundle round-trips for the
//      wand and the ward;
//   7. Stylus: construction, actions, value, identity and the inscribe()
//      pre-check/tail split (a probe observes the unported glyph roll).
//
// All maps are 9x9 open floors and every actor stands on an interior cell.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Stylus.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfWarding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace wands = spdn::items::wands;
namespace actors = spdn::actors;
namespace hero_ns = actors::hero;
namespace levels = spdn::levels;
namespace mechanics = spdn::mechanics;
namespace items = spdn::items;
namespace armor_ns = items::armor;
namespace watabou = spd::game::com::watabou::utils;

const char* const kWandWarding =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfWarding";
const char* const kWard =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfWarding$Ward";
const char* const kWardSentry =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfWarding$Ward$WardSentry";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kStylus =
	"com.shatteredpixel.shatteredpixeldungeon.items.Stylus";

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

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: a w x h open floor. Duplicated from the other
// suites because check_includes forbids `../` includes.
class WardingTestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.WardingTestLevel";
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

// A plain Ref-owned Char so Actor.findChar()/Buff targets exist.
class TestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.WardingTestChar";
	}
	bool act() override { return false; }
};

// Item::curUser/curItem are protected statics (Item.h); this local subclass
// exposes setters for test setup without touching Item.h.
class ItemAccess : public items::Item {
public:
	static void setCurUser(hero_ns::Hero* hero) { curUser = hero; }
	static void setCurItem(const spd::Ref<items::Item>& item) { curItem = item; }
};

int g_observeCalls = 0;
void observeHook() { ++g_observeCalls; }

struct ObserveScope {
	ObserveScope() { spdn::Dungeon::setObserveHookForTest(&observeHook); }
	~ObserveScope() { spdn::Dungeon::setObserveHookForTest(nullptr); }
	ObserveScope(const ObserveScope&) = delete;
	ObserveScope& operator=(const ObserveScope&) = delete;
};

actors::Char* g_heroChar = nullptr;
actors::Char* heroCharProvider() { return g_heroChar; }

spd::Ref<WardingTestLevel> g_level;

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::depth = 1;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::setObserveHookForTest(nullptr);
	ItemAccess::setCurUser(nullptr);
	ItemAccess::setCurItem(nullptr);
	g_heroChar = nullptr;
	g_observeCalls = 0;
	g_level = nullptr;
	watabou::Random::resetGenerators();
}

spd::Ref<WardingTestLevel> makeOpenLevel(int w, int h) {
	const spd::Ref<WardingTestLevel> level =
		spd::makeRef<WardingTestLevel>();
	level->open(w, h);
	spdn::Dungeon::level = level;
	return level;
}

int cell(int x, int y) { return x + y * 9; }

spd::Ref<hero_ns::Hero> installHero(int32_t lvl) {
	const spd::Ref<hero_ns::Hero> hero =
		spd::makeRef<hero_ns::Hero>();
	hero->lvl = lvl;
	spdn::Dungeon::hero = hero;
	g_heroChar = hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroCharProvider);
	return hero;
}

// Exposes the wand's protected surface and supplies buffedLvl() without the
// unported hero gear (the WandOfRegrowth test's probe convention).
class WardingProbe : public wands::WandOfWarding {
public:
	int buffedLvl() override { return level(); }
};

// The Ward is concrete; the test drives it through its public surface.

class CurseGlyph : public armor_ns::Armor::Glyph {
public:
	int proc(armor_ns::Armor& armor, actors::Char& attacker,
	         actors::Char& defender, int damage) override {
		(void)armor;
		(void)attacker;
		(void)defender;
		(void)damage;
		return 0;
	}
	bool curse() override { return true; }
	void storeInBundle(spd::Bundle& bundle) const override { (void)bundle; }
	void restoreFromBundle(spd::Bundle& bundle) override { (void)bundle; }
	const char* javaClassName() const override {
		return "com.spdtest.items.CurseGlyph";
	}
};

// Observes Stylus's unported glyph-roll tail without touching Armor.
class StylusProbe : public items::Stylus {
public:
	int glyphCalls = 0;
	void inscribeGlyph(armor_ns::Armor& armor) override {
		(void)armor;
		++glyphCalls;
	}
};

bool containsAction(const spd::ArrayList<spd::String>& actions,
                    const char* action) {
	for (const spd::String& a : actions) {
		if (a.equals(action)) {
			return true;
		}
	}
	return false;
}

spd::Ref<wands::WandOfWarding::Ward> findWard(levels::Level& level) {
	for (const spd::Ref<actors::mobs::Mob>& mob : level.mobs) {
		if (std::strcmp(mob->javaClassName(), kWard) == 0 ||
		    std::strcmp(mob->javaClassName(), kWardSentry) == 0) {
			return std::static_pointer_cast<wands::WandOfWarding::Ward>(
				mob);
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// WandOfWarding
// ---------------------------------------------------------------------------

void testConstruction() {
	resetWorld();
	makeOpenLevel(9, 9);
	const spd::Ref<WardingProbe> w = spd::makeRef<WardingProbe>();
	checkEq(w->maxCharges, 2, "Wand's base maxCharges");
	checkEq(w->curCharges, 2, "curCharges = maxCharges");
	checkEq(w->chargesPerCast(), 1, "base chargesPerCast");
	checkEq(w->initialCharges(), 2, "base initialCharges");
	check(!w->usesTargeting, "WandOfWarding turns targeting off");
	checkEq(w->image_, spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::WAND_WARDING, "image is WAND_WARDING");
	check(w->defaultAction().equals(wands::Wand::AC_ZAP),
	      "default action is ZAP");
	check(w->bones, "bones");
	check(w->wardAvailable, "a fresh wand has a ward slot available");
}

void testCollisionProperties() {
	resetWorld();
	const spd::Ref<WardingTestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<WardingProbe> w = spd::makeRef<WardingProbe>();

	checkEq(w->collisionProperties(cell(3, 3)),
	        mechanics::Ballistica::PROJECTILE, "fog -> PROJECTILE");
	level->heroFOV[static_cast<size_t>(cell(3, 3))] = 1;
	checkEq(w->collisionProperties(cell(3, 3)),
	        mechanics::Ballistica::STOP_TARGET,
	        "visible -> STOP_TARGET");
	w->cursed = true;
	checkEq(w->collisionProperties(cell(3, 3)),
	        mechanics::Ballistica::MAGIC_BOLT,
	        "cursed -> Wand's magic bolt");
}

void testStatsText() {
	resetWorld();
	const spd::Ref<WardingProbe> w = spd::makeRef<WardingProbe>();
	check(w->upgradeStat1(0).equals("2-8"), "upgradeStat1(0) = 2-8");
	check(w->upgradeStat1(2).equals("4-16"), "upgradeStat1(2) = 4-16");
	check(w->upgradeStat2(0).equals("2"), "upgradeStat2(0) = 2");
	check(w->upgradeStat2(3).equals("5"), "upgradeStat2(3) = 5");

	w->level(3);
	w->levelKnown = false;
	check(w->statsDesc().equals(spdn::messages::Messages::get(
	          w->messageClass(), "stats_desc", 2)),
	      "unknown level shows the +0 energy");
	w->levelKnown = true;
	check(w->statsDesc().equals(spdn::messages::Messages::get(
	          w->messageClass(), "stats_desc", 5)),
	      "known level shows level()+2 energy");
}

void testTryToZap() {
	resetWorld();
	makeOpenLevel(9, 9);
	const spd::Ref<hero_ns::Hero> hero = installHero(1);
	ItemAccess::setCurUser(hero.get());

	const spd::Ref<WardingProbe> w = spd::makeRef<WardingProbe>();
	w->curCharges = 5;

	// No charger: the budget is 0.
	check(!w->tryToZap(hero.get(), cell(4, 4)),
	      "no charger -> no ward budget");
	check(!w->wardAvailable, "the budget refusal marks no ward available");

	// A charger-owned wand in the hero's belongings sustains 2+level.
	w->charger = spd::makeRef<wands::Wand::Charger>(*w);
	check(w->charger->attachTo(*hero), "the charger attaches to the hero");
	hero->belongings.backpack.items.add(w);
	check(w->tryToZap(hero.get(), cell(4, 4)),
	      "one charger sustains a first ward");
	check(w->wardAvailable, "a first ward fits the budget");

	// An existing ward spends its tier from the budget.
	const spd::Ref<wands::WandOfWarding::Ward> ward =
		spd::makeRef<wands::WandOfWarding::Ward>();
	ward->pos = cell(2, 2);
	ward->tier = 3;
	actors::Actor::add(ward);
	check(!w->tryToZap(hero.get(), ward->pos),
	      "a tier-3 ward cannot be upgraded at the budget limit");
	check(!w->wardAvailable, "the ward energy reached the budget");
	ward->tier = 4;
	check(w->tryToZap(hero.get(), ward->pos),
	      "a sentry can still be upgraded at the budget limit");

	w->charger->detach();
	w->charger = nullptr;
}

void testOnZap() {
	resetWorld();
	const spd::Ref<WardingTestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<WardingProbe> w = spd::makeRef<WardingProbe>();
	w->level(0);
	w->wardAvailable = true;

	const mechanics::Ballistica bolt(cell(2, 4), cell(4, 4),
	                                 mechanics::Ballistica::STOP_TARGET);
	checkEq(*bolt.collisionPos, cell(4, 4), "the bolt stops at the target");

	w->onZap(bolt);
	const spd::Ref<wands::WandOfWarding::Ward> ward = findWard(*level);
	check(ward != nullptr, "onZap places a Ward");
	if (ward == nullptr) {
		return;
	}
	checkEq(ward->tier, 1, "a new ward starts at tier 1");
	checkEq(ward->wandLevel, 0, "the ward inherits the wand level");
	checkEq(ward->pos, cell(4, 4), "the ward stands on the target");
	checkEq(ward->viewDistance, 4, "tier 1 view distance");
	check(level->passable[static_cast<size_t>(cell(4, 4))] != 0,
	      "the target is passable");
	check(level->mobs.size() == 1, "exactly one mob on the level");

	// The test world has no GameScene, so GameScene.add's Actor.addDelayed is
	// not run; add the ward the way the scheduler would.
	actors::Actor::add(ward);

	w->onZap(bolt);
	checkEq(ward->tier, 2, "a second zap upgrades the ward");
	checkEq(ward->viewDistance, 5, "tier 2 view distance");

	w->wardAvailable = false;
	ward->totalZaps = 3;
	w->onZap(bolt);
	checkEq(ward->totalZaps, 2, "a full budget heals the ward instead");

	// Two chars in a line: the retarget cell is occupied too -> bad location.
	const spd::Ref<TestChar> blockerA = spd::makeRef<TestChar>();
	blockerA->pos = cell(5, 6);
	actors::Actor::add(blockerA);
	const spd::Ref<TestChar> blockerB = spd::makeRef<TestChar>();
	blockerB->pos = cell(6, 6);
	actors::Actor::add(blockerB);
	checkEq(level->mobs.size(), 1, "no extra ward yet");
	const mechanics::Ballistica blocked(cell(4, 6), cell(6, 6),
	                                    mechanics::Ballistica::STOP_TARGET);
	w->onZap(blocked);
	checkEq(level->mobs.size(), 1, "a blocked location places no ward");
}

// ---------------------------------------------------------------------------
// Ward
// ---------------------------------------------------------------------------

void testWardTiering() {
	resetWorld();
	makeOpenLevel(9, 9);
	const spd::Ref<wands::WandOfWarding::Ward> ward =
		spd::makeRef<wands::WandOfWarding::Ward>();

	checkEq(ward->tier, 1, "tier starts at 1");
	checkEq(ward->wandLevel, 1, "wand level starts at 1");
	checkEq(ward->totalZaps, 0, "zap count starts at 0");
	checkEq(ward->viewDistance, 4, "view distance starts at 4");
	checkEq(ward->HP, 1, "NPC HP");
	checkEq(ward->HT, 1, "NPC HT");
	check(ward->alignment == actors::Char::Alignment::ALLY,
	      "the ward is an ally");
	check(ward->properties().contains(actors::Char::Property::IMMOVABLE),
	      "the ward is IMMOVABLE");
	check(ward->properties().contains(actors::Char::Property::INORGANIC),
	      "the ward is INORGANIC");

	ward->upgrade(0);
	checkEq(ward->tier, 2, "tier 2");
	checkEq(ward->viewDistance, 5, "tier 2 view");

	ward->upgrade(0);
	checkEq(ward->tier, 3, "tier 3");
	checkEq(ward->viewDistance, 6, "tier 3 view");

	ward->upgrade(0);
	checkEq(ward->tier, 4, "tier 4 (sentry)");
	checkEq(ward->viewDistance, 7, "tier 4 view");
	checkEq(ward->HT, 35, "tier 3 set HT 35 before the bump");
	checkEq(ward->HP, 35, "tier 3 HP = 15 + (5-zaps)*4");

	ward->upgrade(0);
	checkEq(ward->tier, 5, "tier 5");
	checkEq(ward->HT, 54, "tier 4 HT 54");
	checkEq(ward->HP, 54, "tier 4 HP +19");

	ward->upgrade(0);
	checkEq(ward->tier, 6, "tier 6");
	checkEq(ward->HT, 84, "tier 5 HT 84");
	checkEq(ward->HP, 84, "tier 5 HP +30");
	checkEq(ward->viewDistance, 9, "tier 6 view");

	ward->upgrade(0);
	checkEq(ward->tier, 6, "tier 6 does not grow further");
	checkEq(ward->wandLevel, 1, "a lower wand level never lowers the ward's");
}

void testWardHealing() {
	resetWorld();
	makeOpenLevel(9, 9);
	const spd::Ref<wands::WandOfWarding::Ward> ward =
		spd::makeRef<wands::WandOfWarding::Ward>();

	// Tier 1: the default branch returns without changing anything.
	ward->totalZaps = 4;
	ward->wandHeal(2);
	checkEq(ward->totalZaps, 4, "tier 1 does not heal");
	checkEq(ward->wandLevel, 2, "the wand level is still recorded");

	// Tier 2: one zap restored.
	ward->tier = 2;
	ward->totalZaps = 3;
	ward->wandHeal(0);
	checkEq(ward->totalZaps, 2, "tier 2 heals one zap");
	ward->wandHeal(0, 3.0f);
	checkEq(ward->totalZaps, 0, "heal factor multiplies and clamps at 0");

	// Tier 3: a random 1..2.
	ward->tier = 3;
	ward->totalZaps = 5;
	watabou::Random::pushGenerator(0x5eed0003);
	ward->wandHeal(0);
	watabou::Random::popGenerator();
	check(ward->totalZaps >= 3 && ward->totalZaps <= 4,
	      "tier 3 heals 1 or 2");

	// Tier 4..6: exact amounts on HP, capped by HT.
	ward->tier = 4;
	ward->HT = 54;
	ward->HP = 10;
	ward->wandHeal(0);
	checkEq(ward->HP, 19, "tier 4 heals 9");

	ward->tier = 5;
	ward->HT = 84;
	ward->HP = 10;
	ward->wandHeal(0);
	checkEq(ward->HP, 22, "tier 5 heals 12");

	ward->tier = 6;
	ward->HT = 84;
	ward->HP = 10;
	ward->wandHeal(0);
	checkEq(ward->HP, 26, "tier 6 heals 16");

	ward->HP = 80;
	ward->wandHeal(0);
	checkEq(ward->HP, 84, "healing caps at HT");
}

void testWardZap() {
	resetWorld();
	const spd::Ref<WardingTestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<wands::WandOfWarding::Ward> ward =
		spd::makeRef<wands::WandOfWarding::Ward>();
	ward->pos = cell(3, 3);
	ward->tier = 4;
	ward->wandLevel = 0;
	ward->HT = 54;
	ward->HP = 54;

	const spd::Ref<TestChar> enemy = spd::makeRef<TestChar>();
	enemy->pos = cell(3, 4);
	enemy->HT = 1;
	enemy->HP = 1;

	actors::Actor::add(ward);
	actors::Actor::add(enemy);
	ward->fieldOfView.assign(level->length(), 0);
	ward->enemy = enemy.get();

	check(ward->canAttack(enemy.get()), "an adjacent enemy is attackable");
	check(ward->doAttack(enemy.get()),
	      "a non-visible attack zaps immediately");
	check(!enemy->isAlive(), "the 1-HP enemy dies from the zap");
	checkEq(ward->totalZaps, 1, "the zap is counted");
	check(ward->HP < 54, "a tier-4 sentry loses 5 HP per zap");

	// canAttack() is a straight magic bolt: a wall blocks it.
	level->map[static_cast<size_t>(cell(4, 3))] = levels::Terrain::WALL;
	level->buildFlagMaps();
	const spd::Ref<TestChar> beyondWall = spd::makeRef<TestChar>();
	beyondWall->pos = cell(5, 3);
	check(!ward->canAttack(beyondWall.get()), "a wall blocks the magic bolt");
}

void testWardDefense() {
	resetWorld();
	const spd::Ref<WardingTestLevel> level = makeOpenLevel(9, 9);
	spdn::Dungeon::depth = 5;

	const spd::Ref<TestChar> attacker = spd::makeRef<TestChar>();
	attacker->pos = cell(3, 4);
	actors::Actor::add(attacker);

	const spd::Ref<wands::WandOfWarding::Ward> ward =
		spd::makeRef<wands::WandOfWarding::Ward>();
	ward->pos = cell(3, 3);
	ward->tier = 4;
	ward->fieldOfView.assign(level->length(), 1);

	checkEq(ward->defenseSkill(attacker.get()), 9,
	        "tier > 3: defenseSkill = 4 + scalingDepth");
	checkEq(ward->defenseSkill_, 9, "the field is updated");

	watabou::Random::pushGenerator(0x5eed0004);
	const int dr = ward->drRoll();
	watabou::Random::popGenerator();
	// NormalIntRange(0, 3 + 5/2) / (7 - 4), rounded: 0..2.
	check(dr >= 0 && dr <= 2, "sentry DR roll stays within its band");

	ward->tier = 2;
	checkEq(ward->drRoll(), 0, "a lesser ward has no bonus DR");
}

void testWardDeath() {
	resetWorld();
	const spd::Ref<WardingTestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<wands::WandOfWarding::Ward> ward =
		spd::makeRef<wands::WandOfWarding::Ward>();
	ward->pos = cell(3, 3);
	ward->tier = 3;
	ward->HT = 35;
	ward->HP = 35;
	ward->totalZaps = 4;

	const spd::Ref<TestChar> enemy = spd::makeRef<TestChar>();
	enemy->pos = cell(3, 4);
	enemy->HT = 1;
	enemy->HP = 1;

	level->mobs.add(ward);
	actors::Actor::add(ward);
	actors::Actor::add(enemy);
	ward->fieldOfView.assign(level->length(), 0);
	ward->enemy = enemy.get();

	{
		ObserveScope scope;
		ward->zap();
		checkEq(g_observeCalls, 1, "destroy() calls Dungeon.observe()");
	}
	checkEq(ward->totalZaps, 5, "the fifth zap is the last for tier 3");
	checkEq(ward->HP, 0, "the ward died");
	check(!level->mobs.contains(ward), "the ward left the level");
}

void testWardBundle() {
	const spd::Ref<wands::WandOfWarding::Ward> ward =
		spd::makeRef<wands::WandOfWarding::Ward>();
	ward->tier = 4;
	ward->wandLevel = 3;
	ward->totalZaps = 2;
	ward->pos = cell(3, 3);

	spd::Bundle saved;
	ward->storeInBundle(saved);
	check(saved.contains("tier"), "saves tier");
	check(saved.contains("wand_level"), "saves wand_level");
	check(saved.contains("total_zaps"), "saves total_zaps");

	saved.putString("__className", kWard);
	spd::Bundle parent;
	parent.putBundle("it", saved);
	spd::Bundlable* const raw = parent.get("it");
	check(raw != nullptr, "Bundle.get restores the ward through the registry");
	if (raw != nullptr) {
		const spd::Ref<wands::WandOfWarding::Ward> restored(
			static_cast<wands::WandOfWarding::Ward*>(raw));
		checkEq(restored->tier, 4, "restored tier");
		checkEq(restored->viewDistance, 7, "viewDistance = 3 + tier");
		checkEq(restored->wandLevel, 3, "restored wand level");
		checkEq(restored->totalZaps, 2, "restored zap count");
	}
}

void testWandBundle() {
	const spd::Ref<WardingProbe> w = spd::makeRef<WardingProbe>();
	w->level(2);
	w->levelKnown = true;
	w->cursedKnown = true;
	w->curChargeKnown = true;
	w->curCharges = 5;
	w->partialCharge = 0.5f;

	spd::Bundle saved;
	w->storeInBundle(saved);
	saved.putString("__className", kWandWarding);
	spd::Bundle parent;
	parent.putBundle("it", saved);
	spd::Bundlable* const raw = parent.get("it");
	check(raw != nullptr, "the wand restores through the registry");
	if (raw != nullptr) {
		const spd::Ref<wands::WandOfWarding> restored(
			static_cast<wands::WandOfWarding*>(raw));
		checkEq(restored->level(), 2, "restored level");
		checkEq(restored->curCharges, 5, "restored charges");
		checkNear(restored->partialCharge, 0.5f, "restored partial charge");
	}
}

void testWandIdentity() {
	const spd::Ref<WardingProbe> w = spd::makeRef<WardingProbe>();
	check(std::strcmp(w->javaClassName(), kWandWarding) == 0,
	      "wand javaClassName");
	check(w->isInstanceOf(kWandWarding), "wand is itself");
	check(w->isInstanceOf(kWand), "wand is a Wand");
	check(w->isInstanceOf(kItem), "wand is an Item");
	check(w->messageClass() != nullptr &&
	          std::strcmp(w->messageClass()->name, kWandWarding) == 0,
	      "wand messageClass");

	const spd::Ref<wands::WandOfWarding::Ward> ward =
		spd::makeRef<wands::WandOfWarding::Ward>();
	check(std::strcmp(ward->javaClassName(), kWard) == 0, "ward identity");
	check(ward->messageClass() != nullptr &&
	          std::strcmp(ward->messageClass()->name, kWard) == 0,
	      "ward messageClass");

	const spd::Ref<wands::WandOfWarding::Ward::WardSentry> sentry =
		spd::makeRef<wands::WandOfWarding::Ward::WardSentry>();
	check(std::strcmp(sentry->javaClassName(), kWardSentry) == 0,
	      "sentry identity");
	check(sentry->messageClass() != nullptr &&
	          std::strcmp(sentry->messageClass()->name, kWardSentry) == 0,
	      "sentry messageClass");

	for (const char* const name :
	     {kWandWarding, kWard, kWardSentry}) {
		check(spd::findClass(name) != nullptr,
		      "the registry knows the class");
		spd::Bundlable* const raw = spd::newInstance(name);
		check(raw != nullptr, "newInstance constructs the class");
		if (raw != nullptr) {
			check(std::strcmp(raw->javaClassName(), name) == 0,
			      "registry-built identity");
		}
	}
}

void testWardMessages() {
	resetWorld();
	makeOpenLevel(9, 9);
	const spd::Ref<wands::WandOfWarding::Ward> ward =
		spd::makeRef<wands::WandOfWarding::Ward>();

	check(ward->name().equals("lesser ward"), "tier 1 name");
	ward->tier = 6;
	check(ward->name().equals("greater sentry"), "tier 6 name");

	// Not in Actor.chars(): the journal text.
	ward->tier = 2;
	check(ward->description().equals(spdn::messages::Messages::get(
	          ward->messageClass(), "desc_generic_ward")),
	      "an unscheduled ward shows the generic ward text");
	ward->tier = 5;
	check(ward->description().equals(spdn::messages::Messages::get(
	          ward->messageClass(), "desc_generic_sentry")),
	      "an unscheduled sentry shows the generic sentry text");

	// Scheduled: the tier text with the wand numbers.
	actors::Actor::add(ward);
	ward->wandLevel = 2;
	check(ward->description().contains("4-16"),
	      "a scheduled sentry shows its damage range");
	actors::Actor::remove(ward);
}

// ---------------------------------------------------------------------------
// Stylus
// ---------------------------------------------------------------------------

void testStylus() {
	resetWorld();
	const spd::Ref<items::Stylus> stylus = spd::makeRef<items::Stylus>();
	check(stylus->stackable, "the stylus stacks");
	check(stylus->bones, "the stylus is a bones item");
	check(stylus->defaultAction().equals(items::Stylus::AC_INSCRIBE),
	      "the default action is INSCRIBE");
	checkEq(stylus->image_, spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::STYLUS, "image is STYLUS");
	check(!stylus->isUpgradable(), "the stylus is not upgradable");
	check(stylus->isIdentified(), "the stylus is always identified");
	checkEq(stylus->value(), 30, "value 30 at quantity 1");
	stylus->quantity(3);
	checkEq(stylus->value(), 90, "value 30 per stylus");

	const spd::ArrayList<spd::String> actions = stylus->actions(nullptr);
	check(containsAction(actions, items::Stylus::AC_INSCRIBE),
	      "INSCRIBE is an action");
	check(containsAction(actions, items::Item::AC_DROP),
	      "the base DROP action is kept");

	check(std::strcmp(stylus->javaClassName(), kStylus) == 0,
	      "stylus javaClassName");
	check(stylus->isInstanceOf(kStylus), "stylus is itself");
	check(stylus->isInstanceOf(kItem), "stylus is an Item");
	check(spd::findClass(kStylus) != nullptr, "the registry knows Stylus");
}

void testStylusInscribe() {
	resetWorld();
	makeOpenLevel(9, 9);
	const spd::Ref<hero_ns::Hero> hero = installHero(1);
	ItemAccess::setCurUser(hero.get());

	const spd::Ref<armor_ns::Armor> armor =
		spd::makeRef<armor_ns::Armor>(1);
	const spd::Ref<StylusProbe> stylus = spd::makeRef<StylusProbe>();

	armor->cursedKnown = false;
	check(!stylus->canInscribe(*armor), "an unknown armor cannot be inscribed");
	stylus->inscribe(*armor);
	checkEq(stylus->glyphCalls, 0, "the unknown armor stops before the roll");

	armor->cursedKnown = true;
	armor->cursed = true;
	check(!stylus->canInscribe(*armor), "a cursed armor cannot be inscribed");
	stylus->inscribe(*armor);
	checkEq(stylus->glyphCalls, 0, "the cursed armor stops before the roll");

	armor->cursed = false;
	armor->glyph = spd::makeRef<CurseGlyph>();
	check(armor->hasCurseGlyph(), "the test glyph is a curse glyph");
	check(!stylus->canInscribe(*armor),
	      "a curse glyph blocks the inscription");
	stylus->inscribe(*armor);
	checkEq(stylus->glyphCalls, 0, "the curse glyph stops before the roll");

	armor->glyph = nullptr;
	check(stylus->canInscribe(*armor), "a clean identified armor can be inscribed");
	stylus->inscribe(*armor);
	checkEq(stylus->glyphCalls, 1,
	        "the unported glyph roll is reached exactly once");
}

}  // namespace

int main() {
	testConstruction();
	testCollisionProperties();
	testStatsText();
	testTryToZap();
	testOnZap();
	testWardTiering();
	testWardHealing();
	testWardZap();
	testWardDefense();
	testWardDeath();
	testWardBundle();
	testWandBundle();
	testWandIdentity();
	testWardMessages();
	testStylus();
	testStylusInscribe();

	resetWorld();

	if (g_failures == 0) {
		std::printf("test_wand_warding_stylus: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wand_warding_stylus: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
