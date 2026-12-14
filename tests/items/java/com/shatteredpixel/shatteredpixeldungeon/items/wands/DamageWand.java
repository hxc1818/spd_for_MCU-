// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items.wands;

public abstract class DamageWand extends Wand {

    // Copied verbatim from DamageWand.java (:35-49).
    public int min() {
        return min(buffedLvl());
    }

    public abstract int min(int lvl);

    public int max() {
        return max(buffedLvl());
    }

    public abstract int max(int lvl);

    public int damageRoll() {
        return damageRoll(buffedLvl());
    }

    public int damageRoll(int lvl) {
        return 0;
    }

    // Copied verbatim from DamageWand.java (:65-76).
    public String statsDesc() {
        if (levelKnown) {
            return com.shatteredpixel.shatteredpixeldungeon.messages.Messages
                    .get(this, "stats_desc", min(), max());
        } else {
            return com.shatteredpixel.shatteredpixeldungeon.messages.Messages
                    .get(this, "stats_desc", min(0), max(0));
        }
    }

    public String upgradeStat1(int level) {
        return min(level) + "-" + max(level);
    }
}
