// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.effects;

public class Speck {
    public static final Object LIGHT = new Object();
    public static final Object NOTE = new Object();
    public static final Object SCREAM = new Object();
    public static final Object CHANGE = new Object();
    public static final Object DISCOVER = new Object();
    public static final Object CORROSION = new Object();
    public static final Object HEALING = new Object();
    public static final Object HEART = new Object();

    public static Object factory(Object speck) { return null; }
}
