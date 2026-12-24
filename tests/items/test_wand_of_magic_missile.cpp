// Unit tests for the hand-ported WandOfMagicMissile
// (src/game/.../items/wands/WandOfMagicMissile.{h,cpp}).
//
// WHAT THIS PINS: the DamageWand stat formulas (min/max), initialCharges() = 3
// and the constructor's maxCharges/curCharges refresh that stands in for
// Java's virtual field initializer, the class identity and registry entry,
// the Wand save format, and the nested MagicCharge buff: its POSITIVE/
// announced initializer, DURATION, setup()/level()/wandJustApplied()
// handshake, icon()/tintIcon()/iconFadePercent()/desc(), and its own Bundle
// format ("level") restored through the registry.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace wands = spdn::items::wands;
namespace buffs = spdn::actors::buffs;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfMagicMissile";
const char* const kMagicCharge =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands."
    "WandOfMagicMissile$MagicCharge";
const char* const kDamageWand =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.DamageWand";
const char* const kWand =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kFlavourBuff =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";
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

void checkNear(float got, float want, const char* what) {
    ++g_checks;
    const float diff = got > want ? got - want : want - got;
    if (diff > 1e-4f) {
        std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
        ++g_failures;
    }
}

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------
void testConstruction() {
    wands::WandOfMagicMissile w;

    // Java's field initializers dispatch to initialCharges() = 3; the
    // constructor re-applies them after Wand's constructor (Wand.h's note).
    checkEq(w.maxCharges, 3, "maxCharges refreshed to initialCharges() = 3");
    checkEq(w.curCharges, 3, "curCharges = maxCharges");
    checkEq(w.initialCharges(), 3, "initialCharges()");
    checkEq(w.chargesPerCast(), 1, "chargesPerCast() inherited 1");
    checkNear(w.partialCharge, 0.0f, "partialCharge starts 0");

    checkEq(w.image_, spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::WAND_MAGIC_MISSILE, "image is WAND_MAGIC_MISSILE");
    check(w.defaultAction().equals(wands::Wand::AC_ZAP),
          "default action is ZAP");
    check(w.usesTargeting, "uses targeting");
    check(w.bones, "bones");
}

// ---------------------------------------------------------------------------
// Stats
// ---------------------------------------------------------------------------
void testStats() {
    wands::WandOfMagicMissile w;

    checkEq(w.min(0), 2, "min(0) = 2");
    checkEq(w.min(3), 5, "min(3) = 5");
    checkEq(w.min(7), 9, "min(7) = 9");
    checkEq(w.max(0), 8, "max(0) = 8");
    checkEq(w.max(1), 10, "max(1) = 10");
    checkEq(w.max(5), 18, "max(5) = 18");

    // The no-arg overloads come from DamageWand over buffedLvl().
    checkEq(w.min(), 2, "min() at +0");
    checkEq(w.max(), 8, "max() at +0");

    // updateLevel(): maxCharges = min(initialCharges() + level, 10).
    w.level(2);
    checkEq(w.maxCharges, 5, "maxCharges at +2");
    checkEq(w.curCharges, 3, "curCharges clamped to maxCharges");
    checkEq(w.min(), 4, "min() at +2");
    checkEq(w.max(), 12, "max() at +2");

    w.level(9);
    checkEq(w.maxCharges, 10, "maxCharges caps at 10");
}

// ---------------------------------------------------------------------------
// Class identity and registry
// ---------------------------------------------------------------------------
void testIdentity() {
    wands::WandOfMagicMissile w;
    check(std::strcmp(w.javaClassName(), kName) == 0, "javaClassName");
    check(w.isInstanceOf(kName), "isInstanceOf(WandOfMagicMissile)");
    check(w.isInstanceOf(kDamageWand), "isInstanceOf(DamageWand)");
    check(w.isInstanceOf(kWand), "isInstanceOf(Wand)");
    check(w.isInstanceOf(kItem), "isInstanceOf(Item)");
    check(!w.isInstanceOf(
              "com.shatteredpixel.shatteredpixeldungeon.items.wands."
              "WandOfFrost"),
          "not a WandOfFrost");
    check(w.messageClass() != nullptr &&
              std::strcmp(w.messageClass()->name, kName) == 0,
          "messageClass name");
    check(w.messageClass()->superclass != nullptr &&
              std::strcmp(w.messageClass()->superclass->name, kDamageWand) == 0,
          "messageClass links to DamageWand");

    check(spd::findClass(kName) != nullptr, "registry resolves the wand");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance constructs the wand");
    if (raw != nullptr) {
        const spd::Ref<wands::WandOfMagicMissile> made(
            static_cast<wands::WandOfMagicMissile*>(raw));
        checkEq(made->maxCharges, 3, "registry-built maxCharges");
        checkEq(made->curCharges, 3, "registry-built curCharges");
    }
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    wands::WandOfMagicMissile w;
    w.level(2);
    w.levelKnown = true;
    w.curCharges = 5;
    w.curChargeKnown = true;
    w.partialCharge = 0.5f;

    spd::Bundle saved;
    w.storeInBundle(saved);
    const std::vector<std::string> wantKeys = {
        "quantity",       "level",          "levelKnown",
        "cursed",         "cursedKnown",    "kept_lost",
        "uses_left_to_id", "available_uses", "curCharges",
        "curChargeKnown", "partialCharge",  "curse_infusion_bonus",
        "resin_bonus"};
    check(saved.getKeys() == wantKeys,
          "save key order is Item+Wand's (no new state)");

    saved.putString("__className", kName);
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<wands::WandOfMagicMissile> restored(
            static_cast<wands::WandOfMagicMissile*>(raw));
        checkEq(restored->level(), 2, "restored level");
        checkEq(restored->maxCharges, 5, "restore recomputes maxCharges");
        checkEq(restored->curCharges, 5, "restored curCharges");
        check(restored->curChargeKnown, "restored curChargeKnown");
        checkNear(restored->partialCharge, 0.5f, "restored partialCharge");
        check(restored->levelKnown, "restored levelKnown");
    }
}

// ---------------------------------------------------------------------------
// MagicCharge
// ---------------------------------------------------------------------------
void testMagicCharge() {
    wands::WandOfMagicMissile::MagicCharge mc;

    check(mc.type == buffs::Buff::buffType::POSITIVE,
          "MagicCharge is POSITIVE");
    check(mc.announced, "MagicCharge is announced");
    checkNear(mc.DURATION, 4.0f, "DURATION = 4f");
    checkEq(mc.level(), 0, "level starts 0");
    check(mc.wandJustApplied() == nullptr, "wandJustApplied starts null");
    checkEq(mc.icon(), spdn::ui::BuffIndicator::UPGRADE, "icon UPGRADE");

    // iconFadePercent = max(0, (DURATION - visualcooldown) / DURATION);
    // visualcooldown is cooldown()+1, and a fresh actor's cooldown is 0.
    mc.timeToNow();
    checkNear(mc.iconFadePercent(), 0.75f, "fade at full remaining time");

    // tintIcon: hardlight(0.2, 0.6, 1).
    spd::game::com::watabou::noosa::Image icon;
    mc.tintIcon(icon);
    checkNear(icon.rm, 0.2f, "tint red");
    checkNear(icon.gm, 0.6f, "tint green");
    checkNear(icon.bm, 1.0f, "tint blue");
    checkNear(icon.ra, 0.0f, "tint clears additive red");

    // setup() only raises the stored level, and hands the wand out once.
    wands::WandOfMagicMissile wand;
    wand.level(2);
    mc.setup(wand);
    checkEq(mc.level(), 2, "setup raises level to the wand's");
    check(mc.wandJustApplied() == &wand, "setup records the wand");
    check(mc.wandJustApplied() == nullptr, "wandJustApplied reads once");

    wands::WandOfMagicMissile low;
    mc.setup(low);
    checkEq(mc.level(), 2, "a lower-level wand does not lower the buff");

    // desc() resolves the baked text for the nested class's binary name.
    const spd::String desc = mc.desc();
    check(!desc.equals(spdn::messages::Messages::NO_TEXT_FOUND),
          "desc has baked text");
    check(desc.contains("+2"), "desc shows the boosted level");

    check(mc.isInstanceOf(kMagicCharge), "isInstanceOf(MagicCharge)");
    check(mc.isInstanceOf(kFlavourBuff), "isInstanceOf(FlavourBuff)");
    check(mc.isInstanceOf(kBuff), "isInstanceOf(Buff)");
    check(!mc.isInstanceOf(kName), "not the wand itself");
    check(mc.messageClass() != nullptr &&
              std::strcmp(mc.messageClass()->name, kMagicCharge) == 0,
          "MagicCharge messageClass name");
    check(mc.messageClass()->superclass != nullptr &&
              std::strcmp(mc.messageClass()->superclass->name, kFlavourBuff) ==
                  0,
          "MagicCharge messageClass links to FlavourBuff");
}

// ---------------------------------------------------------------------------
// MagicCharge save format
// ---------------------------------------------------------------------------
void testMagicChargeBundle() {
    wands::WandOfMagicMissile wand;
    wand.level(3);

    wands::WandOfMagicMissile::MagicCharge mc;
    mc.setup(wand);
    checkEq(mc.level(), 3, "setup before saving");

    spd::Bundle saved;
    mc.storeInBundle(saved);
    // Actor writes time/id, Buff writes mnemonicExtended only when true,
    // then MagicCharge writes its LEVEL.
    const std::vector<std::string> wantKeys = {"time", "id", "level"};
    check(saved.getKeys() == wantKeys,
          "MagicCharge saves time/id/level (no wandJustApplied)");

    saved.putString("__className", kMagicCharge);
    spd::Bundle parent;
    parent.putBundle("it", saved);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "MagicCharge restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<wands::WandOfMagicMissile::MagicCharge> restored(
            static_cast<wands::WandOfMagicMissile::MagicCharge*>(raw));
        checkEq(restored->level(), 3, "restored level");
        check(restored->wandJustApplied() == nullptr,
              "wandJustApplied is not bundled");
        check(restored->type == buffs::Buff::buffType::POSITIVE,
              "restored type is POSITIVE");
        check(restored->announced, "restored announced");
    }
}

}  // namespace

int main() {
    testConstruction();
    testStats();
    testIdentity();
    testBundle();
    testMagicCharge();
    testMagicChargeBundle();

    if (g_failures == 0) {
        std::printf("test_wand_of_magic_missile: all %d checks passed\n",
                    g_checks);
        return 0;
    }
    std::fprintf(stderr,
                 "test_wand_of_magic_missile: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
