// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items.food;

import com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger;
import com.shatteredpixel.shatteredpixeldungeon.items.Item;

public class Food extends Item {

    public static final float TIME_TO_EAT = 3f;
    public static final String AC_EAT = "EAT";

    public float energy = Hunger.HUNGRY;

    {
        stackable = true;
        defaultAction = AC_EAT;
        bones = true;
    }

    // Copied verbatim from Food.java (:129-142).
    public boolean isUpgradable() { return false; }
    public boolean isIdentified() { return true; }
    public int value() { return 10 * quantity; }

    // The effect seams the subclasses override (:97-127); the harness never
    // eats, it only reads data.
    protected void eatSFX() { }
    protected float eatingTime() { return TIME_TO_EAT; }
    protected void satisfy(com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero hero) { }
}
