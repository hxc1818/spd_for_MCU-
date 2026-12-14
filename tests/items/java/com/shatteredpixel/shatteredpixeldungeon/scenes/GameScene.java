// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.scenes;

public class GameScene {
    public static void add(Object actor) { }
    public static void flash(int color) { }
    public static void updateMap(int cell) { }
    public static void discoverTile(int cell, int terrain) { }
    public static void updateFog() { }
}
