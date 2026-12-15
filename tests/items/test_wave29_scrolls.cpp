// Unit tests for the wave-29 scroll batch
// (src/game/.../items/scrolls/{InventoryScroll,ScrollOfLullaby,ScrollOfRage,
// ScrollOfRecharging,ScrollOfRetribution,ScrollOfTerror,ScrollOfTransmutation}).
//
// WHAT THIS PINS:
//  1. Identity and Messages chains for all seven classes (Transmutation and
//     the InventoryScroll probe go through InventoryScroll; the rest through
//     Scroll), plus registry resolution for the six concrete scrolls.
//  2. Prices: each scroll's own value() formula once known, Scroll's price
//     otherwise; Transmutation's energyVal too.
//  3. InventoryScroll: textPrompt/itemSelectable, the identify-on-use
//     bookkeeping across two doRead() calls, the selector dispatch guard and
//     the WndConfirmCancel switch (index 1 reopens the selector).
//  4. ScrollOfLullaby: only mobs in the hero's field of view (and the reader)
//     get Drowsy.
//  5. ScrollOfRage: every mob is beckoned, non-allies in FOV get Amok.
//  6. ScrollOfRecharging: the reader gets Recharging.
//  7. ScrollOfRetribution: FOV mobs take the HP-scaled blast, survivors are
//     blinded, the reader is weakened and blinded, Dungeon.observe() runs.
//  8. ScrollOfTerror: non-allies in FOV get Terror pointing at the reader.
//  9. ScrollOfTransmutation: usableOnItem's family rules, changeItem's
//     scroll<->exotic-scroll and potion<->exotic-potion round trips, the
//     no-wand staff and plain-item null results.
// 10. Bundle round trips: Item's key set/order and registry restore.
//
// All actors stand on interior cells of a 9x9 map (x,y in [1..7]).
// Plain checks and a nonzero exit, like every suite here: no gtest.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Amok.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Drowsy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/generated_exotic_potions.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/generated_potions.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/InventoryScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfLullaby.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRetribution.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTerror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTransmutation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/generated_exotic_scrolls.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace hero_ns = actors::hero;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace mobs = actors::mobs;
namespace potions = items::potions;
namespace scrolls = items::scrolls;
namespace exotic = scrolls::exotic;
namespace weapon = items::weapon;

// The production names the classes answer to.
const char* const kLullaby =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfLullaby";
const char* const kRage =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRage";
const char* const kRecharging =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRecharging";
const char* const kRetribution =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRetribution";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTerror";
const char* const kTransmutation =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTransmutation";
const char* const kInventoryScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.InventoryScroll";
const char* const kScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";

const char* const kDrowsy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Drowsy";
const char* const kAmok =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";
const char* const kRechargingBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Recharging";
const char* const kTerrorBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";

const char* const kScrollOfRemoveCurse =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRemoveCurse";
const char* const kScrollOfAntiMagic =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfAntiMagic";
const char* const kPotionOfHealing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";
const char* const kPotionOfShielding =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfShielding";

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
		return "com.spdtest.Wave29ScrollsTestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A concrete Mob; the AI state fields are exposed for the beckon/Amok checks.
class TestMob : public mobs::Mob {
public:
	using mobs::Mob::target;

	const char* javaClassName() const override {
		return "com.spdtest.Wave29ScrollsTestMob";
	}
};

// Exposes the protected selector bookkeeping a Java test subclass could reach.
class ProbeInventoryScroll : public scrolls::InventoryScroll {
public:
	void onItemSelected(items::Item& item) override { selected = &item; }

	static void setIdentifiedByUse(bool value) { identifiedByUse = value; }
	bool identifiedByUseValue() const { return identifiedByUse; }
	static void setCurItem(const spd::Ref<items::Item>& item) {
		curItem = item;
	}
	static void clearCurrent() {
		curUser = nullptr;
		curItem = nullptr;
	}

	items::Item* selected = nullptr;
};

int g_selections = 0;
void countSelection(scrolls::InventoryScroll&) { ++g_selections; }

int g_observes = 0;
void countObserve() { ++g_observes; }

// A square level of EMPTY terrain with every flag map built. Border cells stay
// solid (Level::buildFlagMaps), so tests use interior cells only.
class TestEnv {
public:
	explicit TestEnv(int size = 9) : size_(size) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::setObserveHookForTest(nullptr);
		ProbeInventoryScroll::clearCurrent();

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
		ProbeInventoryScroll::clearCurrent();
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::setObserveHookForTest(nullptr);
	}

	TestEnv(const TestEnv&) = delete;
	TestEnv& operator=(const TestEnv&) = delete;

	int cell(int x, int y) const { return y * size_ + x; }

	void reveal(int pos) {
		level->heroFOV[static_cast<size_t>(pos)] = 1;
	}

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
	return mob;
}

// ---------------------------------------------------------------------------
// 1-2. Identity, Messages chain and prices
// ---------------------------------------------------------------------------
void checkChain(scrolls::Scroll& scroll, const char* name,
                const char* directBase) {
	const std::string ctx = name;
	check(std::string(scroll.javaClassName()) == name, ctx + ": javaClassName");
	check(scroll.isInstanceOf(name), ctx + ": isInstanceOf itself");
	check(scroll.isInstanceOf(kScroll), ctx + ": isInstanceOf Scroll");
	check(scroll.isInstanceOf(kItem), ctx + ": isInstanceOf Item");

	const spdn::messages::MessageClass* c = scroll.messageClass();
	check(c != nullptr, ctx + ": messageClass non-null");
	if (c != nullptr) {
		check(std::string(c->name) == name, ctx + ": chain starts at the class");
		c = c->superclass;
	}
	if (c != nullptr) {
		check(std::string(c->name) == directBase,
		      ctx + ": chain reaches the direct Java base");
		c = c->superclass;
	}
	if (std::string(directBase) != kScroll && c != nullptr) {
		check(std::string(c->name) == kScroll, ctx + ": chain reaches Scroll");
		c = c->superclass;
	}
	if (c != nullptr) {
		check(std::string(c->name) == kItem, ctx + ": chain reaches Item");
		c = c->superclass;
	}
	if (c != nullptr) {
		check(std::string(c->name) == "java.lang.Object",
		      ctx + ": chain reaches Object");
		check(c->superclass == nullptr, ctx + ": Object has no superclass");
	}
}

void testIdentity() {
	scrolls::ScrollOfLullaby lullaby;
	scrolls::ScrollOfRage rage;
	scrolls::ScrollOfRecharging recharging;
	scrolls::ScrollOfRetribution retribution;
	scrolls::ScrollOfTerror terror;
	scrolls::ScrollOfTransmutation transmutation;

	checkChain(lullaby, kLullaby, kScroll);
	checkChain(rage, kRage, kScroll);
	checkChain(recharging, kRecharging, kScroll);
	checkChain(retribution, kRetribution, kScroll);
	checkChain(terror, kTerror, kScroll);
	checkChain(transmutation, kTransmutation, kInventoryScroll);

	check(transmutation.isInstanceOf(kInventoryScroll),
	      "Transmutation is an InventoryScroll");
	check(!lullaby.isInstanceOf(kInventoryScroll),
	      "Lullaby is not an InventoryScroll");

	const char* const names[] = {kLullaby,        kRage,     kRecharging,
	                             kRetribution,    kTerror,   kTransmutation};
	for (const char* name : names) {
		spd::Bundlable* const raw = spd::newInstance(name);
		check(raw != nullptr, std::string(name) + ": registry newInstance");
		if (raw != nullptr) {
			const spd::Ref<scrolls::Scroll> made(static_cast<scrolls::Scroll*>(
				raw));
			check(std::string(made->javaClassName()) == name,
			      std::string(name) + ": registry class");
		}
	}

	// Transmutation's own messages resolve through the InventoryScroll chain.
	checkStr(spdn::messages::Messages::get(transmutation.messageClass(),
	                                      "inv_title"),
	         "Transmute an item", "Transmutation inv_title");
}

void testValues() {
	{
		scrolls::ScrollOfLullaby s;
		checkEq(s.value(), 30, "Lullaby unknown = Scroll's price");
		s.quantity(2);
		s.setKnown();
		checkEq(s.value(), 80, "Lullaby known = 40 * quantity");
	}
	{
		scrolls::ScrollOfRage s;
		s.setKnown();
		checkEq(s.value(), 40, "Rage = 40 * quantity");
	}
	{
		scrolls::ScrollOfRecharging s;
		s.setKnown();
		checkEq(s.value(), 30, "Recharging = 30 * quantity");
	}
	{
		scrolls::ScrollOfRetribution s;
		s.setKnown();
		checkEq(s.value(), 40, "Retribution = 40 * quantity");
	}
	{
		scrolls::ScrollOfTerror s;
		s.setKnown();
		checkEq(s.value(), 40, "Terror = 40 * quantity");
	}
	{
		scrolls::ScrollOfTransmutation s;
		checkEq(s.value(), 30, "Transmutation unknown = Scroll's price");
		checkEq(s.energyVal(), 6, "Transmutation unknown energyVal");
		s.quantity(2);
		s.setKnown();
		checkEq(s.value(), 100, "Transmutation known = 50 * quantity");
		checkEq(s.energyVal(), 20, "Transmutation known = 10 * quantity");
	}
}

// ---------------------------------------------------------------------------
// 3. InventoryScroll
// ---------------------------------------------------------------------------
void testInventoryScroll() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);

	g_selections = 0;
	scrolls::InventoryScroll::setSelectItemHookForTest(&countSelection);

	const spd::Ref<ProbeInventoryScroll> probe =
		spd::makeRef<ProbeInventoryScroll>();
	probe->setCurrent(hero.get());
	ProbeInventoryScroll::setIdentifiedByUse(false);

	checkStr(probe->textPrompt(), spdn::messages::Messages::NO_TEXT_FOUND,
	         "InventoryScroll has no inv_title of its own");
	items::Item plain;
	check(probe->itemSelectable(plain),
	      "the default usableOnItem accepts everything");

	probe->doRead();
	check(probe->identifiedByUseValue(),
	      "first doRead sets identifiedByUse");
	checkEq(g_selections, 1, "first doRead opens the selector once");
	check(probe->isKnown(), "doRead identifies the scroll on first use");

	probe->doRead();
	check(!probe->identifiedByUseValue(),
	      "second doRead clears identifiedByUse");
	checkEq(g_selections, 2, "second doRead opens the selector again");

	// WndConfirmCancel.onSelect: index 1 reopens the selector, index 0 spends
	// the turn (not exercised: it needs a real hero turn), anything else is a
	// no-op.
	probe->onCancelSelected(1);
	checkEq(g_selections, 3, "cancel index 1 reopens the selector");
	probe->onCancelSelected(2);
	checkEq(g_selections, 3, "cancel index 2 does nothing");

	// The selector's onSelect dispatches only for an InventoryScroll curItem.
	items::Item target;
	ProbeInventoryScroll::setIdentifiedByUse(true);
	ProbeInventoryScroll::setCurItem(probe);
	probe->onSelect(&target);
	check(probe->selected == &target,
	      "onSelect dispatches onItemSelected for an InventoryScroll");

	probe->selected = nullptr;
	ProbeInventoryScroll::setCurItem(spd::makeRef<items::Item>());
	probe->onSelect(&target);
	check(probe->selected == nullptr,
	      "onSelect ignores a non-InventoryScroll curItem");

	ProbeInventoryScroll::clearCurrent();
	ProbeInventoryScroll::setIdentifiedByUse(false);
	scrolls::InventoryScroll::setSelectItemHookForTest(nullptr);
}

// ---------------------------------------------------------------------------
// 4-8. The concrete scroll effects
// ---------------------------------------------------------------------------
void testLullaby() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<TestMob> seen =
		makeMob(env, 4, 4, actors::Char::Alignment::ENEMY);
	const spd::Ref<TestMob> unseen =
		makeMob(env, 6, 6, actors::Char::Alignment::ENEMY);
	env.reveal(seen->pos);

	const spd::Ref<scrolls::ScrollOfLullaby> scroll =
		spd::makeRef<scrolls::ScrollOfLullaby>();
	scroll->setCurrent(hero.get());
	scroll->doRead();

	check(seen->buff(kDrowsy) != nullptr,
	      "Lullaby drowses a visible mob");
	check(unseen->buff(kDrowsy) == nullptr,
	      "Lullaby skips a mob outside the hero's FOV");
	check(hero->buff(kDrowsy) != nullptr, "Lullaby drowses the reader");
	check(scroll->isKnown(), "Lullaby identifies itself");
	scroll->setCurrent(nullptr);
}

void testRage() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<TestMob> enemy =
		makeMob(env, 4, 4, actors::Char::Alignment::ENEMY);
	const spd::Ref<TestMob> ally =
		makeMob(env, 5, 5, actors::Char::Alignment::ALLY);
	env.reveal(enemy->pos);
	env.reveal(ally->pos);

	const spd::Ref<scrolls::ScrollOfRage> scroll =
		spd::makeRef<scrolls::ScrollOfRage>();
	scroll->setCurrent(hero.get());
	scroll->doRead();

	check(enemy->buff(kAmok) != nullptr,
	      "Rage enrages a visible non-ally mob");
	check(ally->buff(kAmok) == nullptr, "Rage leaves allies alone");
	checkEq(enemy->target, hero->pos, "Rage beckons the enemy to the reader");
	checkEq(ally->target, hero->pos, "Rage beckons the ally too");
	check(scroll->isKnown(), "Rage identifies itself");
	scroll->setCurrent(nullptr);
}

void testRecharging() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);

	const spd::Ref<scrolls::ScrollOfRecharging> scroll =
		spd::makeRef<scrolls::ScrollOfRecharging>();
	scroll->setCurrent(hero.get());
	scroll->doRead();

	check(hero->buff(kRechargingBuff) != nullptr,
	      "Recharging affects the reader");
	check(scroll->isKnown(), "Recharging identifies itself");
	scroll->setCurrent(nullptr);
}

void testRetribution() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	hero->HT = 20;
	hero->HP = 10;
	const spd::Ref<TestMob> mob =
		makeMob(env, 4, 4, actors::Char::Alignment::ENEMY);
	env.reveal(mob->pos);
	spdn::Dungeon::setObserveHookForTest(&countObserve);
	g_observes = 0;

	const spd::Ref<scrolls::ScrollOfRetribution> scroll =
		spd::makeRef<scrolls::ScrollOfRetribution>();
	scroll->setCurrent(hero.get());
	scroll->doRead();

	check(mob->HP < mob->HT, "Retribution damages a visible mob");
	check(mob->buff(kBlindness) != nullptr,
	      "Retribution blinds a surviving mob");
	check(hero->buff(kWeakness) != nullptr,
	      "Retribution weakens the reader");
	check(hero->buff(kBlindness) != nullptr,
	      "Retribution blinds the reader");
	checkEq(g_observes, 1, "Retribution observes the level once");
	check(scroll->isKnown(), "Retribution identifies itself");
	scroll->setCurrent(nullptr);
}

void testTerror() {
	TestEnv env;
	const spd::Ref<hero_ns::Hero> hero = makeHero(env, 2, 2);
	const spd::Ref<TestMob> enemy =
		makeMob(env, 4, 4, actors::Char::Alignment::ENEMY);
	const spd::Ref<TestMob> ally =
		makeMob(env, 5, 5, actors::Char::Alignment::ALLY);
	env.reveal(enemy->pos);
	env.reveal(ally->pos);

	const spd::Ref<scrolls::ScrollOfTerror> scroll =
		spd::makeRef<scrolls::ScrollOfTerror>();
	scroll->setCurrent(hero.get());
	scroll->doRead();

	const spd::Ref<buffs::Buff> terror = enemy->buff(kTerrorBuff);
	check(terror != nullptr, "Terror frightens a visible non-ally mob");
	if (terror != nullptr) {
		checkEq(static_cast<buffs::Terror*>(terror.get())->object, hero->id(),
		        "Terror points at the reader");
	}
	check(ally->buff(kTerrorBuff) == nullptr, "Terror leaves allies alone");
	check(scroll->isKnown(), "Terror identifies itself");
	scroll->setCurrent(nullptr);
}

// ---------------------------------------------------------------------------
// 9. ScrollOfTransmutation
// ---------------------------------------------------------------------------
void testTransmutation() {
	const spd::Ref<scrolls::ScrollOfTransmutation> scroll =
		spd::makeRef<scrolls::ScrollOfTransmutation>();
	check(scroll->bones, "Transmutation keeps bones = true");
	check(scroll->talentFactor == 2.0f, "Transmutation talentFactor = 2");

	const spd::Ref<weapon::melee::Dagger> dagger =
		spd::makeRef<weapon::melee::Dagger>();
	const spd::Ref<potions::PotionOfHealing> healing =
		spd::makeRef<potions::PotionOfHealing>();
	const spd::Ref<potions::exotic::PotionOfShielding> shielding =
		spd::makeRef<potions::exotic::PotionOfShielding>();
	const spd::Ref<scrolls::ScrollOfRemoveCurse> removeCurse =
		spd::makeRef<scrolls::ScrollOfRemoveCurse>();
	const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();

	check(scroll->usableOnItem(*dagger), "a melee weapon is usable");
	check(scroll->usableOnItem(*healing), "a potion is usable");
	check(scroll->usableOnItem(*shielding), "an exotic potion is usable");
	check(scroll->usableOnItem(*removeCurse), "another scroll is usable");
	check(!scroll->usableOnItem(*scroll),
	      "the scroll is not usable on itself at quantity 1");
	scroll->quantity(2);
	check(scroll->usableOnItem(*scroll),
	      "the scroll is usable on itself at quantity 2");
	scroll->quantity(1);
	check(!scroll->usableOnItem(*plain), "a plain item is not usable");

	// Scroll -> exotic scroll and back.
	const spd::Ref<items::Item> antiMagic =
		scrolls::ScrollOfTransmutation::changeItem(removeCurse);
	check(antiMagic != nullptr, "ScrollOfRemoveCurse transmutes");
	if (antiMagic != nullptr) {
		check(std::string(antiMagic->javaClassName()) == kScrollOfAntiMagic,
		      "ScrollOfRemoveCurse -> ScrollOfAntiMagic");
		const spd::Ref<items::Item> back =
			scrolls::ScrollOfTransmutation::changeItem(antiMagic);
		check(back != nullptr, "ScrollOfAntiMagic transmutes back");
		if (back != nullptr) {
			check(std::string(back->javaClassName()) ==
			          kScrollOfRemoveCurse,
			      "ScrollOfAntiMagic -> ScrollOfRemoveCurse");
		}
	}

	// Potion -> exotic potion and back.
	const spd::Ref<items::Item> exoticPotion =
		scrolls::ScrollOfTransmutation::changeItem(healing);
	check(exoticPotion != nullptr, "PotionOfHealing transmutes");
	if (exoticPotion != nullptr) {
		check(std::string(exoticPotion->javaClassName()) ==
		          kPotionOfShielding,
		      "PotionOfHealing -> PotionOfShielding");
		const spd::Ref<items::Item> back =
			scrolls::ScrollOfTransmutation::changeItem(exoticPotion);
		check(back != nullptr, "PotionOfShielding transmutes back");
		if (back != nullptr) {
			check(std::string(back->javaClassName()) == kPotionOfHealing,
			      "PotionOfShielding -> PotionOfHealing");
		}
	}

	// A staff with no wand has no wand class, so Java returns null.
	const spd::Ref<weapon::melee::MagesStaff> staff =
		spd::makeRef<weapon::melee::MagesStaff>();
	check(scrolls::ScrollOfTransmutation::changeItem(staff) == nullptr,
	      "a wandless staff transmutes to null");

	// An item of no transmutable family, and Java's null item.
	check(scrolls::ScrollOfTransmutation::changeItem(plain) == nullptr,
	      "a plain item transmutes to null");
	check(scrolls::ScrollOfTransmutation::changeItem(
	          spd::Ref<items::Item>()) == nullptr,
	      "a null item transmutes to null (Java's null instanceof)");
}

// ---------------------------------------------------------------------------
// 10. Save format
// ---------------------------------------------------------------------------
void testBundleRoundTrip(scrolls::Scroll& scroll, const char* name) {
	const std::string ctx = name;
	scroll.quantity(3);
	scroll.level(2);
	scroll.levelKnown = true;
	scroll.cursed = true;
	scroll.cursedKnown = true;

	spd::Bundle b;
	scroll.storeInBundle(b);

	const std::vector<std::string> want = {
		"quantity", "level", "levelKnown", "cursed", "cursedKnown",
		"kept_lost"};
	check(b.getKeys() == want, ctx + ": save keys and order are Item's");

	b.putString("__className", name);
	spd::Bundle parent;
	parent.putBundle("it", b);
	spd::Bundlable* const raw = parent.get("it");
	check(raw != nullptr, ctx + ": Bundle.get restores through the registry");
	if (raw != nullptr) {
		const spd::Ref<scrolls::Scroll> restored(
			static_cast<scrolls::Scroll*>(raw));
		check(std::string(restored->javaClassName()) == name,
		      ctx + ": restored class");
		checkEq(restored->quantity(), 3, ctx + ": restored quantity");
		checkEq(restored->level(), 2, ctx + ": restored level");
		check(restored->levelKnown, ctx + ": restored levelKnown");
		check(restored->cursed, ctx + ": restored cursed");
		check(restored->cursedKnown, ctx + ": restored cursedKnown");
	}
}

void testBundles() {
	{
		scrolls::ScrollOfLullaby s;
		testBundleRoundTrip(s, kLullaby);
	}
	{
		scrolls::ScrollOfRage s;
		testBundleRoundTrip(s, kRage);
	}
	{
		scrolls::ScrollOfRecharging s;
		testBundleRoundTrip(s, kRecharging);
	}
	{
		scrolls::ScrollOfRetribution s;
		testBundleRoundTrip(s, kRetribution);
	}
	{
		scrolls::ScrollOfTerror s;
		testBundleRoundTrip(s, kTerror);
	}
	{
		scrolls::ScrollOfTransmutation s;
		testBundleRoundTrip(s, kTransmutation);
	}
}

}  // namespace

int main() {
	// spd_core is a STATIC library: a TU that only registers classes at
	// static-init time is dropped unless something references it. Constructing
	// one object of each class pulls every scroll TU (and the exotic
	// scroll/potion TUs the transmutation round trips resolve by name) into the
	// link.
	{
		scrolls::ScrollOfLullaby lullabyAnchor;
		scrolls::ScrollOfRage rageAnchor;
		scrolls::ScrollOfRecharging rechargingAnchor;
		scrolls::ScrollOfRetribution retributionAnchor;
		scrolls::ScrollOfTerror terrorAnchor;
		scrolls::ScrollOfTransmutation transmutationAnchor;
		scrolls::ScrollOfRemoveCurse removeCurseAnchor;
		exotic::ScrollOfAntiMagic antiMagicAnchor;
		potions::PotionOfHealing healingAnchor;
		potions::exotic::PotionOfShielding shieldingAnchor;
		(void)lullabyAnchor;
		(void)rageAnchor;
		(void)rechargingAnchor;
		(void)retributionAnchor;
		(void)terrorAnchor;
		(void)transmutationAnchor;
		(void)removeCurseAnchor;
		(void)antiMagicAnchor;
		(void)healingAnchor;
		(void)shieldingAnchor;
	}

	testInventoryScroll();
	testIdentity();
	testValues();
	testTransmutation();
	testLullaby();
	testRage();
	testRecharging();
	testRetribution();
	testTerror();
	testBundles();

	if (g_failures == 0) {
		std::printf("test_wave29_scrolls: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave29_scrolls: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
