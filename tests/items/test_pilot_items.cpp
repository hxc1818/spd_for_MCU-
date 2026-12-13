// Unit tests for the hand-ported pilot item set:
//   items.weapon.melee.Dagger   (one melee weapon)
//   items.armor.ClothArmor      (one armour)
//   plants.Sungrass.Seed        (one stackable item)
//
// WHAT THIS PINS, per item: the Java stats and price formulas, the
// level/upgrade behaviour inherited from Item, the Messages keys resolved
// against the real baked text data, the save keys, and a full Bundle
// round-trip through the class registry. The interesting values are derived
// from the Java formulas next to each check.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace plants = spdn::plants;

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
        std::fprintf(stderr, "FAIL: %s\n  got  \"%s\"\n  want \"%s\"\n", what,
                     got.c_str(), want);
        ++g_failures;
    }
}

// ---------------------------------------------------------------------------
// Dagger
// ---------------------------------------------------------------------------
void testDagger() {
    items::weapon::melee::Dagger dagger;
    checkEq(dagger.tier, 1, "dagger tier 1");
    check(!dagger.bones, "dagger bones = false");
    check(dagger.hitSoundPitch == 1.1f, "dagger hit pitch 1.1");

    // MeleeWeapon: min = tier + lvl; Dagger: max = 4*(tier+1) + lvl*(tier+1).
    checkEq(dagger.min(0), 1, "dagger min(0)");
    checkEq(dagger.min(3), 4, "dagger min(3)");
    checkEq(dagger.max(0), 8, "dagger max(0)");
    checkEq(dagger.max(2), 12, "dagger max(2)");

    // STRReq(tier,lvl) = (8 + 2*tier) - (int)(sqrt(8*lvl+1)-1)/2
    checkEq(dagger.STRReq(0), 10, "dagger STRReq(0)");
    checkEq(dagger.STRReq(1), 9, "dagger STRReq(+1)");
    checkEq(dagger.STRReq(3), 8, "dagger STRReq(+3)");
    checkEq(dagger.STRReq(), 10, "dagger STRReq() at level 0");

    checkStr(dagger.name(), "dagger", "dagger name");
    checkStr(dagger.desc(), "A simple iron dagger with a worn wooden handle.",
             "dagger desc");
    checkStr(dagger.title(), "dagger", "dagger title un-IDed");
    checkStr(dagger.targetingPrompt(), "Select a Target",
             "dagger prompt (from MeleeWeapon)");
    check(!dagger.useTargeting(), "dagger does not use targeting");

    // abilityInfo: levelKnown false -> typical_ability_desc with 2.
    checkStr(dagger.abilityInfo(),
             "The Duelist can _sneak_ while wielding a dagger. This ability "
             "lets the Duelist instantly blink up to 5 tiles away and "
             "typically grants her _2 turns of invisibility._",
             "dagger typical ability desc");
    checkStr(dagger.upgradeAbilityStat(3), "5",
             "dagger upgradeAbilityStat(3) = 2+3");

    // value(): 20*tier, halved when cursed is known, times level+1.
    checkEq(dagger.value(), 20, "dagger value +0");
    dagger.level(2);
    checkEq(dagger.value(), 20, "dagger value ignores level until known");
    dagger.levelKnown = true;
    checkEq(dagger.value(), 60, "dagger value at +2");
    dagger.cursed = true;
    dagger.cursedKnown = true;
    checkEq(dagger.value(), 30, "dagger cursed value halves");
    dagger.cursed = false;
    dagger.cursedKnown = false;

    // abilityInfo with a known level.
    checkStr(dagger.abilityInfo(),
             "The Duelist can _sneak_ while wielding a dagger. This ability "
             "lets the Duelist instantly blink up to 5 tiles away and grants "
             "her _4 turns of invisibility._",
             "dagger ability desc at +2");
    checkStr(dagger.title(), "dagger +2", "dagger title at +2");
}

// ---------------------------------------------------------------------------
// ClothArmor
// ---------------------------------------------------------------------------
void testClothArmor() {
    items::armor::ClothArmor armor;
    checkEq(armor.tier, 1, "cloth armor tier 1");
    check(!armor.bones, "cloth armor bones = false");
    check(!armor.glyph, "cloth armor starts with no glyph");

    // DRMax(lvl) = tier*(2+lvl) + augment.defenseFactor(lvl)
    checkEq(armor.DRMax(), 2, "cloth DRMax at +0");
    checkEq(armor.DRMin(), 0, "cloth DRMin at +0");
    checkEq(armor.DRMax(3), 5, "cloth DRMax(+3)");
    checkEq(armor.DRMin(3), 3, "cloth DRMin(+3)");

    // EVASION augment: defence factor is -1, so a high level exceeds max.
    armor.augment = items::armor::Armor::Augment::EVASION;
    checkEq(armor.DRMax(5), 3, "cloth DRMax(+5, evasion)");
    checkEq(armor.DRMin(5), 2, "cloth DRMin(+5, evasion)");
    armor.augment = items::armor::Armor::Augment::NONE;

    checkEq(armor.STRReq(0), 10, "cloth STRReq(0)");
    checkEq(armor.STRReq(1), 9, "cloth STRReq(+1)");

    checkStr(armor.name(), "cloth armor", "cloth name");
    checkStr(armor.desc(), "This lightweight armor offers basic protection.",
             "cloth desc");
    checkStr(armor.info(),
             "This lightweight armor offers basic protection.\n\nTypically "
             "this _tier-1_ armor blocks _0-2 damage_ and requires _10 "
             "strength_ to use properly.",
             "cloth info un-IDed");

    armor.level(2);
    armor.levelKnown = true;
    checkStr(armor.info(),
             "This lightweight armor offers basic protection.\n\nThis "
             "_tier-1_ armor blocks _2-4 damage_ and requires _9 strength_ "
             "to use properly.",
             "cloth info at +2");
    checkEq(armor.value(), 60, "cloth value at +2");
    armor.cursed = true;
    armor.cursedKnown = true;
    checkEq(armor.value(), 30, "cloth cursed value halves");
}

// ---------------------------------------------------------------------------
// Sungrass.Seed
// ---------------------------------------------------------------------------
void testSungrassSeed() {
    plants::Sungrass::Seed seed;
    check(seed.stackable, "seed stackable");
    check(seed.isIdentified(), "seed always identified");
    check(!seed.isUpgradable(), "seed not upgradable");
    check(seed.bones, "seed bones = true");
    checkStr(seed.defaultAction(), "THROW", "seed default action");

    const spd::ArrayList<spd::String> actions = seed.actions(nullptr);
    checkEq(actions.size(), 3, "seed action count");
    checkStr(actions.get(0), "DROP", "seed action 0");
    checkStr(actions.get(1), "THROW", "seed action 1");
    checkStr(actions.get(2), "PLANT", "seed action 2");

    checkEq(seed.value(), 10, "seed value x1");
    checkEq(seed.energyVal(), 2, "seed energy x1");
    seed.quantity(3);
    checkEq(seed.value(), 30, "seed value x3");
    checkEq(seed.energyVal(), 6, "seed energy x3");

    checkStr(seed.name(), "seed of sungrass", "seed name");
    checkStr(seed.desc(),
             "Sungrass is renowned for its sap's slow but effective healing "
             "properties.",
             "seed desc");
    checkStr(seed.info(),
             "Throw this seed to the place where you want to grow a plant."
             "\n\nSungrass is renowned for its sap's slow but effective "
             "healing properties.",
             "seed info");

    plants::Sungrass::Seed other;
    plants::Plant::Seed base;
    items::weapon::melee::Dagger dagger;
    check(seed.isInstanceOf(
              "com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed"),
          "sungrass seed is a Plant.Seed");
    check(seed.isSimilar(other), "two sungrass seeds are similar");
    check(!seed.isSimilar(base), "sungrass seed != base seed");
    check(!seed.isSimilar(dagger), "sungrass seed != dagger");

    // couch() creates the plant through the registry.
    const spd::Ref<plants::Plant> plant = seed.couch(7, nullptr);
    check(plant != nullptr, "couch returns a plant");
    checkEq(plant->pos, 7, "couch sets pos");
    checkStr(spd::String(plant->javaClassName()),
             "com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass",
             "couch creates Sungrass");
}

// ---------------------------------------------------------------------------
// Save formats
// ---------------------------------------------------------------------------
void testWeaponBundle() {
    items::weapon::melee::Dagger dagger;
    dagger.level(2);
    dagger.levelKnown = true;
    dagger.augment = items::weapon::Weapon::Augment::SPEED;
    dagger.enchantHardened = true;
    dagger.curseInfusionBonus = true;
    dagger.masteryPotionBonus = true;

    spd::Bundle b;
    dagger.storeInBundle(b);

    const std::vector<std::string> keys = b.getKeys();
    const std::vector<std::string> want = {
        "quantity",         "level",       "levelKnown",     "cursed",
        "cursedKnown",      "kept_lost",   "uses_left_to_id", "available_uses",
        "enchant_hardened", "curse_infusion_bonus", "mastery_potion_bonus",
        "augment"};
    check(keys == want, "Weapon save keys and order (no enchantment key)");
    checkStr(b.getString("augment"), "SPEED", "Augment saved by name");

    items::weapon::melee::Dagger restored;
    restored.restoreFromBundle(b);
    // true level is 2; Weapon::level() adds 1 + level/6 for curse infusion.
    checkEq(restored.trueLevel(), 2, "weapon restored true level");
    checkEq(restored.level(), 3, "weapon restored level with curse infusion");
    check(restored.levelKnown, "weapon restored levelKnown");
    check(restored.augment == items::weapon::Weapon::Augment::SPEED,
          "weapon restored augment");
    check(restored.enchantHardened, "weapon restored enchantHardened");
    check(restored.curseInfusionBonus, "weapon restored curseInfusionBonus");
    check(restored.masteryPotionBonus, "weapon restored masteryPotionBonus");
    check(!restored.enchantment, "weapon restored no enchantment");
    // STRReq(1,3) = 10 - 2 = 8, minus 2 for the restored masteryPotionBonus.
    checkEq(restored.STRReq(), 6, "restored dagger STRReq at effective +3");
}

void testArmorBundle() {
    items::armor::ClothArmor armor;
    armor.level(3);
    armor.levelKnown = true;
    armor.augment = items::armor::Armor::Augment::DEFENSE;
    armor.glyphHardened = true;

    spd::Bundle b;
    armor.storeInBundle(b);

    const std::vector<std::string> keys = b.getKeys();
    const std::vector<std::string> want = {
        "quantity",          "level",       "levelKnown",
        "cursed",            "cursedKnown", "kept_lost",
        "uses_left_to_id",   "available_uses", "glyph_hardened",
        "curse_infusion_bonus", "mastery_potion_bonus", "augment"};
    check(keys == want, "Armor save keys and order (no glyph/seal keys)");
    checkStr(b.getString("augment"), "DEFENSE", "Armor Augment saved by name");

    items::armor::ClothArmor restored;
    restored.restoreFromBundle(b);
    checkEq(restored.level(), 3, "armor restored level");
    check(restored.levelKnown, "armor restored levelKnown");
    check(restored.augment == items::armor::Armor::Augment::DEFENSE,
          "armor restored augment");
    check(restored.glyphHardened, "armor restored glyphHardened");
    check(!restored.glyph, "armor restored no glyph");
    check(!restored.seal, "armor restored no seal");
}

void testSeedBundle() {
    plants::Sungrass::Seed seed;
    seed.quantity(4);
    seed.levelKnown = true;

    spd::Bundle b;
    seed.storeInBundle(b);
    const std::vector<std::string> want = {"quantity", "level", "levelKnown",
                                           "cursed", "cursedKnown",
                                           "kept_lost"};
    check(b.getKeys() == want, "Seed save keys (Item's only)");

    plants::Sungrass::Seed restored;
    restored.restoreFromBundle(b);
    checkEq(restored.quantity(), 4, "seed restored quantity");
    check(restored.levelKnown, "seed restored levelKnown");
    check(restored.isIdentified(), "seed restored identified");
}

}  // namespace

int main() {
    testDagger();
    testClothArmor();
    testSungrassSeed();
    testWeaponBundle();
    testArmorBundle();
    testSeedBundle();

    if (g_failures == 0) {
        std::printf("test_pilot_items: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_pilot_items: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
