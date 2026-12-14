// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.levels;

public class Terrain {
    public static final int SECRET = 1;
    public static final int DOOR = 2;
    public static final int OPEN_DOOR = 3;
    public static final int[] flags = new int[64];
}
