// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.effects;

public class SpellSprite {
    public static final Object CHARGE = new Object();
    public static final Object HASTE = new Object();
    public static final Object VISION = new Object();
    public static final Object PURITY = new Object();
    public static final Object MAP = new Object();

    public static void show(com.shatteredpixel.shatteredpixeldungeon.actors.Char ch, Object sprite) { }
    public static void show(com.shatteredpixel.shatteredpixeldungeon.actors.Char ch, Object sprite,
                            float r, float g, float b) { }
}
