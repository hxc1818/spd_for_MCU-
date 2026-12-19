// Wave 58 lane A: the equip/unequip paths and the equipped-transmutation
// branch.
//
// WHAT THIS PINS
//  1. EquipableItem::doUnequip (EquipableItem.java:124-153): the cursed
//     refusal, the lost-inventory refusal (and its keptThroughLostInventory
//     escape), the collect-into-backpack path, the quickslot clear, and the
//     drop path when collect is false (with a real Level).
//  2. KindOfWeapon::doEquip (KindOfWeapon.java:105-159): equipping, replacing
//     the old weapon (which is collected), the cursed re-equip, and the
//     failure path where a cursed old weapon refuses and the new one returns
//     to the backpack.
//  3. KindOfWeapon::equipSecondary (:161-206): the second-weapon slot, the
//     backpack capacity penalty, replacement of an existing second weapon,
//     and doUnequip clearing only the second-weapon slot.
//  4. EquipableItem::execute's quickslot reassignment (:69-92): the EQUIP
//     branch restores the item's own slot, or the slot of the item it
//     replaced.
//  5. Armor::doEquip/doUnequip (Armor.java:231-299, :351-368): equipping,
//     replacing an old armor (collected), cursed equip and refusal, and the
//     real unequip path clearing the armor slot.
//  6. ScrollOfTransmutation::onItemSelected's equipped branch
//     (ScrollOfTransmutation.java:111-126): a weapon in the primary slot is
//     unequipped and its replacement equipped, a weapon in the second slot is
//     swapped with equipSecondary, and the equip time is cancelled.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit on
// failure.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTransmutation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Annoying.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Dazzling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Displacing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Explosive.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Friendly.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Polarized.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Pressurized.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Sacrificial.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Wayward.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Wondrous.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blooming.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Chilling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Corrupting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Elastic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Eldritch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Grim.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Kinetic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Lucky.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Projecting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Shocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Unstable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vampiric.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Venomous.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vorpal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Cudgel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Gloves.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Rapier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingKnife.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingSpike.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingStone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/Dart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace weapon_ns = items::weapon;
namespace melee = weapon_ns::melee;
namespace missiles = weapon_ns::missiles;
namespace armor_ns = items::armor;
namespace scrolls = items::scrolls;

// ---------------------------------------------------------------------------
// Family registry anchors
// ---------------------------------------------------------------------------
// The transmute roll instantiates weapon enchantments, weapon curses and the
// tier-1 weapon tables BY NAME, so the defining TUs are only reachable through
// the registry. The ClassAnchor<K>::value mechanism in Bundle.h does not
// survive clang: the generated kAnchor_* variables have internal linkage
// (anonymous namespace) and clang discards them as unused, so nothing in that
// TU references the registration TUs. An explicit instantiation cannot be
// added to the SPD_REGISTER_CLASS macro either: it must be at namespace scope
// in a namespace enclosing spd, while the macro is used inside nested
// namespaces (clang: "explicit instantiation of 'ClassAnchor' not in a
// namespace enclosing 'spd'"). So every class the roll can pick gets one
// strong, never-invoked factory here -- the test_wave56_level_tails.cpp
// pattern -- and main() reads the volatile array.
using RegistryAnchorFactory = void* (*)();

RegistryAnchorFactory volatile const kRegistryAnchors[] = {
	// Melee tier 1 (Generator WEP_T1 table).
	[]() -> void* { return new melee::WornShortsword(); },
	[]() -> void* { return new melee::MagesStaff(); },
	[]() -> void* { return new melee::Dagger(); },
	[]() -> void* { return new melee::Gloves(); },
	[]() -> void* { return new melee::Rapier(); },
	[]() -> void* { return new melee::Cudgel(); },
	// Missile tier 1 (Generator MIS_T1 table).
	[]() -> void* { return new missiles::ThrowingStone(); },
	[]() -> void* { return new missiles::ThrowingKnife(); },
	[]() -> void* { return new missiles::ThrowingSpike(); },
	[]() -> void* { return new missiles::darts::Dart(); },
	// Weapon curses (10).
	[]() -> void* { return new weapon_ns::curses::Annoying(); },
	[]() -> void* { return new weapon_ns::curses::Dazzling(); },
	[]() -> void* { return new weapon_ns::curses::Displacing(); },
	[]() -> void* { return new weapon_ns::curses::Explosive(); },
	[]() -> void* { return new weapon_ns::curses::Friendly(); },
	[]() -> void* { return new weapon_ns::curses::Polarized(); },
	[]() -> void* { return new weapon_ns::curses::Pressurized(); },
	[]() -> void* { return new weapon_ns::curses::Sacrificial(); },
	[]() -> void* { return new weapon_ns::curses::Wayward(); },
	[]() -> void* { return new weapon_ns::curses::Wondrous(); },
	// Weapon enchantments (5 common, 8 uncommon, 4 rare).
	[]() -> void* { return new weapon_ns::enchantments::Blazing(); },
	[]() -> void* { return new weapon_ns::enchantments::Blocking(); },
	[]() -> void* { return new weapon_ns::enchantments::Blooming(); },
	[]() -> void* { return new weapon_ns::enchantments::Chilling(); },
	[]() -> void* { return new weapon_ns::enchantments::Corrupting(); },
	[]() -> void* { return new weapon_ns::enchantments::Crystal(); },
	[]() -> void* { return new weapon_ns::enchantments::Elastic(); },
	[]() -> void* { return new weapon_ns::enchantments::Eldritch(); },
	[]() -> void* { return new weapon_ns::enchantments::Grim(); },
	[]() -> void* { return new weapon_ns::enchantments::Kinetic(); },
	[]() -> void* { return new weapon_ns::enchantments::Lucky(); },
	[]() -> void* { return new weapon_ns::enchantments::Projecting(); },
	[]() -> void* { return new weapon_ns::enchantments::Shocking(); },
	[]() -> void* { return new weapon_ns::enchantments::Unstable(); },
	[]() -> void* { return new weapon_ns::enchantments::Vampiric(); },
	[]() -> void* { return new weapon_ns::enchantments::Venomous(); },
	[]() -> void* { return new weapon_ns::enchantments::Vorpal(); },
};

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

// The no-exceptions abort has no stack trace, so a marker before each step
// tells a CI log which call aborted.
void step(const char* name) {
	std::fprintf(stderr, "[step] %s\n", name);
}

// The smallest concrete Level (Level is abstract in Java too); same shape as
// test_armor_curses.cpp's.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testwave58equip.TestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

void resetWorld() {
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::depth = 1;
	spdn::Dungeon::quickslot.reset();
	actors::Actor::clear();
	spd::game::com::watabou::utils::Random::resetGenerators();
}

spd::Ref<heroes::Hero> installHero() {
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->pos = 9;
	spdn::Dungeon::hero = hero;
	return hero;
}

spd::Ref<TestLevel> installLevel() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	constexpr int kSize = 8;
	level->setSize(kSize, kSize);
	level->map.assign(static_cast<size_t>(kSize * kSize),
	                  levels::Terrain::EMPTY);
	level->buildFlagMaps();
	level->heroFOV.assign(static_cast<size_t>(kSize * kSize), 0);
	level->visited.assign(static_cast<size_t>(kSize * kSize), 0);
	spdn::Dungeon::level = level;
	return level;
}

// ---------------------------------------------------------------------------
// 1. EquipableItem::doUnequip
// ---------------------------------------------------------------------------

void testUnequipCollectsKeepsQuickslot() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<melee::Dagger> dagger = spd::makeRef<melee::Dagger>();
	dagger->collect(&hero->belongings.backpack);
	check(dagger->doEquip(hero.get()), "Dagger equips");
	check(hero->belongings.weapon_.get() == dagger.get(),
	      "doEquip installed the primary weapon");

	spdn::Dungeon::quickslot.setSlot(4, dagger);
	check(dagger->doUnequip(hero.get(), true), "doUnequip(collect) succeeds");
	check(hero->belongings.weapon_ == nullptr,
	      "KindOfWeapon::doUnequip cleared the primary slot");
	check(hero->belongings.backpack.contains(dagger.get()),
	      "the unequipped weapon was collected");
	// Java only clears the quickslot when the item leaves the hero; a
	// collected item stays with them and keeps its slot.
	check(spdn::Dungeon::quickslot.getItem(4).get() == dagger.get(),
	      "a collected unequip keeps the quickslot entry");
}

void testUnequipCursedRefusal() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<melee::Dagger> dagger = spd::makeRef<melee::Dagger>();
	dagger->cursed = true;
	dagger->cursedKnown = true;
	dagger->collect(&hero->belongings.backpack);
	check(dagger->doEquip(hero.get()), "a cursed weapon still equips");
	check(hero->belongings.weapon_.get() == dagger.get(),
	      "the cursed weapon is equipped");

	check(!dagger->doUnequip(hero.get(), true),
	      "a cursed weapon refuses to unequip without MagicImmune");
	check(hero->belongings.weapon_.get() == dagger.get(),
	      "the refusal leaves it equipped");

	dagger->cursed = false;
	check(dagger->doUnequip(hero.get(), true),
	      "once uncursed it unequips");
	check(hero->belongings.weapon_ == nullptr, "the slot is cleared");
}

void testUnequipLostInventory() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<melee::Dagger> dagger = spd::makeRef<melee::Dagger>();
	dagger->cursed = true;
	dagger->collect(&hero->belongings.backpack);
	check(dagger->doEquip(hero.get()), "the cursed weapon equips");

	// Java's gate refuses only when the item is KEPT through the lost
	// inventory: `!hero.belongings.lostInventory() || keptThroughLostInventory()`.
	// A lost, unkept item is going to be lost anyway, so the unequip runs.
	hero->belongings.lostInventory(true);
	check(dagger->doUnequip(hero.get(), true),
	      "a lost, unkept inventory does not gate the unequip");
	check(hero->belongings.weapon_ == nullptr, "the slot is cleared");

	check(dagger->doEquip(hero.get()), "the dagger re-equips");
	dagger->keptThoughLostInvent = true;
	check(!dagger->doUnequip(hero.get(), true),
	      "keptThroughLostInventory keeps the cursed gate");
	check(hero->belongings.weapon_.get() == dagger.get(),
	      "the kept cursed weapon stays equipped");
	dagger->keptThoughLostInvent = false;
	hero->belongings.lostInventory(false);
	dagger->cursed = false;
	check(dagger->doUnequip(hero.get(), true), "finally unequips");
}

void testUnequipWithoutCollecting() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<melee::Dagger> dagger = spd::makeRef<melee::Dagger>();
	dagger->collect(&hero->belongings.backpack);
	check(dagger->doEquip(hero.get()), "Dagger equips");
	spdn::Dungeon::quickslot.setSlot(1, dagger);

	check(dagger->doUnequip(hero.get(), false, false),
	      "doUnequip(no collect, no single) succeeds");
	check(hero->belongings.weapon_ == nullptr, "the slot is cleared");
	check(!hero->belongings.backpack.contains(dagger.get()),
	      "a no-collect unequip does not put it in the backpack");
	check(spdn::Dungeon::quickslot.getItem(1) == nullptr,
	      "a no-collect unequip clears the quickslot");
	check(level->heaps.get(hero->pos) == nullptr,
	      "a no-collect unequip does not drop it either (Java drops only "
	      "when collect is true and the bag refuses)");
}

void testDropUnequipsThenDrops() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<melee::Dagger> dagger = spd::makeRef<melee::Dagger>();
	dagger->collect(&hero->belongings.backpack);
	check(dagger->doEquip(hero.get()), "Dagger equips");

	// EquipableItem::doDrop: doUnequip(collect=false) then Item::doDrop.
	dagger->doDrop(hero.get());
	check(hero->belongings.weapon_ == nullptr, "doDrop cleared the slot");

	const spd::Ref<items::Heap> heap = level->heaps.get(hero->pos);
	check(heap != nullptr, "doDrop dropped the item at the hero's cell");
	check(heap != nullptr && heap->peek().get() == dagger.get(),
	      "the dropped heap holds the unequipped weapon");
}

// ---------------------------------------------------------------------------
// 2. KindOfWeapon::doEquip
// ---------------------------------------------------------------------------

void testEquipReplacesOldWeapon() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<melee::Dagger> oldWeapon = spd::makeRef<melee::Dagger>();
	oldWeapon->collect(&hero->belongings.backpack);
	check(oldWeapon->doEquip(hero.get()), "the old weapon equips");

	const spd::Ref<missiles::ThrowingKnife> fresh =
		spd::makeRef<missiles::ThrowingKnife>();
	fresh->collect(&hero->belongings.backpack);
	check(fresh->doEquip(hero.get()), "the new weapon equips over it");
	check(hero->belongings.weapon_.get() == fresh.get(),
	      "the new weapon is in the primary slot");
	check(hero->belongings.backpack.contains(oldWeapon.get()),
	      "the replaced weapon was collected");
	check(!hero->belongings.backpack.contains(fresh.get()),
	      "the new weapon left the backpack");
}

void testEquipFailsUnderCursedWeapon() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<melee::Dagger> cursed = spd::makeRef<melee::Dagger>();
	cursed->cursed = true;
	cursed->cursedKnown = true;
	step("  cursed->collect");
	cursed->collect(&hero->belongings.backpack);
	step("  cursed->doEquip");
	check(cursed->doEquip(hero.get()), "the cursed weapon equips");

	step("  fresh->makeRef");
	const spd::Ref<missiles::ThrowingKnife> fresh =
		spd::makeRef<missiles::ThrowingKnife>();
	step("  fresh->collect");
	fresh->collect(&hero->belongings.backpack);
	step("  fresh->doEquip (must fail on the cursed old weapon)");
	check(!fresh->doEquip(hero.get()),
	      "a new weapon cannot equip while the old one is cursed");
	step("  post-checks");
	check(hero->belongings.weapon_.get() == cursed.get(),
	      "the cursed weapon stays equipped");
	check(hero->belongings.backpack.contains(fresh.get()),
	      "the failed weapon went back to the backpack");
}

// ---------------------------------------------------------------------------
// 3. KindOfWeapon::equipSecondary / doUnequip's dual-wield slot rules
// ---------------------------------------------------------------------------

void testEquipSecondary() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<melee::Dagger> primary = spd::makeRef<melee::Dagger>();
	primary->collect(&hero->belongings.backpack);
	check(primary->doEquip(hero.get()), "a primary weapon equips");

	const spd::Ref<missiles::ThrowingKnife> second =
		spd::makeRef<missiles::ThrowingKnife>();
	second->collect(&hero->belongings.backpack);
	const int32_t capBefore = hero->belongings.backpack.capacity();

	check(second->equipSecondary(hero.get()), "equipSecondary succeeds");
	check(hero->belongings.secondWep_.get() == second.get(),
	      "the second weapon is installed");
	checkEq(hero->belongings.backpack.capacity(), capBefore - 1,
	        "the backpack loses one slot while a second weapon is equipped");
	check(hero->belongings.weapon_.get() == primary.get(),
	      "the primary slot is untouched");

	check(second->doUnequip(hero.get(), true),
	      "the second weapon unequips");
	check(hero->belongings.secondWep_ == nullptr,
	      "only the second-weapon slot is cleared");
	check(hero->belongings.weapon_.get() == primary.get(),
	      "the primary weapon stays equipped");
	checkEq(hero->belongings.backpack.capacity(), capBefore,
	        "the backpack slot comes back");
}

void testEquipSecondaryReplaces() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<missiles::ThrowingKnife> first =
		spd::makeRef<missiles::ThrowingKnife>();
	first->collect(&hero->belongings.backpack);
	check(first->equipSecondary(hero.get()), "the first second weapon equips");

	const spd::Ref<melee::Dagger> second = spd::makeRef<melee::Dagger>();
	second->collect(&hero->belongings.backpack);
	check(second->equipSecondary(hero.get()),
	      "a new second weapon equips over the old one");
	check(hero->belongings.secondWep_.get() == second.get(),
	      "the new second weapon is installed");
	check(hero->belongings.backpack.contains(first.get()),
	      "the replaced second weapon was collected");
}

// ---------------------------------------------------------------------------
// 4. EquipableItem::execute's quickslot reassignment
// ---------------------------------------------------------------------------

void testExecuteKeepsQuickslot() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<missiles::ThrowingKnife> knife =
		spd::makeRef<missiles::ThrowingKnife>();
	knife->collect(&hero->belongings.backpack);
	spdn::Dungeon::quickslot.setSlot(2, knife);

	knife->execute(hero.get(), spd::String(items::EquipableItem::AC_EQUIP));
	check(hero->belongings.weapon_.get() == knife.get(),
	      "execute(EQUIP) equipped the item");
	check(spdn::Dungeon::quickslot.getItem(2).get() == knife.get(),
	      "execute(EQUIP) restored the item's own quickslot");

	knife->execute(hero.get(), spd::String(items::EquipableItem::AC_UNEQUIP));
	check(hero->belongings.weapon_ == nullptr,
	      "execute(UNEQUIP) unequipped the item");
	check(hero->belongings.backpack.contains(knife.get()),
	      "execute(UNEQUIP) collected it");
	check(spdn::Dungeon::quickslot.getItem(2).get() == knife.get(),
	      "execute(UNEQUIP) keeps the quickslot of a collected item");
}

void testExecuteTakesReplacedItemsQuickslot() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<missiles::ThrowingKnife> oldWeapon =
		spd::makeRef<missiles::ThrowingKnife>();
	oldWeapon->collect(&hero->belongings.backpack);
	oldWeapon->execute(hero.get(),
	                   spd::String(items::EquipableItem::AC_EQUIP));
	spdn::Dungeon::quickslot.setSlot(5, oldWeapon);

	const spd::Ref<missiles::ThrowingKnife> fresh =
		spd::makeRef<missiles::ThrowingKnife>();
	fresh->collect(&hero->belongings.backpack);
	fresh->execute(hero.get(), spd::String(items::EquipableItem::AC_EQUIP));

	check(hero->belongings.weapon_.get() == fresh.get(),
	      "the fresh weapon is equipped");
	check(spdn::Dungeon::quickslot.getItem(5).get() == fresh.get(),
	      "the unequipped item's quickslot went to the replacement");
}

// ---------------------------------------------------------------------------
// 5. Armor
// ---------------------------------------------------------------------------

void testArmorEquipAndUnequip() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	armor->collect(&hero->belongings.backpack);

	check(armor->doEquip(hero.get()), "armor equips");
	check(hero->belongings.armor_.get() == armor.get(),
	      "Armor::doEquip installed the armor");
	check(!hero->belongings.backpack.contains(armor.get()),
	      "the equipped armor left the backpack");
	check(armor->cursedKnown, "equipping marks the armor cursedKnown");

	spdn::Dungeon::quickslot.setSlot(3, armor);
	check(armor->doUnequip(hero.get(), true),
	      "Armor::doUnequip(collect) succeeds");
	check(hero->belongings.armor_ == nullptr,
	      "Armor::doUnequip cleared the armor slot");
	check(hero->belongings.backpack.contains(armor.get()),
	      "the unequipped armor was collected");
	check(spdn::Dungeon::quickslot.getItem(3).get() == armor.get(),
	      "a collected armor keeps its quickslot");
}

void testArmorEquipReplacesOld() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<armor_ns::ClothArmor> oldArmor =
		spd::makeRef<armor_ns::ClothArmor>();
	oldArmor->collect(&hero->belongings.backpack);
	check(oldArmor->doEquip(hero.get()), "the old armor equips");

	const spd::Ref<armor_ns::ClothArmor> fresh =
		spd::makeRef<armor_ns::ClothArmor>();
	fresh->collect(&hero->belongings.backpack);
	check(fresh->doEquip(hero.get()), "a new armor equips over the old one");
	check(hero->belongings.armor_.get() == fresh.get(),
	      "the new armor is in the slot");
	check(hero->belongings.backpack.contains(oldArmor.get()),
	      "the replaced armor was collected");
	check(!hero->belongings.backpack.contains(fresh.get()),
	      "the new armor left the backpack");
}

void testArmorCursed() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	armor->cursed = true;
	armor->collect(&hero->belongings.backpack);
	check(armor->doEquip(hero.get()), "cursed armor still equips");
	check(armor->cursedKnown, "the cursed equip marks it known");

	check(!armor->doUnequip(hero.get(), true),
	      "cursed armor refuses to unequip");
	check(hero->belongings.armor_.get() == armor.get(),
	      "the cursed armor stays equipped");

	const spd::Ref<armor_ns::ClothArmor> fresh =
		spd::makeRef<armor_ns::ClothArmor>();
	fresh->collect(&hero->belongings.backpack);
	check(!fresh->doEquip(hero.get()),
	      "new armor cannot equip while the old one is cursed");
	check(hero->belongings.armor_.get() == armor.get(),
	      "the cursed armor still holds the slot");
	check(hero->belongings.backpack.contains(fresh.get()),
	      "the failed armor went back to the backpack");

	armor->cursed = false;
	check(armor->doUnequip(hero.get(), true),
	      "uncursed armor unequips");
	check(hero->belongings.armor_ == nullptr, "the armor slot is cleared");
}

// ---------------------------------------------------------------------------
// 6. ScrollOfTransmutation's equipped branch
// ---------------------------------------------------------------------------

void testTransmuteEquippedWeapon() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<missiles::ThrowingKnife> weapon =
		spd::makeRef<missiles::ThrowingKnife>();
	weapon->collect(&hero->belongings.backpack);
	check(weapon->doEquip(hero.get()), "the missile weapon equips");
	spdn::Dungeon::quickslot.setSlot(2, weapon);

	const spd::Ref<scrolls::ScrollOfTransmutation> scroll =
		spd::makeRef<scrolls::ScrollOfTransmutation>();
	scroll->collect(&hero->belongings.backpack);
	scroll->setCurrent(hero.get());

	scroll->onSelect(weapon.get());

	check(hero->belongings.weapon_ != nullptr,
	      "a replacement weapon is equipped");
	check(hero->belongings.weapon_.get() != weapon.get(),
	      "the equipped weapon was replaced");
	check(hero->belongings.weapon_.get() ==
	          spdn::Dungeon::quickslot.getItem(2).get(),
	      "the replacement took the quickslot (THROW default action)");
	check(!hero->belongings.backpack.contains(weapon.get()),
	      "the old weapon was unequipped without collecting");
	check(!hero->belongings.backpack.contains(scroll.get()),
	      "the scroll was consumed");
	check(hero->cooldown() == 0.0f,
	      "the equip/unequip time was cancelled");
}

void testTransmuteMeleeEquippedWeapon() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<melee::Dagger> weapon = spd::makeRef<melee::Dagger>();
	weapon->collect(&hero->belongings.backpack);
	check(weapon->doEquip(hero.get()), "the melee weapon equips");

	const spd::Ref<scrolls::ScrollOfTransmutation> scroll =
		spd::makeRef<scrolls::ScrollOfTransmutation>();
	scroll->collect(&hero->belongings.backpack);
	scroll->setCurrent(hero.get());

	// No quickslot entry: the final block short-circuits before
	// MeleeWeapon::defaultAction (still a stub with a live hero).
	scroll->onSelect(weapon.get());

	check(hero->belongings.weapon_ != nullptr,
	      "a melee replacement is equipped");
	check(hero->belongings.weapon_.get() != weapon.get(),
	      "the melee weapon was replaced");
	check(!hero->belongings.backpack.contains(weapon.get()),
	      "the old melee weapon left the equipment");
	check(hero->cooldown() == 0.0f,
	      "the melee equip time was cancelled");
}

void testTransmuteSecondWeapon() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero();

	const spd::Ref<melee::Dagger> primary = spd::makeRef<melee::Dagger>();
	primary->collect(&hero->belongings.backpack);
	check(primary->doEquip(hero.get()), "a primary weapon equips");

	const spd::Ref<missiles::ThrowingKnife> second =
		spd::makeRef<missiles::ThrowingKnife>();
	second->collect(&hero->belongings.backpack);
	check(second->equipSecondary(hero.get()), "a second weapon equips");

	const spd::Ref<scrolls::ScrollOfTransmutation> scroll =
		spd::makeRef<scrolls::ScrollOfTransmutation>();
	scroll->collect(&hero->belongings.backpack);
	scroll->setCurrent(hero.get());

	scroll->onSelect(second.get());

	check(hero->belongings.secondWep_ != nullptr,
	      "a replacement second weapon is equipped");
	check(hero->belongings.secondWep_.get() != second.get(),
	      "the second weapon was replaced");
	check(hero->belongings.weapon_.get() == primary.get(),
	      "the primary weapon is untouched");
}

}  // namespace

int main() {
	// Keep the generated registry TU linked (Bundle.h's static-archive
	// anchors, the same call test_bundle.cpp makes). Necessary but NOT
	// sufficient under clang: the generated kAnchor_* variables live in an
	// anonymous namespace and clang discards them as unused, so the TU ends up
	// with no reference to ClassAnchor<K>::value at all. The family anchor
	// array supplies the strong references instead.
	check(spd::registeredClassCount() > 0,
	      "the generated class registry TU is linked in");
	// Keep every family anchor TU in the link: volatile reads of the entries.
	for (std::size_t i = 0;
	     i < sizeof(kRegistryAnchors) / sizeof(kRegistryAnchors[0]); ++i) {
		(void)kRegistryAnchors[i];
	}
	// The specific registration that vanished on the clang-release leg: the
	// transmute roll can pick any enchantment, so all of them must exist.
	check(spd::findClass(
	          "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	          "enchantments.Vorpal") != nullptr,
	      "Vorpal is registered (the enchantment family is anchored)");

	// Badges is a process-wide profile: an empty in-memory bundle avoids
	// file I/O (test_wave54_collect.cpp's pattern).
	spd::Bundle emptyBadges;
	spdn::Badges::loadGlobal(emptyBadges);

	step("testUnequipCollectsKeepsQuickslot");
	testUnequipCollectsKeepsQuickslot();
	step("testUnequipCursedRefusal");
	testUnequipCursedRefusal();
	step("testUnequipLostInventory");
	testUnequipLostInventory();
	step("testUnequipWithoutCollecting");
	testUnequipWithoutCollecting();
	step("testDropUnequipsThenDrops");
	testDropUnequipsThenDrops();
	step("testEquipReplacesOldWeapon");
	testEquipReplacesOldWeapon();
	step("testEquipFailsUnderCursedWeapon");
	testEquipFailsUnderCursedWeapon();
	step("testEquipSecondary");
	testEquipSecondary();
	step("testEquipSecondaryReplaces");
	testEquipSecondaryReplaces();
	step("testExecuteKeepsQuickslot");
	testExecuteKeepsQuickslot();
	step("testExecuteTakesReplacedItemsQuickslot");
	testExecuteTakesReplacedItemsQuickslot();
	step("testArmorEquipAndUnequip");
	testArmorEquipAndUnequip();
	step("testArmorEquipReplacesOld");
	testArmorEquipReplacesOld();
	step("testArmorCursed");
	testArmorCursed();
	step("testTransmuteEquippedWeapon");
	testTransmuteEquippedWeapon();
	step("testTransmuteMeleeEquippedWeapon");
	testTransmuteMeleeEquippedWeapon();
	step("testTransmuteSecondWeapon");
	testTransmuteSecondWeapon();

	resetWorld();
	spdn::Badges::unload();

	if (g_failures == 0) {
		std::printf("test_wave58_equip: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave58_equip: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
