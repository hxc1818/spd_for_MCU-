// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items.armor;

import com.shatteredpixel.shatteredpixeldungeon.Challenges;
import com.shatteredpixel.shatteredpixeldungeon.Dungeon;
import com.shatteredpixel.shatteredpixeldungeon.items.Item;

public class Armor extends Item {

    public int tier;

    public boolean masteryPotionBonus = false;
    public boolean levelKnown = false;
    public boolean cursedKnown = false;
    public boolean cursed = false;

    public Augment augment = Augment.NONE;
    public Object seal = null;

    public static class Augment {
        public int defenseFactor(int lvl) { return 0; }
        public static final Augment NONE = new Augment();
    }

    public Armor(int tier) { this.tier = tier; }

    public int level() { return 0; }
    public int buffedLvl() { return 0; }
    public boolean hasGoodGlyph() { return false; }
    public boolean hasCurseGlyph() { return false; }

    // Copied verbatim from Armor.java (:375-407), with the unported branches
    // reachable through stubs (no challenge, augment NONE).
    public final int DRMax() {
        return DRMax(buffedLvl());
    }

    public int DRMax(int lvl) {
        if (Dungeon.isChallenged(Challenges.NO_ARMOR)) {
            return 1 + tier + lvl + augment.defenseFactor(lvl);
        }

        int max = tier * (2 + lvl) + augment.defenseFactor(lvl);
        if (lvl > max) {
            return ((lvl - max) + 1) / 2;
        } else {
            return max;
        }
    }

    public final int DRMin() {
        return DRMin(buffedLvl());
    }

    public int DRMin(int lvl) {
        if (Dungeon.isChallenged(Challenges.NO_ARMOR)) {
            return 0;
        }

        int max = DRMax(lvl);
        if (lvl >= max) {
            return (lvl - max);
        } else {
            return lvl;
        }
    }

    // Copied verbatim from Armor.java (:686-703).
    public int STRReq() {
        return STRReq(level());
    }

    public int STRReq(int lvl) {
        int req = STRReq(tier, lvl);
        if (masteryPotionBonus) {
            req -= 2;
        }
        return req;
    }

    protected static int STRReq(int tier, int lvl) {
        lvl = Math.max(0, lvl);

        //strength req decreases at +1,+3,+6,+10,etc.
        return (8 + Math.round(tier * 2)) - (int) (Math.sqrt(8 * lvl + 1) - 1) / 2;
    }

    // Copied verbatim from Armor.java (:705-723), reduced to the reachable
    // path: no seal, no glyph, nothing identified.
    @Override
    public int value() {
        if (seal != null) return 0;

        int price = 20 * tier;
        if (hasGoodGlyph()) {
            price *= 1.5;
        }
        if (cursedKnown && (cursed || hasCurseGlyph())) {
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
}
