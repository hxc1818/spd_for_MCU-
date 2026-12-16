// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero
// and its companions HeroClass/HeroSubClass/HeroAction/Belongings.
//
// WHAT THIS PINS
//  1. Hero field defaults and constants: HP=HT=20, STR=10, lvl=1, exp=0,
//     HTBoost=0, ROGUE/NONE, attackSkill_=10, defenseSkill_=5, ready_=false,
//     damageInterrupt=true, no actions/target, HERO_PRIO, ALLY, and
//     MAX_LEVEL/STARTING_STR/TIME_TO_REST/TIME_TO_SEARCH/HUNGER_FOR_SEARCH.
//  2. HeroClass/HeroSubClass enum names and order (the save format),
//     subClasses() pairs and the Messages-backed title/desc/shortDesc.
//  3. HeroAction: every nested class's payload and the -fno-rtti Type tag.
//  4. Belongings: null slots, attackingWeapon() precedence, the
//     lost-inventory filter, getItem/contains/getSimilar over slots and the
//     empty backpack, the iterator and its Java index-based remove() quirk.
//  5. Hero save: exact key list and key order, values, round-trip, and the
//     missing-key defaults (including getEnum's first-constant fallback).
//     Talent points are part of the save now: the four tier bundles and the
//     replacements bundle are written even when empty, and a restored hero
//     rebuilds its tiers and drops talents that are not in its class's tiers.
//  6. spendAndNext/spendAndNextConstant time math as raw float bits.
//  7. act()'s paralysed and resting branches (time spent, flags), and the
//     curAction=Move dispatch into actMove().
//  8. getCloser(): adjacent move, blocked target, and a path around a wall
//     (step sequence pinned).
//  9. Dungeon::heroChar() returns the installed Hero, and the registry can
//     rebuild Hero by its Java name.
// 10. maxExp(), className() and updateHT()'s headless branch.
//
// The fatal stubs live in test_hero_fatal.cpp (throwJavaException aborts).
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "HeroFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace hero = actors::hero;
namespace items = game::items;
namespace levels = game::levels;
namespace messages = game::messages;

using hero::Hero;
using hero::HeroAction;
using hero::HeroClass;
using hero::HeroSubClass;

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
	if (!(got == spd::String(want))) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

int32_t bits(float f) {
	int32_t b;
	std::memcpy(&b, &f, sizeof(b));
	return b;
}

void checkBits(float got, float want, const char* what) {
	++g_checks;
	if (bits(got) != bits(want)) {
		std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
		             static_cast<unsigned>(bits(got)),
		             static_cast<unsigned>(bits(want)));
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// 1. Defaults and constants
// ---------------------------------------------------------------------------

void testDefaults() {
	testhero::resetWorld();
	hero::Hero h;

	checkEq(Hero::MAX_LEVEL, 30, "MAX_LEVEL");
	checkEq(Hero::STARTING_STR, 10, "STARTING_STR");
	checkBits(Hero::TIME_TO_REST, 1.0f, "TIME_TO_REST");
	checkBits(Hero::TIME_TO_SEARCH, 2.0f, "TIME_TO_SEARCH");
	checkBits(Hero::HUNGER_FOR_SEARCH, 6.0f, "HUNGER_FOR_SEARCH");

	checkEq(h.HP, 20, "HP = 20");
	checkEq(h.HT, 20, "HT = 20");
	checkEq(h.STR_, 10, "STR field = 10");
	checkEq(h.STR(), 10, "STR() = 10");
	checkEq(h.lvl, 1, "lvl = 1");
	checkEq(h.exp, 0, "exp = 0");
	checkEq(h.HTBoost, 0, "HTBoost = 0");
	check(h.heroClass == HeroClass::ROGUE, "heroClass default ROGUE");
	check(h.subClass == HeroSubClass::NONE, "subClass default NONE");
	checkEq(h.attackSkill_, 10, "attackSkill field = 10");
	checkEq(h.defenseSkill_, 5, "defenseSkill field = 5");
	check(!h.ready_, "ready default false");
	check(h.damageInterrupt, "damageInterrupt default true");
	check(h.curAction == nullptr, "curAction default null");
	check(h.lastAction == nullptr, "lastAction default null");
	check(h.attackTarget() == nullptr, "attackTarget default null");
	check(!h.resting, "resting default false");
	check(h.awareness == 0.0f, "awareness default 0");
	check(h.mindVisionEnemies.isEmpty(), "mindVisionEnemies empty");
	check(!h.waitOrPickup, "waitOrPickup default false");
	checkEq(h.actPriority(), actors::Actor::HERO_PRIO, "HERO_PRIO");
	check(h.alignment == actors::Char::Alignment::ALLY, "alignment ALLY");
	check(h.belongings.attackingWeapon() == nullptr,
	      "attackingWeapon null");
	checkEq(h.visibleEnemies(), 0, "visibleEnemies empty");

	checkStr(h.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero",
	         "javaClassName");
	checkStr(h.className(), "rogue", "className = ROGUE title");
	h.subClass = HeroSubClass::BERSERKER;
	checkStr(h.className(), "berserker", "className = subclass title");

	checkEq(h.maxExp(), 10, "maxExp() at lvl 1");
	checkEq(Hero::maxExp(2), 15, "maxExp(2)");
	checkEq(Hero::maxExp(30), 155, "maxExp(30)");
}

// ---------------------------------------------------------------------------
// 2. HeroClass / HeroSubClass
// ---------------------------------------------------------------------------

void testEnumTables() {
	const char* const wantClasses[6] = {"WARRIOR", "MAGE",   "ROGUE",
	                                    "HUNTRESS", "DUELIST", "CLERIC"};
	for (int i = 0; i < 6; ++i) {
		check(std::strcmp(hero::HERO_CLASS_NAMES[i], wantClasses[i]) == 0,
		      "HeroClass name/order");
		checkEq(static_cast<int>(static_cast<HeroClass>(i)), i,
		        "HeroClass ordinal");
	}
	checkEq(hero::HERO_CLASS_COUNT, 6, "HeroClass count");

	const char* const wantSubs[13] = {
		"NONE",       "BERSERKER", "GLADIATOR", "BATTLEMAGE", "WARLOCK",
		"ASSASSIN",   "FREERUNNER", "SNIPER",   "WARDEN",     "CHAMPION",
		"MONK",       "PRIEST",     "PALADIN"};
	for (int i = 0; i < 13; ++i) {
		check(std::strcmp(hero::HERO_SUB_CLASS_NAMES[i], wantSubs[i]) == 0,
		      "HeroSubClass name/order");
		checkEq(static_cast<int>(static_cast<HeroSubClass>(i)), i,
		        "HeroSubClass ordinal");
	}
	checkEq(hero::HERO_SUB_CLASS_COUNT, 13, "HeroSubClass count");

	const std::array<HeroSubClass, 2> warrior =
		hero::subClasses(HeroClass::WARRIOR);
	check(warrior[0] == HeroSubClass::BERSERKER, "WARRIOR[0] BERSERKER");
	check(warrior[1] == HeroSubClass::GLADIATOR, "WARRIOR[1] GLADIATOR");
	check(hero::subClasses(HeroClass::MAGE)[0] ==
	          HeroSubClass::BATTLEMAGE,
	      "MAGE[0] BATTLEMAGE");
	check(hero::subClasses(HeroClass::MAGE)[1] == HeroSubClass::WARLOCK,
	      "MAGE[1] WARLOCK");
	check(hero::subClasses(HeroClass::ROGUE)[0] == HeroSubClass::ASSASSIN,
	      "ROGUE[0] ASSASSIN");
	check(hero::subClasses(HeroClass::ROGUE)[1] == HeroSubClass::FREERUNNER,
	      "ROGUE[1] FREERUNNER");
	check(hero::subClasses(HeroClass::HUNTRESS)[0] == HeroSubClass::SNIPER,
	      "HUNTRESS[0] SNIPER");
	check(hero::subClasses(HeroClass::HUNTRESS)[1] == HeroSubClass::WARDEN,
	      "HUNTRESS[1] WARDEN");
	check(hero::subClasses(HeroClass::DUELIST)[0] == HeroSubClass::CHAMPION,
	      "DUELIST[0] CHAMPION");
	check(hero::subClasses(HeroClass::DUELIST)[1] == HeroSubClass::MONK,
	      "DUELIST[1] MONK");
	check(hero::subClasses(HeroClass::CLERIC)[0] == HeroSubClass::PRIEST,
	      "CLERIC[0] PRIEST");
	check(hero::subClasses(HeroClass::CLERIC)[1] == HeroSubClass::PALADIN,
	      "CLERIC[1] PALADIN");

	checkStr(hero::heroClassTitle(HeroClass::WARRIOR), "warrior",
	         "HeroClass.title");
	checkStr(hero::heroSubClassTitle(HeroSubClass::BERSERKER), "berserker",
	         "HeroSubClass.title");
	check(hero::heroClassDesc(HeroClass::WARRIOR) !=
	          spd::String(messages::Messages::NO_TEXT_FOUND),
	      "HeroClass.desc has text");
	check(hero::heroClassShortDesc(HeroClass::WARRIOR) !=
	          spd::String(messages::Messages::NO_TEXT_FOUND),
	      "HeroClass.shortDesc has text");
	check(hero::heroSubClassDesc(HeroSubClass::BERSERKER) !=
	          spd::String(messages::Messages::NO_TEXT_FOUND),
	      "HeroSubClass.desc has text");
	check(hero::heroSubClassShortDesc(HeroSubClass::BERSERKER) !=
	          spd::String(messages::Messages::NO_TEXT_FOUND),
	      "HeroSubClass.shortDesc has text");
}

// ---------------------------------------------------------------------------
// 3. HeroAction
// ---------------------------------------------------------------------------

void testHeroAction() {
	testhero::TestHero ch;

	HeroAction::Move move(5);
	checkEq(move.dst, 5, "Move dst");
	check(move.type() == HeroAction::Type::MOVE, "Move type");

	HeroAction::PickUp pickUp(6);
	checkEq(pickUp.dst, 6, "PickUp dst");
	check(pickUp.type() == HeroAction::Type::PICKUP, "PickUp type");

	HeroAction::OpenChest openChest(7);
	checkEq(openChest.dst, 7, "OpenChest dst");
	check(openChest.type() == HeroAction::Type::OPEN_CHEST,
	      "OpenChest type");

	HeroAction::Buy buy(8);
	checkEq(buy.dst, 8, "Buy dst");
	check(buy.type() == HeroAction::Type::BUY, "Buy type");

	HeroAction::Interact interact(&ch);
	check(interact.ch == &ch, "Interact ch");
	checkEq(interact.dst, 0, "Interact dst default 0");
	check(interact.type() == HeroAction::Type::INTERACT, "Interact type");

	HeroAction::Unlock unlock(9);
	checkEq(unlock.dst, 9, "Unlock dst");
	check(unlock.type() == HeroAction::Type::UNLOCK, "Unlock type");

	HeroAction::LvlTransition transition(10);
	checkEq(transition.dst, 10, "LvlTransition dst");
	check(transition.type() == HeroAction::Type::LVL_TRANSITION,
	      "LvlTransition type");

	HeroAction::Mine mine(11);
	checkEq(mine.dst, 11, "Mine dst");
	check(mine.type() == HeroAction::Type::MINE, "Mine type");

	HeroAction::Alchemy alchemy(12);
	checkEq(alchemy.dst, 12, "Alchemy dst");
	check(alchemy.type() == HeroAction::Type::ALCHEMY, "Alchemy type");

	HeroAction::Attack attack(&ch);
	check(attack.target == &ch, "Attack target");
	checkEq(attack.dst, 0, "Attack dst default 0");
	check(attack.type() == HeroAction::Type::ATTACK, "Attack type");

	HeroAction base;
	check(base.type() == HeroAction::Type::BASE, "base type");
	checkEq(base.dst, 0, "base dst");
}

// ---------------------------------------------------------------------------
// 4. Belongings
// ---------------------------------------------------------------------------

void testBelongings() {
	testhero::resetWorld();
	testhero::TestHero owner;
	hero::Belongings b(&owner);

	check(b.weapon() == nullptr, "weapon null");
	check(b.armor() == nullptr, "armor null");
	check(b.artifact() == nullptr, "artifact null");
	check(b.misc() == nullptr, "misc null");
	check(b.ring() == nullptr, "ring null");
	check(b.secondWep() == nullptr, "secondWep null");
	check(b.attackingWeapon() == nullptr, "attackingWeapon null");
	check(!b.lostInventory(), "lostInventory default false");

	// attackingWeapon precedence: thrown, then ability, then equipped.
	const auto dagger = spd::makeRef<items::weapon::melee::Dagger>();
	const auto dagger2 = spd::makeRef<items::weapon::melee::Dagger>();
	b.weapon_ = dagger;
	check(b.attackingWeapon() == dagger, "attackingWeapon = weapon");
	b.thrownWeapon = dagger2;
	check(b.attackingWeapon() == dagger2, "thrown beats weapon");
	b.abilityWeapon = dagger;
	check(b.attackingWeapon() == dagger2, "thrown beats ability");
	b.thrownWeapon = nullptr;
	check(b.attackingWeapon() == dagger, "ability beats weapon");
	b.abilityWeapon = nullptr;

	// Lost-inventory filter.
	b.lostInventory(true);
	check(b.lostInventory(), "lostInventory(true)");
	check(b.weapon() == nullptr, "lost inventory hides weapon");
	b.weapon_->keptThoughLostInvent = true;
	check(b.weapon() == dagger, "kept item survives lost inventory");
	b.weapon_->keptThoughLostInvent = false;
	b.lostInventory(false);

	// getItem / contains / getSimilar.
	const char* const daggerName =
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";
	check(b.getItem(daggerName) == dagger, "getItem finds equipped weapon");
	check(b.contains(dagger.get()), "contains equipped weapon");
	const auto similar = spd::makeRef<items::weapon::melee::Dagger>();
	check(b.getSimilar(similar.get()) == dagger,
	      "getSimilar returns the equipped copy");

	// Iterator over the equipped slots (backpack empty).
	{
		hero::Belongings::ItemIterator it = b.iterator();
		check(it.hasNext(), "iterator has weapon");
		check(it.next() == dagger, "iterator yields weapon");
		check(!it.hasNext(), "iterator exhausted");
	}

	// Empty belongings: every query answers Java's empty answer.
	hero::Belongings empty(&owner);
	check(empty.getItem(daggerName) == nullptr, "empty getItem null");
	check(!empty.contains(dagger.get()), "empty contains false");
	check(empty.getSimilar(similar.get()) == nullptr,
	      "empty getSimilar null");
	{
		hero::Belongings::ItemIterator it = empty.iterator();
		check(!it.hasNext(), "empty iterator has nothing");
	}

	// Java's ItemIterator.remove() switches on the *next* index, not the one
	// next() returned: after next() yielded weapon, remove() clears armor.
	{
		hero::Belongings quirk(&owner);
		quirk.weapon_ = dagger;
		quirk.armor_ = spd::makeRef<items::armor::ClothArmor>();
		hero::Belongings::ItemIterator it = quirk.iterator();
		check(it.next() == dagger, "quirk iterator yields weapon");
		it.remove();
		check(quirk.weapon_ == dagger, "quirk remove keeps weapon");
		check(quirk.armor_ == nullptr, "quirk remove clears armor");
	}

	// clear() empties every slot.
	b.clear();
	check(b.weapon_ == nullptr && b.armor_ == nullptr &&
	          b.artifact_ == nullptr && b.misc_ == nullptr &&
	          b.ring_ == nullptr && b.secondWep_ == nullptr,
	      "clear empties slots");
}

// ---------------------------------------------------------------------------
// 5. Save
// ---------------------------------------------------------------------------

void testSave() {
	testhero::resetWorld();
	testhero::TestHero h;
	// Talent.initClassTalents fills the four tier maps; Java's Hero always has
	// them by the time it is saved (HeroClass.initHero), and
	// Talent.storeTalentsInBundle indexes all four.
	hero::talent::initClassTalents(h);
	h.upgradeTalent(hero::Talent::CACHED_RATIONS);

	spd::Bundle bundle;
	h.storeInBundle(bundle);

	const std::vector<std::string> got = bundle.getKeys();
	// Hero.storeInBundle ends with belongings.storeInBundle(bundle), and
	// Belongings is an Item: Item's own fields are written into the SAME hero
	// bundle (no nested key), exactly like Java's org.json put.
	const std::vector<std::string> want = {
		"time",       "id",       "pos",       "prev_pos",
		"HP",         "HT",       "buffs",     "class",
		"subClass",   "talents_tier_1", "talents_tier_2", "talents_tier_3",
		"talents_tier_4", "replacements", "attackSkill", "defenseSkill",
		"STR",        "STR_BONUS", "lvl",      "exp",
		"htboost",    "quantity", "level",    "levelKnown",
		"cursed",     "cursedKnown", "kept_lost", "inventory"};
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: save key list\n  got:");
		for (const std::string& k : got) std::fprintf(stderr, " %s", k.c_str());
		std::fprintf(stderr, "\n  want:");
		for (const std::string& k : want)
			std::fprintf(stderr, " %s", k.c_str());
		std::fprintf(stderr, "\n");
		++g_failures;
	}

	checkStr(spd::String(bundle.getString("class")), "ROGUE", "save class");
	checkStr(spd::String(bundle.getString("subClass")), "NONE",
	         "save subClass");
	checkEq(bundle.getInt("attackSkill"), 10, "save attackSkill");
	checkEq(bundle.getInt("defenseSkill"), 5, "save defenseSkill");
	checkEq(bundle.getInt("STR"), 10, "save STR");
	checkEq(bundle.getInt("STR_BONUS"), 0, "save STR_BONUS");
	checkEq(bundle.getInt("lvl"), 1, "save lvl");
	checkEq(bundle.getInt("exp"), 0, "save exp");
	checkEq(bundle.getInt("htboost"), 0, "save htboost");
	checkEq(bundle.getInt("HP"), 20, "save HP");
	checkEq(bundle.getInt("HT"), 20, "save HT");
	checkEq(bundle.getBundle("talents_tier_1").getInt("CACHED_RATIONS"), 1,
	        "save talent points");
	check(bundle.getBundle("talents_tier_2").getKeys().empty(),
	      "empty tier 2 bundle is still written");
	check(bundle.getBundle("replacements").getKeys().empty(),
	      "empty replacements bundle is still written");

	// Round-trip.
	h.lvl = 4;
	h.exp = 7;
	h.HTBoost = 3;
	h.heroClass = HeroClass::HUNTRESS;
	h.subClass = HeroSubClass::SNIPER;
	// Re-init for the new class, then put one point in a Huntress T1 talent.
	h.talents.clear();
	hero::talent::initClassTalents(h);
	h.upgradeTalent(hero::Talent::NATURES_BOUNTY);
	h.attackSkill_ = 13;
	h.defenseSkill_ = 8;
	h.STR_ = 12;
	h.HP = 30;
	h.HT = 35;
	h.pos = 27;
	h.previousPos = 26;

	spd::Bundle saved;
	h.storeInBundle(saved);
	checkStr(spd::String(saved.getString("class")), "HUNTRESS",
	         "save HUNTRESS");
	checkStr(spd::String(saved.getString("subClass")), "SNIPER",
	         "save SNIPER");

	testhero::TestHero restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.lvl, 4, "restore lvl");
	checkEq(restored.exp, 7, "restore exp");
	checkEq(restored.HTBoost, 3, "restore htboost");
	check(restored.heroClass == HeroClass::HUNTRESS, "restore class");
	check(restored.subClass == HeroSubClass::SNIPER, "restore subclass");
	checkEq(restored.attackSkill_, 13, "restore attackSkill");
	checkEq(restored.defenseSkill_, 8, "restore defenseSkill");
	checkEq(restored.STR_, 12, "restore STR");
	checkEq(restored.HP, 30, "restore HP");
	checkEq(restored.HT, 35, "restore HT");
	checkEq(restored.pos, 27, "restore pos");
	checkEq(restored.previousPos, 26, "restore previousPos");
	checkEq(restored.talents.size(), 4, "restore rebuilds four talent tiers");
	checkEq(restored.pointsInTalent(hero::Talent::NATURES_BOUNTY), 1,
	        "restore talent points");
	checkEq(restored.pointsInTalent(hero::Talent::CACHED_RATIONS), 0,
	        "restore drops a talent not in the class's tiers");

	// Missing keys: Java's getInt/getEnum defaults, not the field defaults.
	testhero::TestHero fresh;
	spd::Bundle empty;
	fresh.restoreFromBundle(empty);
	checkEq(fresh.lvl, 0, "missing lvl -> 0");
	checkEq(fresh.exp, 0, "missing exp -> 0");
	checkEq(fresh.HTBoost, 0, "missing htboost -> 0");
	check(fresh.heroClass == HeroClass::WARRIOR,
	      "missing class -> first constant WARRIOR");
	check(fresh.subClass == HeroSubClass::NONE,
	      "missing subClass -> first constant NONE");
	checkEq(fresh.attackSkill_, 0, "missing attackSkill -> 0");
	checkEq(fresh.defenseSkill_, 0, "missing defenseSkill -> 0");
	checkEq(fresh.STR_, 0, "missing STR -> 0");
	checkEq(fresh.HP, 0, "missing HP -> 0");
	checkEq(fresh.HT, 0, "missing HT -> 0");
	checkEq(fresh.pos, 0, "missing pos -> 0");
	checkEq(fresh.previousPos, 0, "missing prev_pos -> 0");
}

// ---------------------------------------------------------------------------
// 6. spendAndNext time math
// ---------------------------------------------------------------------------

void testSpend() {
	testhero::resetWorld();
	testhero::TestHero h;
	h.ready_ = true;

	h.spendAndNext(0.5f);
	checkBits(h.cooldown(), 0.5f, "spendAndNext(0.5)");
	check(!h.ready_, "spendAndNext clears ready");

	h.spendAndNextConstant(0.25f);
	checkBits(h.cooldown(), 0.75f, "spendAndNextConstant(0.25)");

	h.spendAndNext(0.25f);
	checkBits(h.cooldown(), 1.0f, "spendAndNext(0.25) accumulates to 1");
}

// ---------------------------------------------------------------------------
// 7. act() branches
// ---------------------------------------------------------------------------

void testActParalysed() {
	testhero::resetWorld();
	testhero::makeOpenLevel(8, 8);
	testhero::TestHero h;
	h.pos = 27;
	h.ready_ = true;
	h.paralysed = 3;

	const bool result = h.act();
	check(!result, "act(paralysed) returns false");
	check(h.curAction == nullptr, "act(paralysed) clears curAction");
	checkBits(h.cooldown(), 1.0f, "act(paralysed) spends TICK");
}

void testActResting() {
	testhero::resetWorld();
	testhero::makeOpenLevel(8, 8);
	testhero::TestHero h;
	h.pos = 27;
	h.ready_ = true;
	h.resting = true;

	const bool result = h.act();
	check(!result, "act(resting) returns false");
	check(h.resting, "act(resting) keeps resting");
	checkBits(h.cooldown(), 1.0f, "act(resting) spends TIME_TO_REST");
}

void testActMoveDispatch() {
	testhero::resetWorld();
	testhero::makeOpenLevel(8, 8);
	testhero::TestHero h;
	h.pos = 27;
	h.ready_ = true;
	h.recordMoves = true;
	h.curAction = spd::makeRef<HeroAction::Move>(28);

	const bool result = h.act();
	check(result, "act(Move) returns true after a successful step");
	checkEq(h.pos, 28, "act(Move) moved to dst");
	checkEq(static_cast<long long>(h.moves.size()), 1, "one recorded move");
	check(h.moves.size() == 1 && h.moves[0] == 28, "recorded step is dst");
	checkEq(h.searchCalls, 1, "getCloser calls search once");
	checkBits(h.cooldown(), 1.0f, "act(Move) spends 1/speed");
}

// ---------------------------------------------------------------------------
// 7b. Hero::damage -- the plain-damage path (no unported buffs/rings)
// ---------------------------------------------------------------------------

void testDamage() {
	testhero::resetWorld();
	testhero::makeOpenLevel(8, 8);
	testhero::TestHero h;
	h.pos = 27;
	h.HP = 20;
	h.HT = 20;

	// A plain source interrupts the current action; interrupt() parks a
	// pending Move in lastAction.
	h.curAction = spd::makeRef<HeroAction::Move>(28);
	h.damage(5, actors::Char::DamageSource("com.testhero.TestDamage"));
	checkEq(h.HP, 15, "damage subtracts HP");
	check(h.curAction == nullptr, "damage interrupts the current action");
	check(h.lastAction != nullptr &&
	          h.lastAction->type() == HeroAction::Type::MOVE,
	      "the interrupted action becomes lastAction");

	// damageInterrupt false keeps the action.
	h.damageInterrupt = false;
	h.curAction = spd::makeRef<HeroAction::Move>(29);
	h.damage(3, actors::Char::DamageSource("com.testhero.TestDamage"));
	checkEq(h.HP, 12, "damage subtracts HP without an interrupt");
	check(h.curAction != nullptr, "damageInterrupt false keeps the action");
	h.damageInterrupt = true;

	// A fully absorbed (zero effective) hit returns after the HP math.
	h.curAction = nullptr;
	h.lastAction = nullptr;
	h.damage(0, actors::Char::DamageSource("com.testhero.TestDamage"));
	checkEq(h.HP, 12, "zero damage leaves HP");
	check(h.lastAction == nullptr, "zero damage does not set lastAction");
}

// ---------------------------------------------------------------------------
// 8. getCloser (driven through act())
// ---------------------------------------------------------------------------

void testGetCloserBlocked() {
	testhero::resetWorld();
	const auto level = testhero::makeOpenLevel(8, 8);
	level->map[28] = levels::Terrain::WALL;
	level->buildFlagMaps();

	testhero::TestHero h;
	h.pos = 27;
	h.ready_ = true;
	h.recordMoves = true;
	h.curAction = spd::makeRef<HeroAction::Move>(28);

	const bool result = h.act();
	check(!result, "blocked getCloser returns false");
	checkEq(h.pos, 27, "blocked getCloser does not move");
	check(h.ready_, "blocked getCloser becomes ready");
	check(h.curAction == nullptr, "blocked getCloser clears curAction");
	check(h.moves.empty(), "blocked getCloser records no move");
}

void testGetCloserAroundWalls() {
	testhero::resetWorld();
	const auto level = testhero::makeOpenLevel(8, 8);
	const char* const rows[8] = {
		"########", "#..#...#", "#..#...#", "#..#...#",
		"#..#...#", "#..#...#", "#......#", "########",
	};
	testhero::applyMap(*level, rows);
	// The hero knows the level (visited/mapped), which is what getCloser's
	// passable filter requires.
	level->visited.assign(static_cast<size_t>(level->length()), 1);
	level->mapped.assign(static_cast<size_t>(level->length()), 1);

	testhero::TestHero h;
	h.pos = 9;  // (1,1)
	h.ready_ = true;
	h.recordMoves = true;
	const int32_t target = 14;  // (6,1), other side of the wall
	h.curAction = spd::makeRef<HeroAction::Move>(target);

	int guard = 0;
	while (h.pos != target && guard++ < 40) {
		h.ready_ = true;
		h.act();
	}

	checkEq(h.pos, target, "path reaches the target");
	check(h.moves.size() > 5, "path is longer than the straight line");

	bool walksOnWalls = false;
	for (int32_t step : h.moves) {
		if (level->map[static_cast<size_t>(step)] == levels::Terrain::WALL) {
			walksOnWalls = true;
		}
	}
	check(!walksOnWalls, "path never steps onto a wall");

	// Pinned PathFinder descent (deterministic: BFS flood + strict `<` in
	// NEIGHBOURS8 order, 8-connected).
	const int32_t wantSteps[] = {17, 25, 33, 42, 51, 44, 36, 28, 21, 14};
	checkEq(static_cast<long long>(h.moves.size()),
	        static_cast<long long>(sizeof(wantSteps) / sizeof(wantSteps[0])),
	        "path step count");
	if (h.moves.size() == sizeof(wantSteps) / sizeof(wantSteps[0])) {
		for (size_t i = 0; i < h.moves.size(); ++i) {
			checkEq(h.moves[i], wantSteps[i], "path step");
		}
	}
}

// ---------------------------------------------------------------------------
// 9. Dungeon::heroChar seam and the class registry
// ---------------------------------------------------------------------------

void testDungeonHeroSeam() {
	testhero::resetWorld();
	const auto h = spd::makeRef<testhero::TestHero>();
	testhero::heroSlot() = h.get();
	game::Dungeon::setHeroCharProvider(&testhero::heroProvider);

	check(game::Dungeon::heroChar() == h.get(),
	      "Dungeon::heroChar returns the installed Hero");

	game::Dungeon::setHeroCharProvider(nullptr);
	check(game::Dungeon::heroChar() == nullptr,
	      "Dungeon::heroChar is null with no hero and no provider");
	testhero::heroSlot() = nullptr;
}

void testRegistry() {
	testhero::resetWorld();
	spd::Bundlable* const raw = spd::newInstance(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero");
	check(raw != nullptr, "registry builds Hero");
	if (raw != nullptr) {
		checkStr(spd::String(raw->javaClassName()),
		         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero",
		         "registry Hero class name");
		delete raw;
	}
}

// --- Actor hero seams (Actor::setHeroProvider/setHeroAliveCheck) -----------

spd::Ref<actors::Actor> g_heroRef;
spd::Ref<actors::Actor> heroRefProvider() {
	return g_heroRef;
}
bool heroAliveTrue() {
	return true;
}
bool heroAliveFalse() {
	return false;
}

class SeamActor : public actors::Actor {
public:
	const char* javaClassName() const override {
		return "com.testhero.SeamActor";
	}
	bool act() override { return true; }
};

void testActorHeroSeams() {
	testhero::resetWorld();
	game::Statistics::duration = 0.0f;

	// setHeroProvider: fixTime grows Statistics.duration when the hero is
	// scheduled.
	const auto h = spd::makeRef<testhero::TestHero>();
	actors::Actor::add(h);
	h->spend(2.5f);
	g_heroRef = h;
	actors::Actor::setHeroProvider(&heroRefProvider);
	actors::Actor::fixTime();
	checkBits(game::Statistics::duration, 2.0f,
	          "fixTime adds the truncated minimum to duration");
	actors::Actor::setHeroProvider(nullptr);
	g_heroRef = nullptr;

	// setHeroAliveCheck: processOne keeps going only while the hero lives.
	actors::Actor::clear();
	const auto a = spd::makeRef<SeamActor>();
	actors::Actor::add(a);
	actors::Actor::setHeroAliveCheck(&heroAliveFalse);
	check(!actors::Actor::processOne(),
	      "processOne stops when the hero is not alive");
	actors::Actor::setHeroAliveCheck(&heroAliveTrue);
	check(actors::Actor::processOne(),
	      "processOne continues when the hero is alive");
	actors::Actor::setHeroAliveCheck(nullptr);

	game::Statistics::duration = 0.0f;
	testhero::resetWorld();
}

// ---------------------------------------------------------------------------
// 10. updateHT
// ---------------------------------------------------------------------------

void testUpdateHT() {
	testhero::resetWorld();
	hero::Hero h;

	h.lvl = 3;
	h.HTBoost = 2;
	h.HP = 10;
	h.updateHT(false);
	checkEq(h.HT, 32, "updateHT HT = 20+5*(lvl-1)+HTBoost");
	checkEq(h.HP, 10, "updateHT(false) keeps HP");

	h.updateHT(true);
	checkEq(h.HP, 10, "updateHT(true) with no HT change keeps HP");

	h.lvl = 4;
	h.updateHT(true);
	checkEq(h.HT, 37, "updateHT raises HT");
	checkEq(h.HP, 15, "updateHT(true) adds the HT difference to HP");

	h.HP = 100;
	h.updateHT(false);
	checkEq(h.HP, 37, "updateHT clamps HP to HT");
}

}  // namespace

int main() {
	testDefaults();
	testEnumTables();
	testHeroAction();
	testBelongings();
	testSave();
	testSpend();
	testActParalysed();
	testActResting();
	testActMoveDispatch();
	testDamage();
	testGetCloserBlocked();
	testGetCloserAroundWalls();
	testDungeonHeroSeam();
	testRegistry();
	testActorHeroSeams();
	testUpdateHT();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("all %d checks passed\n", g_checks);
	return 0;
}
