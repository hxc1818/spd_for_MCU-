// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items.wands;

import com.shatteredpixel.shatteredpixeldungeon.actors.Char;
import com.shatteredpixel.shatteredpixeldungeon.items.Item;
import com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff;
import com.shatteredpixel.shatteredpixeldungeon.mechanics.Ballistica;
import com.watabou.utils.Callback;

public class Wand extends Item {

    public static final String AC_ZAP = "ZAP";

    public int maxCharges = initialCharges();
    public int curCharges = maxCharges;
    public float partialCharge = 0f;

    protected Charger charger;

    public boolean curChargeKnown = false;

    public boolean curseInfusionBonus = false;
    public int resinBonus = 0;

    protected int collisionProperties = Ballistica.MAGIC_BOLT;

    {
        defaultAction = AC_ZAP;
        usesTargeting = true;
        bones = true;
    }

    // Copied verbatim from Wand.java (:433-439).
    public int initialCharges() {
        return 2;
    }

    protected int chargesPerCast() {
        return 1;
    }

    // Copied from Wand.java (:346-356), reduced to the no-bonus path.
    private int lvl = 0;

    public int level() {
        return lvl;
    }

    public Wand level(int value) {
        lvl = value;
        return this;
    }

    public int buffedLvl() {
        return level();
    }

    // Copied verbatim from Wand.java (:576-593).
    public int value() {
        int price = 75;
        if (cursed && cursedKnown) {
            price /= 2;
        }
        if (levelKnown) {
            if (level() > 0) {
                price *= (level() + 1);
            } else if (level() < 0) {
                price /= (1 - level());
            }
        }
        if (price < 1) {
            price = 1;
        }
        return price;
    }

    // The effect seams the subclasses override (:138-140, :441-456).
    public void onZap(Ballistica attack) { }
    public void onHit(MagesStaff staff, Char attacker, Char defender, int damage) { }
    public void fx(Ballistica bolt, Callback callback) { }
    public void staffFx(MagesStaff.StaffParticle particle) { }

    // Java (:129-136): ballistica targeting.
    public int targetingPos(com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero user, int dst) {
        return dst;
    }

    // The description hooks (:316-330).
    public String statsDesc() { return ""; }
    public String upgradeStat1(int level) { return null; }
    public String upgradeStat2(int level) { return null; }
    public String upgradeStat3(int level) { return null; }

    // Copied from Wand.java (:205-244), reduced to a no-op: the proc needs
    // the unported hero subclasses and buffs.
    protected void wandProc(Char target, int chargesUsed) { }
    protected static float procChanceMultiplier(Char attacker) { return 1f; }

    public class Charger {
        public Wand wand() { return Wand.this; }
    }
}
