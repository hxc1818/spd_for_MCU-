// Unit tests for items.weapon.melee.MagesStaff
// (src/game/.../items/weapon/melee/MagesStaff.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity: the JVM binary name, registry resolution/newInstance, the
//     isInstanceOf chain MagesStaff -> MeleeWeapon -> Weapon -> KindOfWeapon ->
//     EquipableItem -> Item, the Messages chain, and the AC_IMBUE/AC_ZAP text.
//  2. The instance initializer: tier 1, hitSoundPitch 1.1f, ZAP default action,
//     targeting, unique, not a bones item, value 0.
//  3. max(int) = round(3*(tier+1)) + lvl*(tier+1) = 6 + 2*lvl at tier 1, while
//     min(int) stays MeleeWeapon's tier + lvl.
//  4. The Wand constructor: identify, clear the curse, sync the wand to the
//     staff level, give the wand one extra max charge, fill its charges.
//  5. updateWand(): the level sync, the +1 max charge and the levelled bonus.
//  6. gainCharge()/applyWandChargeBuff(): the wand receives the charge and the
//     charger is attached with STAFF_SCALE_FACTOR.
//  7. upgrade()/degrade(): both update the imbued wand.
//  8. imbueWand(): the level merge rules (including the +1 preserve rule), the
//     old staff charges carried into the new wand, and the charger attach.
//  9. onDetach(): the wand's charger is stopped.
// 10. actions(): IMBUE always, ZAP only while the wand has charges.
// 11. targetingPos(): MeleeWeapon's dst passthrough with no wand.
// 12. status()/name()/info(): the wand override and the base text.
// 13. buffedVisiblyUpgraded(): the max of the staff and its wand.
// 14. reachFactor(): the base reach for a non-Hero owner.
// 15. The Bundle round trip: Java's "wand" key, the nested wand class name and
//     the restore-time +1 max charge.
//
// NOT CALLED (each reaches an unported dependency or a ported base stub):
// execute() (GameScene/WndBag/WndUseItem), collect() (Item::collect),
// activate() with a Hero (MeleeWeapon::activate), proc() (Weapon::proc),
// targetingPos() with a wand (Wand::targetingPos/Ballistica), info()/name()
// with Dungeon.hero installed. reachFactor() with a Hero is fully ported now
// (Wave 50), but this test only covers the non-Hero base path.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace melee = spdn::items::weapon::melee;
namespace wands = spdn::items::wands;
namespace hero_ns = spdn::actors::hero;
namespace messages = spdn::messages;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff";
const char* const kMeleeWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";
const char* const kWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kKindOfWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon";
const char* const kEquipable =
    "com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kWand =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kWandOfMagicMissile =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfMagicMissile";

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
    if (diff > 1e-6f) {
        std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
                     static_cast<double>(got), static_cast<double>(want));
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

// Dungeon::heroChar() reads Dungeon.hero as a Char. This Hero IS a Char, so
// the provider hands back whatever hero the test installed; without it
// heroChar() refuses loudly once Dungeon.hero is non-null.
spdn::actors::Char* heroProvider() {
    return spdn::Dungeon::hero.get();
}

// A blank world: no Dungeon.hero, an empty scheduler and an empty quickslot.
struct World {
    spd::Ref<hero_ns::Hero> hero;

    World() {
        spdn::Dungeon::setHeroCharProvider(nullptr);
        spdn::Dungeon::hero = nullptr;
        spdn::actors::Actor::clear();
        spdn::Dungeon::quickslot.reset();
        hero = spd::makeRef<hero_ns::Hero>();
        spdn::Dungeon::setHeroCharProvider(&heroProvider);
    }
    ~World() {
        spdn::Dungeon::setHeroCharProvider(nullptr);
        spdn::Dungeon::hero = nullptr;
        spdn::actors::Actor::clear();
    }
};

// A minimal concrete Char for the non-Hero reachFactor path.
class TestChar : public spdn::actors::Char {
public:
    bool act() override { return false; }
    const char* javaClassName() const override { return "com.test.TestChar"; }
};

bool hasAction(const spd::ArrayList<spd::String>& actions,
               const char* wanted) {
    for (int i = 0; i < actions.size(); ++i) {
        if (actions.get(i).equals(wanted)) return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Identity, registry, Messages
// ---------------------------------------------------------------------------
void testIdentity() {
    melee::MagesStaff staff;
    checkStr(spd::String(staff.javaClassName()), kName, "javaClassName");

    check(staff.isInstanceOf(kName), "isInstanceOf MagesStaff");
    check(staff.isInstanceOf(kMeleeWeapon), "isInstanceOf MeleeWeapon");
    check(staff.isInstanceOf(kWeapon), "isInstanceOf Weapon");
    check(staff.isInstanceOf(kKindOfWeapon), "isInstanceOf KindOfWeapon");
    check(staff.isInstanceOf(kEquipable), "isInstanceOf EquipableItem");
    check(staff.isInstanceOf(kItem), "isInstanceOf Item");
    check(!staff.isInstanceOf(kWand), "not a Wand");

    const messages::MessageClass* c = staff.messageClass();
    check(c != nullptr, "messageClass non-null");
    if (c != nullptr) {
        check(std::string(c->name) == kName, "chain: MagesStaff");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == kMeleeWeapon, "chain: MeleeWeapon");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == kWeapon, "chain: Weapon");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == kKindOfWeapon, "chain: KindOfWeapon");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == kEquipable, "chain: EquipableItem");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == kItem, "chain: Item");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == "java.lang.Object", "chain: Object");
        check(c->superclass == nullptr, "chain: Object has no superclass");
    }

    checkStr(messages::Messages::get(staff.messageClass(), "name"),
             "mage's staff", "Messages: MagesStaff.name");
    checkStr(messages::Messages::get(staff.messageClass(), "ac_imbue"),
             "IMBUE", "Messages: MagesStaff.ac_imbue");
    checkStr(messages::Messages::get(staff.messageClass(), "ac_zap"), "ZAP",
             "Messages: MagesStaff.ac_zap");

    check(spd::findClass(kName) != nullptr, "registry resolves MagesStaff");
    spd::Bundlable* const raw = spd::newInstance(kName);
    check(raw != nullptr, "newInstance(MagesStaff)");
    if (raw != nullptr) {
        const spd::Ref<melee::MagesStaff> made(
            static_cast<melee::MagesStaff*>(raw));
        checkStr(spd::String(made->javaClassName()), kName,
                 "newInstance class");
        checkEq(made->tier, 1, "registry-built tier");
        check(!made->bones, "registry-built bones");
        check(made->unique, "registry-built unique");
    }
}

// ---------------------------------------------------------------------------
// Construction and stats
// ---------------------------------------------------------------------------
void testConstructor() {
    melee::MagesStaff staff;

    checkEq(staff.level(), 0, "starts at level 0");
    checkEq(staff.tier, 1, "tier 1");
    check(staff.unique, "unique");
    check(!staff.bones, "bones = false (overrides EquipableItem's true)");
    checkStr(staff.defaultAction(), "ZAP", "default action ZAP");
    check(staff.usesTargeting, "uses targeting");
    checkNear(staff.hitSoundPitch, 1.1f, "hitSoundPitch 1.1");
    checkEq(staff.image_, spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::MAGES_STAFF, "image is MAGES_STAFF");
    checkEq(staff.value(), 0, "value 0");
    check(staff.wandClass() == nullptr, "no wand class without a wand");
}

void testMax() {
    World world;
    melee::MagesStaff staff;

    // max(int) is MagesStaff's 6 + 2*lvl; min(int) stays MeleeWeapon's 1+lvl.
    checkEq(staff.max(0), 6, "max(0) = 6");
    checkEq(staff.max(1), 8, "max(1) = 8");
    checkEq(staff.max(5), 16, "max(5) = 16");
    checkEq(staff.max(7), 20, "max(7) = 20");
    checkEq(staff.min(0), 1, "min(0) = tier");
    checkEq(staff.min(5), 6, "min(5) = tier+5");

    checkEq(staff.max(), 6, "max() over buffedLvl 0");
    checkEq(staff.min(), 1, "min() over buffedLvl 0");
    staff.level(3);
    checkEq(staff.max(), 12, "max() follows the level");
    checkEq(staff.min(), 4, "min() follows the level");
}

void testWandConstructor() {
    World world;
    const spd::Ref<wands::WandOfMagicMissile> w =
        spd::makeRef<wands::WandOfMagicMissile>();
    w->level(5);  // prove the constructor re-syncs it to the staff
    w->cursed = true;

    melee::MagesStaff staff(w);

    check(!w->cursed, "constructor clears the wand's curse");
    check(w->levelKnown, "constructor identifies the wand (levelKnown)");
    check(w->cursedKnown, "constructor identifies the wand (cursedKnown)");
    check(w->curChargeKnown, "constructor identifies the wand (curChargeKnown)");
    checkEq(w->level(), 0, "updateWand syncs the wand to the staff level");
    checkEq(w->maxCharges, 4,
            "one extra max charge over WandOfMagicMissile's 3");
    checkEq(w->curCharges, 4, "curCharges = maxCharges");
    checkEq(staff.level(), 0, "staff stays level 0");

    checkStr(staff.status(), "4/4", "status defers to the wand");
    checkStr(staff.name(), "staff of magic missile",
             "name uses the wand's staff_name");
    check(staff.wandClass() == w->messageClass(),
          "wandClass is the wand's class identity");
}

// ---------------------------------------------------------------------------
// updateWand / gainCharge / applyWandChargeBuff
// ---------------------------------------------------------------------------
void testUpdateWand() {
    World world;
    const spd::Ref<wands::WandOfMagicMissile> w =
        spd::makeRef<wands::WandOfMagicMissile>();
    melee::MagesStaff staff(w);  // wand level 0, max 4, cur 4

    staff.level(5);
    staff.updateWand(false);
    checkEq(w->level(), 5, "wand follows the staff level");
    checkEq(w->maxCharges, 9, "maxCharges = min(3+5, 10) + 1");
    checkEq(w->curCharges, 4, "not levelled: curCharges is unchanged");

    staff.updateWand(true);
    checkEq(w->curCharges, 5, "levelled: curCharges gains one");
}

void testGainCharge() {
    World world;
    const spd::Ref<wands::WandOfMagicMissile> w =
        spd::makeRef<wands::WandOfMagicMissile>();
    melee::MagesStaff staff(w);

    w->maxCharges = 4;
    w->curCharges = 0;
    w->partialCharge = 0.0f;

    staff.gainCharge(0.5f);
    checkEq(w->curCharges, 0, "half a charge is partial");
    checkNear(w->partialCharge, 0.5f, "partial charge accumulates");
    staff.gainCharge(0.5f);
    checkEq(w->curCharges, 1, "a full partial rolls into a charge");
    checkNear(w->partialCharge, 0.0f, "partial resets");

    w->curCharges = 4;
    w->partialCharge = 0.0f;
    staff.gainCharge(1.0f, true);
    checkEq(w->curCharges, 5, "overcharge exceeds maxCharges");

    melee::MagesStaff bare;
    bare.gainCharge(10.0f);  // no wand: no-op, no crash
    check(true, "gainCharge without a wand is a no-op");
}

void testApplyWandChargeBuff() {
    World world;
    const spd::Ref<wands::WandOfMagicMissile> w =
        spd::makeRef<wands::WandOfMagicMissile>();
    melee::MagesStaff staff(w);

    staff.applyWandChargeBuff(world.hero.get());
    check(w->charger != nullptr, "applyWandChargeBuff attaches a charger");
    if (w->charger != nullptr) {
        check(w->charger->target == world.hero.get(),
              "charger targets the owner");
        checkNear(w->charger->scalingFactor, 0.75f,
                  "charger uses STAFF_SCALE_FACTOR");
    }
    staff.onDetach();
}

// ---------------------------------------------------------------------------
// upgrade / degrade
// ---------------------------------------------------------------------------
void testUpgradeDegrade() {
    World world;
    const spd::Ref<wands::WandOfMagicMissile> w =
        spd::makeRef<wands::WandOfMagicMissile>();
    melee::MagesStaff staff(w);

    staff.upgrade();
    checkEq(staff.level(), 1, "upgrade raises the staff level");
    checkEq(w->level(), 1, "upgrade syncs the wand level");
    checkEq(w->maxCharges, 5, "upgrade gives the wand an extra max charge");
    checkEq(w->curCharges, 5, "levelled upgrade adds a charge");

    staff.degrade();
    checkEq(staff.level(), 0, "degrade lowers the staff level");
    checkEq(w->level(), 0, "degrade syncs the wand level");
    checkEq(w->maxCharges, 4, "degrade recomputes the wand max charge");
}

// ---------------------------------------------------------------------------
// imbueWand
// ---------------------------------------------------------------------------
void testImbueWand() {
    // Equal-or-lower new wand: the staff level wins, old charges carry over.
    {
        World world;
        spdn::Dungeon::hero = world.hero;

        const spd::Ref<wands::WandOfMagicMissile> oldWand =
            spd::makeRef<wands::WandOfMagicMissile>();
        const spd::Ref<melee::MagesStaff> staff =
            spd::makeRef<melee::MagesStaff>(oldWand);
        staff->level(2);
        staff->updateWand(false);
        oldWand->curCharges = 3;

        const spd::Ref<wands::WandOfMagicMissile> newWand =
            spd::makeRef<wands::WandOfMagicMissile>();
        newWand->level(1);
        newWand->curCharges = 1;

        staff->imbueWand(newWand, world.hero.get());

        checkEq(staff->level(), 2, "staff keeps the higher level");
        checkEq(newWand->level(), 2, "new wand adopts the staff level");
        checkEq(newWand->maxCharges, 6,
                "staff adds one max charge after the level sync");
        checkEq(newWand->curCharges, 4,
                "old staff charges (3) are added to the new wand (1)");
        check(newWand->charger != nullptr, "imbue applies the charge buff");
        if (newWand->charger != nullptr) {
            check(newWand->charger->target == world.hero.get(),
                  "imbued charger targets the owner");
            checkNear(newWand->charger->scalingFactor, 0.75f,
                      "imbued charger scale factor");
        }
        staff->onDetach();
        spdn::Dungeon::hero = nullptr;
    }

    // Higher new wand on an upgraded staff: preserve one staff upgrade.
    {
        World world;
        const spd::Ref<melee::MagesStaff> staff =
            spd::makeRef<melee::MagesStaff>();
        staff->level(2);
        const spd::Ref<wands::WandOfMagicMissile> newWand =
            spd::makeRef<wands::WandOfMagicMissile>();
        newWand->level(3);
        newWand->curCharges = 2;

        staff->imbueWand(newWand, world.hero.get());

        checkEq(staff->level(), 4,
                "higher wand level + 1 preserved staff upgrade");
        checkEq(newWand->level(), 4, "wand synced to the new staff level");
        checkEq(newWand->maxCharges, 8, "max charge after the sync");
        checkEq(newWand->curCharges, 2, "no old staff charges to carry");
        staff->onDetach();
    }

    // No owner and no Dungeon.hero: the belongings branch is guarded.
    {
        World world;
        const spd::Ref<melee::MagesStaff> staff =
            spd::makeRef<melee::MagesStaff>();
        const spd::Ref<wands::WandOfMagicMissile> newWand =
            spd::makeRef<wands::WandOfMagicMissile>();
        newWand->level(3);

        staff->imbueWand(newWand, nullptr);

        checkEq(staff->level(), 3,
                "level-0 staff takes the wand level with no bonus");
        checkEq(newWand->level(), 3, "wand keeps that level");
        check(newWand->charger == nullptr,
              "no owner: no charger is attached");
    }
}

// ---------------------------------------------------------------------------
// onDetach
// ---------------------------------------------------------------------------
void testOnDetach() {
    World world;
    const spd::Ref<wands::WandOfMagicMissile> w =
        spd::makeRef<wands::WandOfMagicMissile>();
    const spd::Ref<melee::MagesStaff> staff =
        spd::makeRef<melee::MagesStaff>(w);

    staff->applyWandChargeBuff(world.hero.get());
    check(w->charger != nullptr, "charger attached before detach");
    staff->onDetach();
    check(w->charger == nullptr, "onDetach stops the wand's charging");
}

// ---------------------------------------------------------------------------
// actions / targeting
// ---------------------------------------------------------------------------
void testActions() {
    World world;

    melee::MagesStaff bare;
    spd::ArrayList<spd::String> actions = bare.actions(nullptr);
    checkEq(actions.size(), 4, "no wand: DROP, THROW, EQUIP, IMBUE");
    check(hasAction(actions, "IMBUE"), "IMBUE is always offered");
    check(!hasAction(actions, "ZAP"), "no ZAP without a wand");

    const spd::Ref<wands::WandOfMagicMissile> w =
        spd::makeRef<wands::WandOfMagicMissile>();
    melee::MagesStaff staff(w);
    actions = staff.actions(nullptr);
    checkEq(actions.size(), 5, "charged wand: + ZAP");
    check(hasAction(actions, "ZAP"), "charged wand offers ZAP");

    w->curCharges = 0;
    actions = staff.actions(nullptr);
    check(!hasAction(actions, "ZAP"), "empty wand hides ZAP");
}

void testTargeting() {
    World world;
    melee::MagesStaff staff;
    checkEq(staff.targetingPos(nullptr, 42), 42,
            "no wand: MeleeWeapon returns the destination");
}

// ---------------------------------------------------------------------------
// Text
// ---------------------------------------------------------------------------
void testText() {
    World world;

    melee::MagesStaff bare;
    checkStr(bare.status(), "", "base status is empty for quantity 1");
    checkStr(bare.name(), "mage's staff", "base name");
    const spd::String bareInfo = bare.info();
    check(bareInfo.contains("Crafted by the Mage himself"),
          "base info carries the description");
    check(!bareInfo.contains(messages::Messages::NO_TEXT_FOUND),
          "base info has no missing text");

    const spd::Ref<wands::WandOfMagicMissile> w =
        spd::makeRef<wands::WandOfMagicMissile>();
    melee::MagesStaff staff(w);
    checkStr(staff.status(), "4/4", "status is the wand's charges");
    checkStr(staff.name(), "staff of magic missile", "name is the wand's");

    const spd::String info = staff.info();
    check(info.contains("wand of magic missile"),
          "info names the imbued wand");
    check(info.contains("Each bolt from this wand"),
          "info appends the wand's stats description");
    check(!info.contains(messages::Messages::NO_TEXT_FOUND),
          "wand info has no missing text");
}

// ---------------------------------------------------------------------------
// buffedVisiblyUpgraded / reachFactor
// ---------------------------------------------------------------------------
void testBuffedVisiblyUpgraded() {
    World world;
    const spd::Ref<wands::WandOfMagicMissile> w =
        spd::makeRef<wands::WandOfMagicMissile>();
    melee::MagesStaff staff(w);

    checkEq(staff.buffedVisiblyUpgraded(), 0, "both unknown/zero");

    staff.levelKnown = true;
    staff.level(1);
    checkEq(staff.buffedVisiblyUpgraded(), 1, "staff level alone");

    w->level(3);
    checkEq(staff.buffedVisiblyUpgraded(), 3,
            "the higher wand level wins");

    staff.level(4);
    checkEq(staff.buffedVisiblyUpgraded(), 4, "the higher staff level wins");

    melee::MagesStaff bare;
    bare.levelKnown = true;
    bare.level(2);
    checkEq(bare.buffedVisiblyUpgraded(), 2, "no wand: the staff's own level");
}

void testReachFactor() {
    World world;
    TestChar ch;
    melee::MagesStaff staff;
    checkEq(staff.reachFactor(&ch), 1,
            "no wand, non-Hero owner: base reach 1");

    const spd::Ref<wands::WandOfMagicMissile> w =
        spd::makeRef<wands::WandOfMagicMissile>();
    melee::MagesStaff staff2(w);
    checkEq(staff2.reachFactor(&ch), 1,
            "wand but non-Hero owner: no Battlemage bonus");
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    World world;

    // No wand: the base key set only (a null wand writes nothing).
    {
        melee::MagesStaff bare;
        spd::Bundle saved;
        bare.storeInBundle(saved);
        const std::vector<std::string> want = {
            "quantity",            "level",          "levelKnown",
            "cursed",              "cursedKnown",    "kept_lost",
            "uses_left_to_id",     "available_uses", "enchant_hardened",
            "curse_infusion_bonus", "mastery_potion_bonus", "augment"};
        check(saved.getKeys() == want, "no-wand save keys and order");
        check(!saved.contains("wand"), "null wand is not written");

        saved.putString("__className", kName);
        spd::Bundle parent;
        parent.putBundle("it", saved);
        spd::Bundlable* const raw = parent.get("it");
        check(raw != nullptr, "no-wand restore through the registry");
        if (raw != nullptr) {
            const spd::Ref<melee::MagesStaff> restored(
                static_cast<melee::MagesStaff*>(raw));
            checkStr(restored->name(), "mage's staff", "restored bare name");
            check(restored->wandClass() == nullptr, "restored bare has no wand");
        }
    }

    // With a wand: the "wand" key holds the wand's own bundle.
    {
        const spd::Ref<wands::WandOfMagicMissile> w =
            spd::makeRef<wands::WandOfMagicMissile>();
        melee::MagesStaff staff(w);
        staff.level(2);
        staff.updateWand(false);  // wand level 2, max 6, cur 4

        spd::Bundle saved;
        staff.storeInBundle(saved);
        const std::vector<std::string> want = {
            "quantity",            "level",          "levelKnown",
            "cursed",              "cursedKnown",    "kept_lost",
            "uses_left_to_id",     "available_uses", "enchant_hardened",
            "curse_infusion_bonus", "mastery_potion_bonus", "augment",
            "wand"};
        check(saved.getKeys() == want, "wand save keys and order");
        check(saved.contains("wand"), "wand is written under Java's key");
        const spd::Bundle wandBundle = saved.getBundle("wand");
        check(std::string(wandBundle.getString("__className")) ==
                  kWandOfMagicMissile,
              "nested wand class name");
        checkEq(wandBundle.getInt("level"), 2, "nested wand level");
        checkEq(wandBundle.getInt("curCharges"), 4, "nested wand charges");

        saved.putString("__className", kName);
        spd::Bundle parent;
        parent.putBundle("it", saved);
        spd::Bundlable* const raw = parent.get("it");
        check(raw != nullptr, "wand restore through the registry");
        if (raw != nullptr) {
            const spd::Ref<melee::MagesStaff> restored(
                static_cast<melee::MagesStaff*>(raw));
            checkEq(restored->level(), 2, "restored staff level");
            checkStr(restored->name(), "staff of magic missile",
                     "restored wand name");
            // Wand::restore recomputes maxCharges from the level (5), then
            // MagesStaff adds its one staff charge -> 6; the saved 4 remain.
            checkStr(restored->status(), "4/6", "restored wand charges");
        }
    }
}

}  // namespace

int main() {
    testIdentity();
    testConstructor();
    testMax();
    testWandConstructor();
    testUpdateWand();
    testGainCharge();
    testApplyWandChargeBuff();
    testUpgradeDegrade();
    testImbueWand();
    testOnDetach();
    testActions();
    testTargeting();
    testText();
    testBuffedVisiblyUpgraded();
    testReachFactor();
    testBundle();

    if (g_failures == 0) {
        std::printf("test_mages_staff: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "test_mages_staff: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
