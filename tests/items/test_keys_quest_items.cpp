// Unit tests for the Wave 29A items:
//   * items/keys/{Key,IronKey,GoldenKey,CrystalKey,WornKey}.{h,cpp};
//   * items/quest/{CeremonialCandle,CorpseDust,DarkGold,DwarfToken,Embers,
//     ImpStatue}.{h,cpp} and CorpseDust's nested DustGhostSpawner/DustWraith.
//
// WHAT THIS PINS:
//   * every key: stackable + unique, depth (default 0 and the int
//     constructor), isUpgradable() = false, isIdentified() = true,
//     isSimilar() including the depth and class gates, the "depth" save key
//     and a Bundle round-trip, the Messages chain Key -> Item;
//   * every simple quest item: its flags, the always-identified /
//     never-upgradable answers, class identity and a Bundle round-trip;
//   * CeremonialCandle: THROW default action, the "aflame" save key and its
//     round-trip, the ritualPos static;
//   * CorpseDust: cursed/cursedKnown/unique, the empty actions() list and a
//     Bundle round-trip;
//   * DustGhostSpawner: revivePersists, the act() power model (reset when the
//     dust is gone, +1 per turn, capped at 2*wraiths when no spawn cell is
//     visible), the "spawnpower" save key and its round-trip;
//   * DustWraith: class identity, the "atk_count" save key and round-trip.
//
// NOT TESTED THROUGH THE REGISTRY: the checked-in generated registry still
// holds unportedClass() stubs for these classes until
// tools/gen_class_registry.py is rerun during integration, and duplicate
// registration keeps the FIRST entry, so newInstance() could abort. The
// SPD_REGISTER_CLASS calls are still in the .cpp files for that rerun, and the
// Bundle tests restore directly with restoreFromBundle().
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/CrystalKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/GoldenKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/Key.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/WornKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/CeremonialCandle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/CorpseDust.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DarkGold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DwarfToken.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/Embers.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/ImpStatue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace items = spdn::items;
namespace keys = items::keys;
namespace quest = items::quest;
namespace levels = spdn::levels;

const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kKey =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.Key";
const char* const kIronKey =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.IronKey";
const char* const kGoldenKey =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.GoldenKey";
const char* const kCrystalKey =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.CrystalKey";
const char* const kWornKey =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.WornKey";
const char* const kCeremonialCandle =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.CeremonialCandle";
const char* const kCorpseDust =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.CorpseDust";
const char* const kDustGhostSpawner =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest."
	"CorpseDust$DustGhostSpawner";
const char* const kDustWraith =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest."
	"CorpseDust$DustWraith";
const char* const kDarkGold =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.DarkGold";
const char* const kDwarfToken =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken";
const char* const kEmbers =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.Embers";
const char* const kImpStatue =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.ImpStatue";
const char* const kBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";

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

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: a w x h open floor, same shape as the other
// suites' fixtures (duplicated because check_includes forbids `../` includes).
class KeysQuestTestLevel final : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.KeysQuestTestLevel";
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

spd::Ref<KeysQuestTestLevel> g_level;
spd::Ref<actors::hero::Hero> g_hero;

actors::Char* heroProvider() {
	return g_hero.get();
}

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	g_level = nullptr;
	g_hero = nullptr;
}

// ---------------------------------------------------------------------------
// Keys
// ---------------------------------------------------------------------------

// isSimilar() gates on the exact class (Java: getClass() == item.getClass()),
// so the "different class" check must pair each key with another concrete key
// class: GoldenKey, except for GoldenKey itself, which pairs with IronKey.
template <class T>
struct OtherKeyClass {
	using type = keys::GoldenKey;
};
template <>
struct OtherKeyClass<keys::GoldenKey> {
	using type = keys::IronKey;
};

template <class T>
void checkKey(const char* name) {
	const spd::Ref<T> key = spd::makeRef<T>();

	check(std::strcmp(key->javaClassName(), name) == 0,
	      "key javaClassName");
	check(key->isInstanceOf(name), "key isInstanceOf itself");
	check(key->isInstanceOf(kKey), "key isInstanceOf Key");
	check(key->isInstanceOf(kItem), "key isInstanceOf Item");
	check(!key->isInstanceOf(kIronKey) || std::strcmp(name, kIronKey) == 0,
	      "key is not another key type");

	check(key->stackable, "key is stackable");
	check(key->unique, "key is unique");
	checkEq(key->depth, 0, "default depth is 0");
	check(!key->isUpgradable(), "key is not upgradable");
	check(key->isIdentified(), "key is always identified");

	const spd::Ref<T> deep = spd::makeRef<T>(3);
	checkEq(deep->depth, 3, "int constructor sets depth");
	check(key->isSimilar(*key), "a key is similar to itself");
	check(!key->isSimilar(*deep), "different depth is not similar");
	using Other = typename OtherKeyClass<T>::type;
	const spd::Ref<Other> other = spd::makeRef<Other>();
	check(!key->isSimilar(*other), "different key class is not similar");

	check(key->messageClass() != nullptr &&
	          std::strcmp(key->messageClass()->name, name) == 0,
	      "key messageClass name");
	check(key->messageClass()->superclass != nullptr &&
	          std::strcmp(key->messageClass()->superclass->name, kKey) == 0,
	      "key messageClass links to Key");

	spd::Bundle saved;
	deep->storeInBundle(saved);
	check(saved.contains("depth"), "the depth key is saved");
	checkEq(saved.getInt("depth"), 3, "saved depth");

	const spd::Ref<T> restored = spd::makeRef<T>();
	restored->restoreFromBundle(saved);
	checkEq(restored->depth, 3, "restored depth");
	check(restored->isSimilar(*deep), "restored key is similar");
}

void testKeys() {
	checkKey<keys::IronKey>(kIronKey);
	checkKey<keys::GoldenKey>(kGoldenKey);
	checkKey<keys::CrystalKey>(kCrystalKey);
	checkKey<keys::WornKey>(kWornKey);
}

// ---------------------------------------------------------------------------
// Simple quest items
// ---------------------------------------------------------------------------

template <class T>
void checkSimpleQuestItem(const char* name, bool stackable, bool unique) {
	const spd::Ref<T> item = spd::makeRef<T>();
	const std::string tag(name);

	check(std::strcmp(item->javaClassName(), name) == 0,
	      (tag + " javaClassName").c_str());
	check(item->isInstanceOf(name), (tag + " isInstanceOf itself").c_str());
	check(item->isInstanceOf(kItem), (tag + " isInstanceOf Item").c_str());
	check(item->stackable == stackable, (tag + " stackable").c_str());
	check(item->unique == unique, (tag + " unique").c_str());
	check(!item->isUpgradable(), (tag + " not upgradable").c_str());
	check(item->isIdentified(), (tag + " identified").c_str());

	const spd::Ref<T> other = spd::makeRef<T>();
	check(item->isSimilar(*other), (tag + " similar to its class").c_str());

	spd::Bundle saved;
	item->storeInBundle(saved);
	const spd::Ref<T> restored = spd::makeRef<T>();
	restored->restoreFromBundle(saved);
	check(restored->isSimilar(*item),
	      (tag + " bundle round-trip identity").c_str());
}

void testSimpleQuestItems() {
	checkSimpleQuestItem<quest::DarkGold>(kDarkGold, true, true);
	checkSimpleQuestItem<quest::DwarfToken>(kDwarfToken, true, true);
	checkSimpleQuestItem<quest::Embers>(kEmbers, false, true);
	checkSimpleQuestItem<quest::ImpStatue>(kImpStatue, true, true);
}

// ---------------------------------------------------------------------------
// CeremonialCandle
// ---------------------------------------------------------------------------

void testCeremonialCandle() {
	quest::CeremonialCandle::ritualPos = 42;
	checkEq(quest::CeremonialCandle::ritualPos, 42, "ritualPos is settable");
	quest::CeremonialCandle::ritualPos = 0;

	const spd::Ref<quest::CeremonialCandle> candle =
		spd::makeRef<quest::CeremonialCandle>();
	check(candle->stackable, "candle is stackable");
	check(candle->unique, "candle is unique");
	check(!candle->aflame, "a candle starts unlit");
	check(candle->defaultAction().equals(items::Item::AC_THROW),
	      "candle's default action is THROW");
	check(!candle->isUpgradable(), "candle is not upgradable");
	check(candle->isIdentified(), "candle is always identified");
	check(std::strcmp(candle->messageClass()->name, kCeremonialCandle) == 0,
	      "candle messageClass name");

	candle->aflame = true;
	spd::Bundle saved;
	candle->storeInBundle(saved);
	check(saved.contains("aflame"), "the aflame key is saved");
	check(saved.getBoolean("aflame"), "saved aflame");

	const spd::Ref<quest::CeremonialCandle> restored =
		spd::makeRef<quest::CeremonialCandle>();
	restored->restoreFromBundle(saved);
	check(restored->aflame, "restored aflame");
	check(restored->isSimilar(*candle), "restored candle identity");
}

// ---------------------------------------------------------------------------
// CorpseDust
// ---------------------------------------------------------------------------

void testCorpseDust() {
	const spd::Ref<quest::CorpseDust> dust = spd::makeRef<quest::CorpseDust>();
	check(dust->cursed, "corpse dust is cursed");
	check(dust->cursedKnown, "corpse dust's curse is known");
	check(dust->unique, "corpse dust is unique");
	check(!dust->stackable, "corpse dust is not stackable");
	check(!dust->isUpgradable(), "corpse dust is not upgradable");
	check(dust->isIdentified(), "corpse dust is always identified");
	check(dust->isInstanceOf(kCorpseDust),
	      "corpse dust isInstanceOf itself");
	check(dust->isInstanceOf(kItem), "corpse dust isInstanceOf Item");
	checkEq(dust->actions(nullptr).size(), 0, "no actions: it cannot be dropped");

	spd::Bundle saved;
	dust->storeInBundle(saved);
	const spd::Ref<quest::CorpseDust> restored =
		spd::makeRef<quest::CorpseDust>();
	restored->restoreFromBundle(saved);
	check(restored->cursed, "restored cursed");
	check(restored->cursedKnown, "restored cursedKnown");
	check(restored->isSimilar(*dust), "restored corpse dust identity");
}

// ---------------------------------------------------------------------------
// DustGhostSpawner / DustWraith
// ---------------------------------------------------------------------------

void testDustGhostSpawner() {
	resetWorld();
	g_level = spd::makeRef<KeysQuestTestLevel>();
	g_level->open(13, 9);
	spdn::Dungeon::level = g_level;
	g_hero = spd::makeRef<actors::hero::Hero>();
	g_hero->pos = 1 + 1 * 13;
	spdn::Dungeon::hero = g_hero;
	spdn::Dungeon::setHeroCharProvider(&heroProvider);

	const spd::Ref<quest::CorpseDust::DustGhostSpawner> spawner =
		spd::makeRef<quest::CorpseDust::DustGhostSpawner>();
	check(spawner->revivePersists, "the spawner survives revival");
	check(spawner->isInstanceOf(kDustGhostSpawner),
	      "spawner isInstanceOf itself");
	check(spawner->isInstanceOf(kBuff), "spawner isInstanceOf Buff");
	check(std::strcmp(spawner->messageClass()->name, kDustGhostSpawner) == 0,
	      "spawner messageClass name");

	// Attached to the hero with no CorpseDust in the belongings: the power
	// resets (the dust is gone).
	spawner->target = g_hero.get();
	spawner->spawnPower = 5;
	check(spawner->act(), "act() keeps running");
	checkEq(spawner->spawnPower, 0, "no dust in the belongings resets power");

	// No target: power grows one per turn and is capped at 2*wraiths when no
	// spawn cell is visible (heroFOV is all zero on the fresh level).
	spawner->target = nullptr;
	check(spawner->act(), "act() keeps running (turn 1)");
	checkEq(spawner->spawnPower, 1, "one point after the first turn");
	check(spawner->act(), "act() keeps running (turn 2)");
	checkEq(spawner->spawnPower, 2, "two points after the second turn");
	check(spawner->act(), "act() keeps running (turn 3)");
	checkEq(spawner->spawnPower, 2, "power is capped at 2*wraiths");

	// Save round-trip.
	spawner->spawnPower = 7;
	spd::Bundle saved;
	spawner->storeInBundle(saved);
	check(saved.contains("spawnpower"), "the spawnpower key is saved");
	const spd::Ref<quest::CorpseDust::DustGhostSpawner> restored =
		spd::makeRef<quest::CorpseDust::DustGhostSpawner>();
	restored->restoreFromBundle(saved);
	checkEq(restored->spawnPower, 7, "restored spawnpower");

	resetWorld();
}

void testDustWraith() {
	const spd::Ref<quest::CorpseDust::DustWraith> wraith =
		spd::makeRef<quest::CorpseDust::DustWraith>();
	check(std::strcmp(wraith->javaClassName(), kDustWraith) == 0,
	      "dust wraith javaClassName");
	checkEq(wraith->atkCount, 0, "no attacks yet");

	wraith->atkCount = 2;
	spd::Bundle saved;
	wraith->storeInBundle(saved);
	check(saved.contains("atk_count"), "the atk_count key is saved");
	const spd::Ref<quest::CorpseDust::DustWraith> restored =
		spd::makeRef<quest::CorpseDust::DustWraith>();
	restored->restoreFromBundle(saved);
	checkEq(restored->atkCount, 2, "restored atkCount");
}

}  // namespace

int main() {
	testKeys();
	testSimpleQuestItems();
	testCeremonialCandle();
	testCorpseDust();
	testDustGhostSpawner();
	testDustWraith();

	if (g_failures == 0) {
		std::printf("test_keys_quest_items: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_keys_quest_items: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
