// Unit tests for the Wave 27A core progression & survival items:
//   * TengusMask, KingsCrown, Amulet, Ankh and Dewdrop
//     (src/game/.../items/{TengusMask,KingsCrown,Amulet,Ankh,Dewdrop}.{h,cpp}).
//
// WHAT THIS PINS:
//   * the item identities and flags: stackability, uniqueness, default
//     actions, isUpgradable()/isIdentified(), javaClassName()/messageClass()
//     chains and the baked English names;
//   * actions(): WEAR for the mask and crown, END for the amulet, and BLESS
//     for a full, unblessed ankh's waterskin (and only then);
//   * Ankh: bless()/isBlessed(), execute(BLESS) emptying the waterskin and
//     setting the flag, the desc_blessed text, value() and the "blessed"
//     bundle key (including the missing-key default false);
//   * Dewdrop: the one-per-stack quantity clamp, merge(), stackable/
//     dropsDownHeap, the Waterskin absorption branch, the direct heal
//     branch, the already-full refusal, the forced heal on an exit tile and
//     the SHIELDING_DEW talent's Barrier overflow (including the cap);
//   * Bundle round-trips for every class (direct: the checked-in generated
//     registry still holds unportedClass() stubs for these names until
//     tools/gen_class_registry.py is rerun during integration, and duplicate
//     registration keeps the FIRST entry, so newInstance() could abort).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Amulet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Dewdrop.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KingsCrown.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/TengusMask.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Waterskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace messages = spdn::messages;

const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kTengusMask =
	"com.shatteredpixel.shatteredpixeldungeon.items.TengusMask";
const char* const kKingsCrown =
	"com.shatteredpixel.shatteredpixeldungeon.items.KingsCrown";
const char* const kAmulet =
	"com.shatteredpixel.shatteredpixeldungeon.items.Amulet";
const char* const kAnkh =
	"com.shatteredpixel.shatteredpixeldungeon.items.Ankh";
const char* const kDewdrop =
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";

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
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: a w x h open floor. Same shape as the other
// suites' fixtures (duplicated because check_includes forbids `../` includes).
class Wave27TestLevel final : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wave27TestLevel";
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

spd::Ref<Wave27TestLevel> g_level;
spd::Ref<actors::hero::Hero> g_hero;

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	g_level = nullptr;
	g_hero = nullptr;
}

// Installs an open 13x9 level; the hero is only created on demand.
void openLevel() {
	resetWorld();
	g_level = spd::makeRef<Wave27TestLevel>();
	g_level->open(13, 9);
	spdn::Dungeon::level = g_level;
}

spd::Ref<actors::hero::Hero> makeHero() {
	g_hero = spd::makeRef<actors::hero::Hero>();
	g_hero->pos = 1 + 1 * 13;
	return g_hero;
}

actors::Char* heroProvider() {
	return g_hero.get();
}

// ---------------------------------------------------------------------------
// TengusMask
// ---------------------------------------------------------------------------

void testTengusMask() {
	const spd::Ref<items::TengusMask> mask =
		spd::makeRef<items::TengusMask>();

	check(!mask->stackable, "TengusMask is not stackable");
	check(mask->unique, "TengusMask is unique");
	checkStr(mask->defaultAction(), "WEAR", "TengusMask default action");
	checkEq(mask->image(), spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::MASK, "image is MASK");
	check(!mask->isUpgradable(), "TengusMask is not upgradable");
	check(mask->isIdentified(), "TengusMask is always identified");

	check(std::strcmp(mask->javaClassName(), kTengusMask) == 0,
	      "TengusMask javaClassName");
	check(mask->isInstanceOf(kTengusMask), "isInstanceOf(TengusMask)");
	check(mask->isInstanceOf(kItem), "isInstanceOf(Item)");
	check(!mask->isInstanceOf(kKingsCrown), "not a KingsCrown");
	check(mask->messageClass() != nullptr &&
	          std::strcmp(mask->messageClass()->name, kTengusMask) == 0,
	      "TengusMask messageClass name");
	checkStr(mask->name(), "Tengu's mask", "TengusMask name");

	const spd::ArrayList<spd::String> actions = mask->actions(nullptr);
	checkEq(actions.size(), 3, "TengusMask offers DROP, THROW and WEAR");
	checkStr(actions.get(0), "DROP", "action 0 is DROP");
	checkStr(actions.get(1), "THROW", "action 1 is THROW");
	checkStr(actions.get(2), "WEAR", "action 2 is WEAR");

	mask->quantity(2);
	mask->levelKnown = true;
	spd::Bundle saved;
	mask->storeInBundle(saved);
	items::TengusMask restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.quantity(), 2, "TengusMask restored quantity");
	check(restored.levelKnown, "TengusMask restored levelKnown");
	check(restored.isSimilar(*mask), "TengusMask restored identity");
}

// ---------------------------------------------------------------------------
// KingsCrown
// ---------------------------------------------------------------------------

void testKingsCrown() {
	resetWorld();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	const spd::Ref<items::KingsCrown> crown =
		spd::makeRef<items::KingsCrown>();

	check(!crown->stackable, "KingsCrown is not stackable");
	check(crown->unique, "KingsCrown is unique");
	checkStr(crown->defaultAction(), "WEAR", "KingsCrown default action");
	check(!crown->isUpgradable(), "KingsCrown is not upgradable");
	check(crown->isIdentified(), "KingsCrown is always identified");
	check(std::strcmp(crown->javaClassName(), kKingsCrown) == 0,
	      "KingsCrown javaClassName");
	check(crown->isInstanceOf(kItem), "KingsCrown isInstanceOf(Item)");
	checkStr(crown->name(), "Dwarf King's crown", "KingsCrown name");

	const spd::ArrayList<spd::String> actions = crown->actions(hero.get());
	checkEq(actions.size(), 3, "KingsCrown offers DROP, THROW and WEAR");
	checkStr(actions.get(2), "WEAR", "WEAR is appended last");

	// execute(WEAR) with no armor only logs "naked" (GLog unported): the
	// ability slot stays empty.
	crown->execute(hero.get(), "WEAR");
	check(hero->armorAbility == nullptr,
	      "no armor: the ability slot is untouched");

	spd::Bundle saved;
	crown->quantity(3);
	crown->storeInBundle(saved);
	items::KingsCrown restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.quantity(), 3, "KingsCrown restored quantity");
}

// ---------------------------------------------------------------------------
// Amulet
// ---------------------------------------------------------------------------

void testAmulet() {
	resetWorld();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	const spd::Ref<items::Amulet> amulet = spd::makeRef<items::Amulet>();

	check(amulet->unique, "Amulet is unique");
	check(amulet->isIdentified(), "Amulet is always identified");
	check(!amulet->isUpgradable(), "Amulet is not upgradable");
	check(std::strcmp(amulet->javaClassName(), kAmulet) == 0,
	      "Amulet javaClassName");
	check(amulet->isInstanceOf(kItem), "Amulet isInstanceOf(Item)");
	checkStr(amulet->name(), "amulet of yendor", "Amulet name");

	const spd::ArrayList<spd::String> actions = amulet->actions(hero.get());
	checkEq(actions.size(), 3, "Amulet offers DROP, THROW and END");
	checkStr(actions.get(2), "END", "END is appended last");

	const spd::String base =
		messages::Messages::get(amulet->messageClass(), "desc");
	const spd::String origins =
		messages::Messages::get(amulet->messageClass(), "desc_origins");
	const spd::String wantOrigins = base + "\n\n" + origins;

	checkStr(amulet->desc(), wantOrigins.c_str(),
	         "desc without a hero is the origins text");
	spdn::Dungeon::hero = hero;
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	checkStr(amulet->desc(), wantOrigins.c_str(),
	         "no AscensionChallenge in this build: still origins");

	spd::Bundle saved;
	amulet->quantity(2);
	amulet->cursedKnown = true;
	amulet->storeInBundle(saved);
	items::Amulet restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.quantity(), 2, "Amulet restored quantity");
	check(restored.cursedKnown, "Amulet restored cursedKnown");
}

// ---------------------------------------------------------------------------
// Ankh
// ---------------------------------------------------------------------------

void testAnkhProperties() {
	const spd::Ref<items::Ankh> ankh = spd::makeRef<items::Ankh>();

	check(ankh->bones, "Ankh is a bones item");
	check(!ankh->isUpgradable(), "Ankh is not upgradable");
	check(ankh->isIdentified(), "Ankh is always identified");
	check(!ankh->isBlessed(), "a fresh Ankh is not blessed");
	checkEq(ankh->value(), 50, "value of one ankh");
	ankh->quantity(3);
	checkEq(ankh->value(), 150, "value scales with quantity");
	check(std::strcmp(ankh->javaClassName(), kAnkh) == 0,
	      "Ankh javaClassName");
	check(ankh->isInstanceOf(kItem), "Ankh isInstanceOf(Item)");
	checkStr(ankh->name(), "ankh", "Ankh name");
	const spd::String plainDesc =
		messages::Messages::get(ankh->messageClass(), "desc");
	const spd::String blessedDesc =
		messages::Messages::get(ankh->messageClass(), "desc_blessed");
	checkStr(ankh->desc(), plainDesc.c_str(), "unblessed desc is Item's");

	ankh->bless();
	check(ankh->isBlessed(), "bless() sets the flag");
	checkStr(ankh->desc(), blessedDesc.c_str(),
	         "blessed desc is desc_blessed");
}

void testAnkhActionsAndExecute() {
	resetWorld();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	const spd::Ref<items::Waterskin> skin = spd::makeRef<items::Waterskin>();
	hero->belongings.backpack.items.add(skin);
	const spd::Ref<items::Ankh> ankh = spd::makeRef<items::Ankh>();

	spd::ArrayList<spd::String> actions = ankh->actions(hero.get());
	checkEq(actions.size(), 2, "an empty waterskin offers no BLESS");

	skin->fill();
	actions = ankh->actions(hero.get());
	checkEq(actions.size(), 3, "a full waterskin offers BLESS");
	checkStr(actions.get(2), "BLESS", "BLESS is appended last");

	ankh->execute(hero.get(), items::Ankh::AC_BLESS);
	check(ankh->isBlessed(), "execute(BLESS) blesses the ankh");
	checkEq(skin->volume, 0, "execute(BLESS) empties the waterskin");

	actions = ankh->actions(hero.get());
	checkEq(actions.size(), 2, "a blessed ankh offers no second BLESS");

	// execute(BLESS) only needs a waterskin to EXIST, not to be full: Java
	// does not re-check the actions() gate.
	const spd::Ref<items::Ankh> quirk = spd::makeRef<items::Ankh>();
	quirk->execute(hero.get(), items::Ankh::AC_BLESS);
	check(quirk->isBlessed(),
	      "execute(BLESS) blesses even with an empty waterskin");

	// No waterskin at all: nothing happens.
	const spd::Ref<actors::hero::Hero> bare =
		spd::makeRef<actors::hero::Hero>();
	const spd::Ref<items::Ankh> other = spd::makeRef<items::Ankh>();
	other->execute(bare.get(), items::Ankh::AC_BLESS);
	check(!other->isBlessed(), "no waterskin, no blessing");
}

void testAnkhBundle() {
	const spd::Ref<items::Ankh> ankh = spd::makeRef<items::Ankh>();
	ankh->bless();
	spd::Bundle saved;
	ankh->storeInBundle(saved);
	check(saved.getBoolean("blessed"), "the blessed key is written");
	check(saved.contains("blessed"), "the blessed key is present");

	items::Ankh restored;
	restored.restoreFromBundle(saved);
	check(restored.isBlessed(), "the blessed state round-trips");

	// A missing key restores Java's optBoolean default, false.
	spd::Bundle empty;
	items::Ankh fresh;
	fresh.restoreFromBundle(empty);
	check(!fresh.isBlessed(), "missing blessed restores false");
}

// ---------------------------------------------------------------------------
// Dewdrop
// ---------------------------------------------------------------------------

void testDewdropProperties() {
	items::Dewdrop dew;

	check(dew.stackable, "Dewdrop is stackable");
	check(dew.dropsDownHeap, "Dewdrop drops down the heap");
	check(!dew.isUpgradable(), "Dewdrop is not upgradable");
	check(dew.isIdentified(), "Dewdrop is always identified");
	check(std::strcmp(dew.javaClassName(), kDewdrop) == 0,
	      "Dewdrop javaClassName");
	check(dew.isInstanceOf(kItem), "Dewdrop isInstanceOf(Item)");
	checkStr(dew.name(), "dewdrop", "Dewdrop name");
}

void testDewdropQuantityAndMerge() {
	items::Dewdrop dew;
	checkEq(dew.quantity(), 1, "a fresh dewdrop has quantity 1");

	dew.quantity(5);
	checkEq(dew.quantity(), 1, "quantity clamps to one per stack");
	dew.quantity(0);
	checkEq(dew.quantity(), 0, "quantity 0 is kept");
	dew.quantity(-2);
	checkEq(dew.quantity(), -2, "Math.min(-2, 1) keeps the negative value");

	items::Dewdrop a;
	items::Dewdrop b;
	a.merge(b);
	checkEq(a.quantity(), 1, "merge keeps one in the merged stack");
	checkEq(b.quantity(), 0, "merge empties the other stack");

	items::Dewdrop c;
	items::Ankh ankh;
	c.merge(ankh);
	checkEq(c.quantity(), 1, "merging a different class changes nothing");
	checkEq(ankh.quantity(), 1, "the other item is untouched");
}

void testDewdropPickupFillsWaterskin() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	const spd::Ref<items::Waterskin> skin = spd::makeRef<items::Waterskin>();
	hero->belongings.backpack.items.add(skin);
	const spd::Ref<items::Dewdrop> dew = spd::makeRef<items::Dewdrop>();

	check(dew->doPickUp(hero.get(), 5),
	      "a pickup with a non-full waterskin succeeds");
	checkEq(skin->volume, 1, "the waterskin absorbed the dewdrop");
	checkEq(hero->HP, hero->HT, "the hero was not healed");
}

void testDewdropPickupHeals() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	hero->HT = 100;
	hero->HP = 90;
	const spd::Ref<items::Dewdrop> dew = spd::makeRef<items::Dewdrop>();

	// 5% of 100 per drop: the hero heals 5 and is not full afterwards.
	check(dew->doPickUp(hero.get(), 5), "the pickup at partial HP succeeds");
	checkEq(hero->HP, 95, "one drop heals 5% of HT");
}

void testDewdropPickupAlreadyFull() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	hero->HT = 100;
	hero->HP = 100;
	const spd::Ref<items::Dewdrop> dew = spd::makeRef<items::Dewdrop>();

	check(!dew->doPickUp(hero.get(), 5),
	      "full health on normal terrain refuses the pickup");
	checkEq(hero->HP, 100, "nothing is healed");
}

void testDewdropPickupForcedOnExit() {
	openLevel();
	g_level->map[5] = levels::Terrain::EXIT;
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	hero->HT = 100;
	hero->HP = 100;
	const spd::Ref<items::Dewdrop> dew = spd::makeRef<items::Dewdrop>();

	check(dew->doPickUp(hero.get(), 5),
	      "an exit tile forces the pickup at full health");
}

void testDewdropShieldingTalent() {
	openLevel();
	const spd::Ref<actors::hero::Hero> hero = makeHero();
	hero->HT = 100;
	hero->HP = 95;

	spd::LinkedHashMap<actors::hero::Talent, int32_t> tier;
	tier.put(actors::hero::Talent::SHIELDING_DEW, 1);
	hero->talents.add(tier);

	// effect = round(100*0.05*5) = 25, heal = 5, shield = 20;
	// maxShield = round(100*0.2*1) = 20 -> the whole overflow is shielded.
	check(items::Dewdrop::consumeDew(5, hero.get(), false),
	      "consumeDew with the shielding talent succeeds");
	checkEq(hero->HP, 100, "the hero heals up to max HP");
	const spd::Ref<buffs::Buff> barrier = hero->buff(kBarrier);
	check(barrier != nullptr, "the overflow became a Barrier");
	if (barrier != nullptr) {
		checkEq(static_cast<buffs::Barrier*>(barrier.get())->shielding(), 20,
		        "the Barrier shields the overflow");
	}

	// At full HP the next burst has no heal and the Barrier is capped, so
	// nothing happens and the non-forced call reports "already full".
	check(!items::Dewdrop::consumeDew(5, hero.get(), false),
	      "a capped Barrier and full HP refuse the burst");
	if (barrier != nullptr) {
		checkEq(static_cast<buffs::Barrier*>(barrier.get())->shielding(), 20,
		        "the Barrier stays at its cap");
	}
}

void testDewdropBundle() {
	const spd::Ref<items::Dewdrop> dew = spd::makeRef<items::Dewdrop>();
	spd::Bundle saved;
	dew->storeInBundle(saved);
	items::Dewdrop restored;
	restored.restoreFromBundle(saved);
	checkEq(restored.quantity(), 1, "Dewdrop restored quantity");
	check(restored.isSimilar(*dew), "Dewdrop restored identity");
}

}  // namespace

int main() {
	testTengusMask();
	testKingsCrown();
	testAmulet();
	testAnkhProperties();
	testAnkhActionsAndExecute();
	testAnkhBundle();
	testDewdropProperties();
	testDewdropQuantityAndMerge();
	testDewdropPickupFillsWaterskin();
	testDewdropPickupHeals();
	testDewdropPickupAlreadyFull();
	testDewdropPickupForcedOnExit();
	testDewdropShieldingTalent();
	testDewdropBundle();

	if (g_failures == 0) {
		std::printf("test_wave27_items: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave27_items: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
