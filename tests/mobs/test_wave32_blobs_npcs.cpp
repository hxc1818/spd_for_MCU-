// Unit tests for the Wave 32A blobs + classic NPC batch:
//   * actors.blobs.Alchemy / SacrificialFire (+ $Marked) / VaultFlameTraps
//   * actors.mobs.npcs.Shopkeeper / ImpShopkeeper / DirectableAlly /
//     MirrorImage (+ $MirrorInvis) / PrismaticImage / Imp / Blacksmith /
//     Wandmaker / Ghost / RatKing
//
// WHAT THIS PINS
//  1. Registry resolution by exact JVM binary name for every class and nested
//     class of the batch, and javaClassName() round-tripping that name.
//  2. The -fno-rtti isInstanceOf chains of every Blob (own -> Blob) and every
//     nested Buff (own -> superclass -> ... -> java.lang.Object).
//  3. Real ported behaviour:
//     - Alchemy::evolve copies the field without decaying it;
//     - SacrificialFire: acts at MOB_PRIO-1, marks neighbours with Marked
//       (2-turn DURATION), and sacrifice() splits the fire volume by exp;
//     - VaultFlameTraps: cooldown arrays re-seed the field, save keys
//       round-trip;
//     - Shopkeeper sellPrice()/canSell()/buyback save;
//     - DirectableAlly defend/follow/target state and its save keys;
//     - MirrorImage::duplicate() attaches MirrorInvis and saves hero_id;
//       MirrorInvis is announced=false with BuffIndicator.NONE;
//     - PrismaticImage: the death timer (die() -> 5, isActive stays true);
//     - the nested Quest state holders of Imp/Blacksmith/Wandmaker/Ghost:
//       reset, save/restore and the score bookkeeping.
//  4. Bundle round-trips for the blob and NPC save formats.
//
// The NPC classes have no isInstanceOf (Mob/Char never declared one), so
// their hierarchy is pinned through the port's established -fno-rtti check:
// every NPC is a Char with asHero() == nullptr.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Alchemy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/SacrificialFire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/VaultFlameTraps.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/DirectableAlly.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Ghost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Imp.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/ImpShopkeeper.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/MirrorImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/PrismaticImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/RatKing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Shopkeeper.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Wandmaker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace blobs = actors::blobs;
namespace mobs = actors::mobs;
namespace npcs = mobs::npcs;
namespace buffs = actors::buffs;
namespace items = game::items;
namespace heroes = actors::hero;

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

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (got == nullptr || std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got %s, want %s)\n", what,
		             got ? got : "(null)", want);
		++g_failures;
	}
}

void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	mobs::Mob::clearHeldAllies();
	game::Dungeon::depth = 0;
	game::Statistics::questScores.assign(5, 0);
	// The NPC paths record journal notes; the real game loads Notes at boot,
	// so a bare test world initialises them here (Notes::reset documents the
	// same requirement).
	game::journal::Notes::reset();
	spd::game::com::watabou::utils::Random::resetGenerators();
}

int cell(int x, int y, int w) {
	return x + y * w;
}

spd::Ref<testmobs::TestLevel> makeOpenLevel(int w, int h) {
	spd::Ref<testmobs::TestLevel> level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, w, h);
	game::Dungeon::level = level;
	return level;
}

// A plain Item with a controllable price, for Shopkeeper's static helpers.
class TestItem : public items::Item {
public:
	int32_t val = 10;
	int32_t value() override {
		return val;
	}
};

// ---------------------------------------------------------------------------
// 1. Registry + identity
// ---------------------------------------------------------------------------

const char* const kRegisteredNames[] = {
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Alchemy",
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SacrificialFire",
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SacrificialFire$"
	"Marked",
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.VaultFlameTraps",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Blacksmith",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.DirectableAlly",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Ghost",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Imp",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.ImpShopkeeper",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.MirrorImage",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.MirrorImage$"
	"MirrorInvis",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.PrismaticImage",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.RatKing",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Shopkeeper",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Wandmaker",
};

void testRegistry() {
	resetWorld();
	for (const char* const name : kRegisteredNames) {
		spd::Class* const cls = spd::findClass(name);
		check(cls != nullptr, "registry resolves the JVM name");
		if (cls == nullptr) continue;
		std::unique_ptr<spd::Bundlable> obj(cls->factory());
		check(obj != nullptr, "registry factory builds the class");
		if (obj == nullptr) continue;
		checkStr(obj->javaClassName(), name,
		         "javaClassName() round-trips the JVM name");
	}
}

// ---------------------------------------------------------------------------
// 2. isInstanceOf chains
// ---------------------------------------------------------------------------

void testInstanceOfChains() {
	resetWorld();

	const auto fire = spd::makeRef<blobs::SacrificialFire>();
	const auto marked = spd::makeRef<blobs::SacrificialFire::Marked>();
	const auto mirrorInvis = spd::makeRef<npcs::MirrorImage::MirrorInvis>();
	const auto alchemy = spd::makeRef<blobs::Alchemy>();
	const auto vault = spd::makeRef<blobs::VaultFlameTraps>();

	check(fire->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	          "SacrificialFire"),
	      "SacrificialFire isInstanceOf itself");
	check(fire->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob"),
	      "SacrificialFire isInstanceOf Blob");
	check(!fire->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire"),
	      "SacrificialFire is not a Fire");

	check(alchemy->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Alchemy"),
	      "Alchemy isInstanceOf itself");
	check(alchemy->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob"),
	      "Alchemy isInstanceOf Blob");

	check(vault->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	          "VaultFlameTraps"),
	      "VaultFlameTraps isInstanceOf itself");
	check(vault->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob"),
	      "VaultFlameTraps isInstanceOf Blob");

	check(marked->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	          "SacrificialFire$Marked"),
	      "Marked isInstanceOf itself");
	check(marked->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "FlavourBuff"),
	      "Marked isInstanceOf FlavourBuff");
	check(marked->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff"),
	      "Marked isInstanceOf Buff");
	check(marked->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.Actor"),
	      "Marked isInstanceOf Actor");
	check(marked->isInstanceOf("java.lang.Object"),
	      "Marked isInstanceOf Object");
	check(!marked->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "Invisibility"),
	      "Marked is not an Invisibility");

	check(mirrorInvis->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
	          "MirrorImage$MirrorInvis"),
	      "MirrorInvis isInstanceOf itself");
	check(mirrorInvis->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "Invisibility"),
	      "MirrorInvis isInstanceOf Invisibility");
	check(mirrorInvis->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "FlavourBuff"),
	      "MirrorInvis isInstanceOf FlavourBuff");
	check(mirrorInvis->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff"),
	      "MirrorInvis isInstanceOf Buff");
	check(mirrorInvis->isInstanceOf("java.lang.Object"),
	      "MirrorInvis isInstanceOf Object");
}

// ---------------------------------------------------------------------------
// 3. Blob behaviour
// ---------------------------------------------------------------------------

void testAlchemy() {
	resetWorld();
	const spd::Ref<testmobs::TestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<blobs::Alchemy> alchemy = spd::makeRef<blobs::Alchemy>();
	check(alchemy->alwaysVisible, "Alchemy is alwaysVisible");
	const int at = cell(3, 3, 9);

	alchemy->seed(*level, at, 5);
	checkEq(alchemy->volume, 5, "Alchemy seed volume");
	checkEq(alchemy->cur[static_cast<size_t>(at)], 5, "Alchemy seed cell");

	check(alchemy->act(), "Alchemy::act returns true");
	// evolve() copies cur into off: no diffusion, no decay.
	checkEq(alchemy->volume, 5, "Alchemy::evolve keeps the volume");
	checkEq(alchemy->cur[static_cast<size_t>(at)], 5,
	        "Alchemy::evolve keeps the cell");
	checkStr(alchemy->landmark(),
	         "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	         ".ALCHEMY",
	         "Alchemy landmark is the dotted ALCHEMY constant");
}

void testSacrificialFire() {
	resetWorld();
	const spd::Ref<testmobs::TestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<blobs::SacrificialFire> fire =
		spd::makeRef<blobs::SacrificialFire>();

	checkEq(fire->actPriority(), actors::Actor::MOB_PRIO - 1,
	        "SacrificialFire acts at MOB_PRIO-1");
	checkStr(fire->landmark(),
	         "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	         ".SACRIFICIAL_FIRE",
	         "SacrificialFire landmark");

	// A char standing in the fire gets marked for 2 turns.
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	const int at = cell(4, 4, 9);
	rat->pos = at;
	actors::Actor::add(rat);

	fire->seed(*level, at, 5);
	check(fire->act(), "SacrificialFire::act returns true");

	const spd::Ref<buffs::Buff> marked =
		rat->buff("com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
		          "SacrificialFire$Marked");
	check(marked != nullptr, "a char in the fire gets Marked");
	if (marked != nullptr) {
		check(marked->cooldown() > 1.5f && marked->cooldown() <= 2.0f,
		      "Marked lasts DURATION = 2 turns");
		marked->detach();
	}
	check(rat->buffs().isEmpty(), "detaching an alive Marked removes it");

	// sacrifice() splits the volume by the mob's exp.
	const int pos = cell(6, 6, 9);
	rat->pos = pos;
	fire->seed(*level, pos, 100);
	const int32_t before = fire->volume;
	checkEq(before, 105, "fire volume after two seeds");
	fire->sacrifice(*rat);
	// Rat EXP is Mob's default 1 -> exp = (1+1) * Random.IntRange(2,3).
	const int32_t spent = 105 - fire->volume;
	check(spent >= 4 && spent <= 6,
	      "sacrifice spends (1 + EXP) * IntRange(2,3)");
	checkEq(fire->cur[static_cast<size_t>(pos)], 100 - spent,
	        "sacrifice removes exp from the fire cell");
	checkEq(fire->volume, before - spent, "sacrifice removes exp from volume");
}

void testVaultFlameTraps() {
	resetWorld();
	const spd::Ref<testmobs::TestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<blobs::VaultFlameTraps> vault =
		spd::makeRef<blobs::VaultFlameTraps>();

	check(vault->afterTriggerCooldowns.empty(),
	      "VaultFlameTraps arrays start null (empty)");

	vault->seed(*level, 0, 0);
	checkEq(static_cast<long long>(vault->afterTriggerCooldowns.size()),
	        level->length(), "seed allocates afterTriggerCooldowns");
	checkEq(vault->afterTriggerCooldowns[0], -1,
	        "afterTriggerCooldowns is filled with -1");
	checkEq(static_cast<long long>(vault->curCooldowns.size()),
	        level->length(), "seed allocates curCooldowns");
	checkEq(static_cast<long long>(vault->triggersAfterCooldown.size()),
	        level->length(), "seed allocates triggersAfterCooldown");

	vault->afterTriggerCooldowns[0] = 1;
	vault->curCooldowns[0] = 0;
	vault->triggersAfterCooldown[0] = 0;
	check(vault->act(), "VaultFlameTraps::act returns true");
	checkEq(vault->curCooldowns[0], 0,
	        "an expired cooldown is reloaded, decremented and re-seeded");

	// Save round-trip of the three arrays.
	vault->afterTriggerCooldowns[1] = 7;
	vault->curCooldowns[1] = 3;
	vault->triggersAfterCooldown[1] = 2;
	spd::Bundle bundle;
	vault->storeInBundle(bundle);
	check(bundle.contains("after_trigger_cds"),
	      "VaultFlameTraps writes after_trigger_cds");
	check(bundle.contains("cur_cooldowns"),
	      "VaultFlameTraps writes cur_cooldowns");
	check(bundle.contains("triggers"), "VaultFlameTraps writes triggers");

	const spd::Ref<blobs::VaultFlameTraps> restored =
		spd::makeRef<blobs::VaultFlameTraps>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->afterTriggerCooldowns[1], 7,
	        "afterTriggerCooldowns round-trips");
	checkEq(restored->curCooldowns[1], 3, "curCooldowns round-trips");
	checkEq(restored->triggersAfterCooldown[1], 2, "triggers round-trips");
}

// ---------------------------------------------------------------------------
// 4. NPC defaults and identity
// ---------------------------------------------------------------------------

// Every NPC is a Char but not a Hero (the port's -fno-rtti hierarchy check).
void checkIsNpc(actors::Char& ch, const char* jvmName, const char* what) {
	checkStr(ch.javaClassName(), jvmName, what);
	check(ch.asHero() == nullptr, "an NPC is not a Hero");
}

void testNpcDefaults() {
	resetWorld();

	const auto shopkeeper = spd::makeRef<npcs::Shopkeeper>();
	checkIsNpc(*shopkeeper,
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
	           "Shopkeeper",
	           "Shopkeeper class name");
	checkStr(shopkeeper->landmark(),
	         "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	         ".SHOP",
	         "Shopkeeper landmark");
	checkEq(npcs::Shopkeeper::MAX_BUYBACK_HISTORY, 3,
	        "MAX_BUYBACK_HISTORY is 3");

	const auto impShop = spd::makeRef<npcs::ImpShopkeeper>();
	checkIsNpc(*impShop,
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
	           "ImpShopkeeper",
	           "ImpShopkeeper class name");
	checkStr(impShop->spriteClass,
	         "com.shatteredpixel.shatteredpixeldungeon.sprites.ImpSprite",
	         "ImpShopkeeper spriteClass");

	const auto ratKing = spd::makeRef<npcs::RatKing>();
	checkIsNpc(
		*ratKing,
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.RatKing",
		"RatKing class name");
	check(ratKing->state == ratKing->SLEEPING, "RatKing starts SLEEPING");
	checkEq(ratKing->defenseSkill(nullptr), actors::Char::INFINITE_EVASION,
	        "RatKing defenseSkill is INFINITE_EVASION");
	check(ratKing->speed() == 2.0f, "RatKing speed is 2");
	check(ratKing->chooseEnemy() == nullptr, "RatKing chooses no enemy");
	game::Dungeon::depth = 5;
	checkStr(ratKing->landmark(),
	         "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	         ".RAT_KING",
	         "RatKing landmark on depth 5");
	game::Dungeon::depth = 4;
	check(ratKing->landmark() == nullptr,
	      "RatKing has no landmark off depth 5");

	const auto ghost = spd::makeRef<npcs::Ghost>();
	checkIsNpc(
		*ghost,
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Ghost",
		"Ghost class name");
	check(ghost->speed() == 0.5f, "Ghost speed is 0.5");
	check(ghost->flying, "Ghost flies");
	checkEq(ghost->defenseSkill(nullptr), actors::Char::INFINITE_EVASION,
	        "Ghost defenseSkill is INFINITE_EVASION");
	check(ghost->chooseEnemy() == nullptr, "Ghost chooses no enemy");
	checkStr(ghost->landmark(),
	         "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	         ".GHOST",
	         "Ghost landmark");

	const auto imp = spd::makeRef<npcs::Imp>();
	checkIsNpc(*imp,
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Imp",
	           "Imp class name");
	checkEq(imp->defenseSkill(nullptr), actors::Char::INFINITE_EVASION,
	        "Imp defenseSkill is INFINITE_EVASION");

	const auto smith = spd::makeRef<npcs::Blacksmith>();
	checkIsNpc(
		*smith,
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
		"Blacksmith",
		"Blacksmith class name");

	const auto wandmaker = spd::makeRef<npcs::Wandmaker>();
	checkIsNpc(
		*wandmaker,
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
		"Wandmaker",
		"Wandmaker class name");
}

// ---------------------------------------------------------------------------
// 5. Shopkeeper statics and save
// ---------------------------------------------------------------------------

void testShopkeeper() {
	resetWorld();

	const spd::Ref<TestItem> itemRef = spd::makeRef<TestItem>();
	items::Item& item = *itemRef;
	checkEq(npcs::Shopkeeper::sellPrice(item), 50,
	        "sellPrice = value * 5 * (depth/5 + 1) at depth 0");
	game::Dungeon::depth = 5;
	checkEq(npcs::Shopkeeper::sellPrice(item), 100,
	        "sellPrice doubles at depth 5");
	game::Dungeon::depth = 0;

	check(npcs::Shopkeeper::canSell(item), "a priced non-unique item sells");
	TestItem unique;
	unique.unique = true;
	unique.stackable = false;
	check(!npcs::Shopkeeper::canSell(unique),
	      "a unique non-stackable item is refused");
	TestItem worthless;
	worthless.val = 0;
	check(!npcs::Shopkeeper::canSell(worthless),
	      "a worthless item is refused");

	// Buyback list save round-trip.
	const spd::Ref<npcs::Shopkeeper> shop = spd::makeRef<npcs::Shopkeeper>();
	spd::Ref<items::Gold> gold = spd::makeRef<items::Gold>(5);
	const int32_t qty = gold->quantity();
	shop->buybackItems.add(gold);
	spd::Bundle bundle;
	shop->storeInBundle(bundle);
	check(bundle.contains("buyback_items"), "Shopkeeper saves buybackItems");
	check(bundle.contains("turns_since_harmed"),
	      "Shopkeeper saves turnsSinceHarmed");

	const spd::Ref<npcs::Shopkeeper> restored =
		spd::makeRef<npcs::Shopkeeper>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->buybackItems.size(), 1, "buybackItems round-trips");
	checkStr(restored->buybackItems.get(0)->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.items.Gold",
	         "the restored buyback item is a Gold");
	checkEq(restored->buybackItems.get(0)->quantity(), qty,
	        "the restored Gold keeps its quantity");
}

// ---------------------------------------------------------------------------
// 6. DirectableAlly
// ---------------------------------------------------------------------------

class TestDirectableAlly : public npcs::DirectableAlly {
public:
	int32_t defendTarget() const { return defendingPos; }
	bool movingToDefend() const { return movingToDefendPos; }
};

void testDirectableAlly() {
	resetWorld();
	const spd::Ref<TestDirectableAlly> ally =
		spd::makeRef<TestDirectableAlly>();

	check(ally->alignment == actors::Char::Alignment::ALLY,
	      "DirectableAlly is an ALLY");
	check(ally->intelligentAlly, "DirectableAlly is intelligent");
	check(ally->state == ally->WANDERING, "DirectableAlly starts WANDERING");

	ally->defendPos(42);
	checkEq(ally->defendTarget(), 42, "defendPos stores the cell");
	check(ally->movingToDefend(), "defendPos starts moving to it");
	check(ally->state == ally->WANDERING, "defendPos returns to WANDERING");

	ally->clearDefensingPos();
	checkEq(ally->defendTarget(), -1, "clearDefensingPos resets the cell");
	check(!ally->movingToDefend(), "clearDefensingPos clears the flag");

	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = 17;
	ally->targetChar(rat.get());
	checkEq(ally->defendTarget(), -1, "targetChar clears the defend cell");
	check(ally->enemy == rat.get(), "targetChar sets the enemy");
	checkEq(ally->target, 17, "targetChar targets the enemy cell");
	check(ally->state == ally->HUNTING, "targetChar enters HUNTING");

	ally->state = ally->PASSIVE;
	ally->aggro(nullptr);
	check(ally->state == ally->PASSIVE,
	      "aggro leaves a PASSIVE ally passive");

	ally->defendPos(9);
	spd::Bundle bundle;
	ally->storeInBundle(bundle);
	check(bundle.contains("defend_pos"), "DirectableAlly saves defend_pos");
	check(bundle.contains("moving_to_defend"),
	      "DirectableAlly saves moving_to_defend");

	const spd::Ref<TestDirectableAlly> restored =
		spd::makeRef<TestDirectableAlly>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->defendTarget(), 9, "defend_pos round-trips");
	check(restored->movingToDefend(), "moving_to_defend round-trips");
}

// ---------------------------------------------------------------------------
// 7. MirrorImage + MirrorInvis
// ---------------------------------------------------------------------------

void testMirrorImage() {
	resetWorld();
	const spd::Ref<npcs::MirrorImage> mirror =
		spd::makeRef<npcs::MirrorImage>();

	checkIsNpc(
		*mirror,
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
		"MirrorImage",
		"MirrorImage class name");
	checkEq(mirror->HP, 1, "MirrorImage HP");
	checkEq(mirror->HT, 1, "MirrorImage HT");
	checkEq(mirror->defenseSkill_, 1, "MirrorImage base defenseSkill");
	check(mirror->alignment == actors::Char::Alignment::ALLY,
	      "MirrorImage is an ALLY");
	check(mirror->state == mirror->HUNTING, "MirrorImage starts HUNTING");

	const spd::Ref<buffs::Burning> burning = spd::makeRef<buffs::Burning>();
	check(mirror->isImmune(*burning), "MirrorImage is immune to Burning");

	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	mirror->duplicate(*hero);
	check(mirror->buff("com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                   "npcs.MirrorImage$MirrorInvis") != nullptr,
	      "duplicate() attaches MirrorInvis");

	spd::Bundle bundle;
	mirror->storeInBundle(bundle);
	check(bundle.contains("hero_id"), "MirrorImage saves hero_id");
	checkEq(bundle.getInt("hero_id"), hero->id(),
	        "hero_id is the duplicated hero's id");

	const spd::Ref<npcs::MirrorImage> restored =
		spd::makeRef<npcs::MirrorImage>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->armTier, 0, "armTier restores to its saved value");

	// MirrorInvis: announced = false and no icon.
	const spd::Ref<npcs::MirrorImage::MirrorInvis> invis =
		spd::makeRef<npcs::MirrorImage::MirrorInvis>();
	check(!invis->announced, "MirrorInvis is not announced");
	checkEq(invis->icon(), 127, "MirrorInvis draws BuffIndicator.NONE");
}

// ---------------------------------------------------------------------------
// 8. PrismaticImage
// ---------------------------------------------------------------------------

void testPrismaticImage() {
	resetWorld();
	const spd::Ref<npcs::PrismaticImage> image =
		spd::makeRef<npcs::PrismaticImage>();

	checkIsNpc(
		*image,
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
		"PrismaticImage",
		"PrismaticImage class name");
	checkEq(image->HP, 10, "PrismaticImage HP");
	checkEq(image->HT, 10, "PrismaticImage HT");
	check(image->alignment == actors::Char::Alignment::ALLY,
	      "PrismaticImage is an ALLY");
	check(image->isAlive(), "a fresh PrismaticImage is alive");
	check(image->isActive(), "a fresh PrismaticImage is active");

	// Without a hero, damage is the plain 2..4 triangular range.
	bool inRange = true;
	for (int i = 0; i < 32; i++) {
		const int32_t d = image->damageRoll();
		inRange = inRange && d >= 2 && d <= 4;
	}
	check(inRange, "hero-less damageRoll stays in [2, 4]");

	image->die();
	check(image->isAlive(), "die() keeps the char alive for the fade");
	check(image->isActive(), "isActive stays true while the timer runs");

	spd::Bundle bundle;
	image->storeInBundle(bundle);
	check(bundle.contains("timer"), "PrismaticImage saves timer");
	checkEq(bundle.getInt("timer"), 5, "die() starts the 5-turn timer");

	const spd::Ref<npcs::PrismaticImage> restored =
		spd::makeRef<npcs::PrismaticImage>();
	restored->restoreFromBundle(bundle);
	restored->HP = 0;
	check(!restored->isAlive(), "a restored image at 0 HP is not alive");
	check(restored->isActive(), "the restored timer keeps isActive true");
}

// ---------------------------------------------------------------------------
// 9. Quest state holders
// ---------------------------------------------------------------------------

void testImpQuest() {
	resetWorld();
	npcs::Imp::Quest::reset();
	check(!npcs::Imp::Quest::given(), "Imp quest starts not given");
	check(!npcs::Imp::Quest::isCompleted(), "Imp quest starts incomplete");
	checkEq(npcs::Imp::Quest::hazardFreebies, 2,
	        "reset sets the two hazard freebies");

	npcs::Imp::Quest::spawned = true;
	npcs::Imp::Quest::completed = true;
	check(npcs::Imp::Quest::isCompleted(), "spawned + completed is completed");
	check(!npcs::Imp::Quest::earnedShop(),
	      "no shop reward below 1000 score");
	npcs::Imp::Quest::score = 1000;
	check(npcs::Imp::Quest::earnedShop(), "1000 score earns the shop");

	npcs::Imp::Quest::complete(250);
	checkEq(game::Statistics::questScores[3], 250,
	        "complete() adds the score to questScores[3]");
	checkEq(npcs::Imp::Quest::score, 250, "complete() stores the score");

	// Save round-trip of the whole node.
	npcs::Imp::Quest::reset();
	npcs::Imp::Quest::spawned = true;
	npcs::Imp::Quest::given_ = true;
	npcs::Imp::Quest::completed = true;
	npcs::Imp::Quest::hazardFreebies = 1;
	npcs::Imp::Quest::mirrorUsed = true;
	npcs::Imp::Quest::score = 777;
	npcs::Imp::Quest::reward = spd::makeRef<items::Gold>(3);
	npcs::Imp::Quest::rewardOptions.add(spd::makeRef<items::Gold>(4));

	spd::Bundle bundle;
	npcs::Imp::Quest::storeInBundle(bundle);
	check(bundle.contains("demon"), "Imp quest writes the demon node");

	npcs::Imp::Quest::reset();
	npcs::Imp::Quest::restoreFromBundle(bundle);
	check(npcs::Imp::Quest::spawned, "spawned round-trips");
	check(npcs::Imp::Quest::given(), "given round-trips");
	check(npcs::Imp::Quest::completed, "completed round-trips");
	checkEq(npcs::Imp::Quest::hazardFreebies, 1, "hazardFreebies round-trips");
	check(npcs::Imp::Quest::mirrorUsed, "mirrorUsed round-trips");
	checkEq(npcs::Imp::Quest::score, 777, "score round-trips");
	check(npcs::Imp::Quest::reward != nullptr, "reward round-trips");
	checkEq(npcs::Imp::Quest::rewardOptions.size(), 1,
	        "rewardOptions round-trip");
}

void testBlacksmithQuest() {
	resetWorld();
	npcs::Blacksmith::Quest::reset();
	checkEq(npcs::Blacksmith::Quest::Type(), 0,
	        "Blacksmith quest starts with type 0");
	check(!npcs::Blacksmith::Quest::given(), "Blacksmith quest not given");
	check(!npcs::Blacksmith::Quest::rewardsAvailable(),
	        "no rewards at the start");

	npcs::Blacksmith::Quest::favor = 100;
	check(npcs::Blacksmith::Quest::rewardsAvailable(),
	      "favor makes rewards available");

	npcs::Blacksmith::Quest::given_ = true;
	npcs::Blacksmith::Quest::completed_ = true;
	check(npcs::Blacksmith::Quest::completed(),
	      "completed() is given && completed");

	npcs::Blacksmith::Quest::start();
	check(npcs::Blacksmith::Quest::started(),
	      "start() sets the started flag");
	check(npcs::Blacksmith::Quest::beatBoss(),
	      "beatBoss() returns the new flag");
	check(npcs::Blacksmith::Quest::bossBeaten(),
	      "beatBoss() sets the boss-beaten flag");

	// Save round-trip (pickaxe is the documented null seam).
	npcs::Blacksmith::Quest::reset();
	npcs::Blacksmith::Quest::spawned = true;
	npcs::Blacksmith::Quest::type = npcs::Blacksmith::Quest::GNOLL;
	npcs::Blacksmith::Quest::favor = 1234;
	npcs::Blacksmith::Quest::reforges = 2;
	npcs::Blacksmith::Quest::hardens = 3;
	npcs::Blacksmith::Quest::upgrades = 4;
	npcs::Blacksmith::Quest::smiths = 5;
	npcs::Blacksmith::Quest::given_ = true;

	spd::Bundle bundle;
	npcs::Blacksmith::Quest::storeInBundle(bundle);
	check(bundle.contains("blacksmith"),
	      "Blacksmith quest writes the blacksmith node");

	npcs::Blacksmith::Quest::reset();
	npcs::Blacksmith::Quest::restoreFromBundle(bundle);
	check(npcs::Blacksmith::Quest::spawned, "Blacksmith spawned round-trips");
	checkEq(npcs::Blacksmith::Quest::Type(), npcs::Blacksmith::Quest::GNOLL,
	        "Blacksmith type round-trips");
	checkEq(npcs::Blacksmith::Quest::favor, 1234, "Blacksmith favor round-trips");
	checkEq(npcs::Blacksmith::Quest::reforges, 2, "reforges round-trip");
	checkEq(npcs::Blacksmith::Quest::hardens, 3, "hardens round-trip");
	checkEq(npcs::Blacksmith::Quest::upgrades, 4, "upgrades round-trip");
	checkEq(npcs::Blacksmith::Quest::smiths, 5, "smiths round-trip");
	check(npcs::Blacksmith::Quest::given(), "Blacksmith given round-trips");
}

void testWandmakerQuest() {
	resetWorld();
	npcs::Wandmaker::Quest::reset();
	check(!npcs::Wandmaker::Quest::active(),
	      "Wandmaker quest is inactive with no wands");
	check(!npcs::Wandmaker::Quest::spawned, "Wandmaker quest not spawned");

	// At depth 6 the spawn gate is false (depth must be > 6).
	game::Dungeon::depth = 6;
	spd::ArrayList<spd::Ref<game::levels::rooms::Room>> rooms;
	npcs::Wandmaker::Quest::spawnRoom(rooms);
	checkEq(rooms.size(), 0, "Wandmaker does not spawn a room at depth 6");

	// complete() awards the score for the corpse-dust quest.
	npcs::Wandmaker::Quest::type = 1;
	npcs::Wandmaker::Quest::complete();
	checkEq(game::Statistics::questScores[1], 2000,
	        "Wandmaker complete() adds 2000 for type 1");

	// Save round-trip with no wands (the only representable state).
	npcs::Wandmaker::Quest::reset();
	npcs::Wandmaker::Quest::spawned = true;
	npcs::Wandmaker::Quest::given = true;
	npcs::Wandmaker::Quest::type = 3;
	spd::Bundle bundle;
	npcs::Wandmaker::Quest::storeInBundle(bundle);
	check(bundle.contains("wandmaker"),
	      "Wandmaker quest writes the wandmaker node");

	npcs::Wandmaker::Quest::reset();
	npcs::Wandmaker::Quest::restoreFromBundle(bundle);
	check(npcs::Wandmaker::Quest::spawned, "Wandmaker spawned round-trips");
	check(npcs::Wandmaker::Quest::given, "Wandmaker given round-trips");
	checkEq(npcs::Wandmaker::Quest::type, 3, "Wandmaker type round-trips");
}

void testGhostQuest() {
	resetWorld();
	npcs::Ghost::Quest::reset();
	check(!npcs::Ghost::Quest::active(), "Ghost quest starts inactive");
	check(!npcs::Ghost::Quest::processed(), "Ghost quest starts unprocessed");
	check(!npcs::Ghost::Quest::completed(), "Ghost quest starts incomplete");

	npcs::Ghost::Quest::spawned = true;
	npcs::Ghost::Quest::given = true;
	npcs::Ghost::Quest::processed_ = false;
	npcs::Ghost::Quest::depth = 3;
	game::Dungeon::depth = 3;
	check(npcs::Ghost::Quest::active(), "Ghost quest is active on its depth");

	npcs::Ghost::Quest::process();
	check(npcs::Ghost::Quest::processed_,
	      "process() marks the quest processed");
	checkEq(game::Statistics::questScores[0], 1000,
	        "process() awards 1000 to questScores[0]");
	check(!npcs::Ghost::Quest::active(),
	      "a processed Ghost quest is no longer active");
	check(npcs::Ghost::Quest::processed(), "processed() is spawned && flag");

	npcs::Ghost::Quest::complete();
	check(npcs::Ghost::Quest::completed(),
	      "complete() clears the rewards, so the quest is completed");

	// Save round-trip.
	npcs::Ghost::Quest::reset();
	npcs::Ghost::Quest::spawned = true;
	npcs::Ghost::Quest::type = 2;
	npcs::Ghost::Quest::given = true;
	npcs::Ghost::Quest::processed_ = true;
	npcs::Ghost::Quest::depth = 4;
	spd::Bundle bundle;
	npcs::Ghost::Quest::storeInBundle(bundle);
	check(bundle.contains("sadGhost"),
	      "Ghost quest writes the sadGhost node");

	npcs::Ghost::Quest::reset();
	npcs::Ghost::Quest::restoreFromBundle(bundle);
	check(npcs::Ghost::Quest::spawned, "Ghost spawned round-trips");
	check(npcs::Ghost::Quest::given, "Ghost given round-trips");
	check(npcs::Ghost::Quest::processed_, "Ghost processed round-trips");
	checkEq(npcs::Ghost::Quest::depth, 4, "Ghost depth round-trips");
	checkEq(npcs::Ghost::Quest::type, 2, "Ghost type round-trips");
}

}  // namespace

int main() {
	testRegistry();
	testInstanceOfChains();
	testAlchemy();
	testSacrificialFire();
	testVaultFlameTraps();
	testNpcDefaults();
	testShopkeeper();
	testDirectableAlly();
	testMirrorImage();
	testPrismaticImage();
	testImpQuest();
	testBlacksmithQuest();
	testWandmakerQuest();
	testGhostQuest();

	resetWorld();
	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
