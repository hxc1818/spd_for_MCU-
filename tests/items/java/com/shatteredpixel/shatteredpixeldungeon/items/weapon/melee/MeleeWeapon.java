// Stub of com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.
// MeleeWeapon for the item golden harness.
//
// Why a stub: the real MeleeWeapon drags in Hero, buffs, UI, sprites and
// libGDX. The harness needs only the fields the weapon subclasses assign and
// the base formulas the golden compares against, so those formulas are
// COPIED VERBATIM from the real sources and marked below. Everything else is
// omitted.
//
// Not compiled into the C++ build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee;

import com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero;
import com.shatteredpixel.shatteredpixeldungeon.messages.Messages;

public class MeleeWeapon {

    // Fields the subclasses' initializer blocks assign (real owners noted).
    public int image = 0;                      // Item
    public String hitSound = "";               // KindOfWeapon
    public float hitSoundPitch = 1f;           // KindOfWeapon
    public int tier = 0;                      // MeleeWeapon
    public float ACC = 1f;                     // Weapon
    public float DLY = 1f;                     // Weapon
    public int RCH = 1;                       // Weapon
    public boolean bones = true;               // Item (EquipableItem sets true)

    public boolean levelKnown = false;
    public boolean cursedKnown = false;
    public boolean cursed = false;
    public boolean masteryPotionBonus = false;
    private int level = 0;

    public Augment augment = Augment.NONE;

    public static class Augment {
        public int damageFactor(int dmg) { return dmg; }
        public float damageFactor(float dmg) { return dmg; }
        public static final Augment NONE = new Augment();
    }

    public int level() { return level; }
    public int buffedLvl() { return level(); }

    // Copied verbatim from KindOfWeapon.java (:234-243).
    public int min() { return min(buffedLvl()); }
    public int max() { return max(buffedLvl()); }

    // Copied verbatim from MeleeWeapon.java (:247-259).
    public int min(int lvl) { return tier + lvl; }
    public int max(int lvl) { return 5 * (tier + 1) + lvl * (tier + 1); }

    // Copied verbatim from Weapon.java (:352-363) and MeleeWeapon.java
    // (:261-267).
    public int STRReq() { return STRReq(level()); }

    public int STRReq(int lvl) {
        int req = STRReq(tier, lvl);
        if (masteryPotionBonus) {
            req -= 2;
        }
        return req;
    }

    protected static int STRReq(int tier, int lvl) {
        lvl = Math.max(0, lvl);
        // strength req decreases at +1,+3,+6,+10,etc.
        return (8 + tier * 2) - (int) (Math.sqrt(8 * lvl + 1) - 1) / 2;
    }

    // MeleeWeapon.value() (:395-414) reduced to the reachable path: no
    // enchantment is ever attached in this harness, so hasGoodEnchant() is
    // false. The rest is the real arithmetic.
    public int value() {
        int price = 20 * tier;
        if (cursedKnown && (cursed || hasCurseEnchant())) {
            price /= 2;
        }
        if (levelKnown && level() > 0) {
            price *= (level() + 1);
        }
        if (price < 1) {
            price = 1;
        }
        return price;
    }

    public boolean hasCurseEnchant() { return false; }

    // Item.name() (:499-505) is Messages.get(this, "name"); the real
    // Messages key rule is reproduced by the harness's Messages stub.
    public String name() { return Messages.get(this, "name"); }

    // Overridable members the subclasses declare.
    public String targetingPrompt() { return ""; }
    public String abilityInfo() { return ""; }
    public String upgradeAbilityStat(int level) { return ""; }
    protected void duelistAbility(Hero hero, Integer target) { }
}
