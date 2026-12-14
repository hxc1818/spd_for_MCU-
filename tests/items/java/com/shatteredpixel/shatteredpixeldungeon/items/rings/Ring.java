// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items.rings;

import com.shatteredpixel.shatteredpixeldungeon.actors.Char;
import com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff;
import com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero;
import com.shatteredpixel.shatteredpixeldungeon.items.Item;
import com.shatteredpixel.shatteredpixeldungeon.messages.Messages;

public class Ring extends Item {

    protected Class<? extends RingBuff> buffClass;

    private String gem;

    private float levelsToID = 1;

    protected boolean anonymous = false;

    public boolean cursed;
    public boolean cursedKnown;
    public boolean levelKnown = false;

    private int level = 0;

    public Ring() {
        super();
        // EquipableItem's real initializer (:44-46).
        bones = true;
        reset();
    }

    // Copied from Ring.java (:115-125), reduced to the handler==null branch:
    // ItemStatusHandler is not part of the harness.
    public void reset() {
        gem = "garnet";
    }

    // Copied verbatim from Ring.java (:106-113).
    public void anonymize() {
        anonymous = true;
    }

    // Copied from Ring.java (:154-156) with handler == null.
    public boolean isKnown() {
        return anonymous;
    }

    // Copied verbatim from Ring.java (:171-179).
    public String name() {
        return isKnown() ? super.name() : Messages.get(Ring.class, gem);
    }

    public String desc() {
        return isKnown() ? super.desc() : Messages.get(this, "unknown_desc");
    }

    public String info() {
        return super.info();
    }

    // The description hooks the subclasses override (:211-225).
    public String statsInfo() { return ""; }
    public String upgradeStat1(int level) { return null; }
    public String upgradeStat2(int level) { return null; }
    public String upgradeStat3(int level) { return null; }

    // Copied verbatim from Ring.java (:388-404).
    public int soloBonus() {
        if (cursed) {
            return Math.min(0, level() - 2);
        } else {
            return level() + 1;
        }
    }

    public int soloBuffedBonus() {
        if (cursed) {
            return Math.min(0, buffedLvl() - 2);
        } else {
            return buffedLvl() + 1;
        }
    }

    public int combinedBuffedBonus(Hero hero) { return 0; }
    public boolean isEquipped(Hero hero) { return false; }
    public static int getBonus(Char target, Class<? extends RingBuff> type) { return 0; }
    public static int getBuffedBonus(Char target, Class<? extends RingBuff> type) { return 0; }

    public int level() { return level; }
    public Item level(int value) { level = value; return this; }
    public int buffedLvl() { return level(); }

    // Copied verbatim from Ring.java (:292-309).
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

    public boolean isIdentified() { return isKnown(); }

    protected RingBuff buff() { return null; }

    // Java (:430-458), reduced to the level arithmetic.
    public class RingBuff extends Buff {
        public int level() { return soloBonus(); }
        public int buffedLvl() { return soloBuffedBonus(); }
    }
}
