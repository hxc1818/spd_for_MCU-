// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon;

import com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero;
import com.shatteredpixel.shatteredpixeldungeon.levels.Level;

public class Dungeon {
    public static Level level = new Level();
    public static int depth = 1;
    public static Hero hero;

    public static int scalingDepth() { return depth; }
    public static boolean interfloorTeleportAllowed() { return true; }
    public static boolean isChallenged(Object challenge) { return false; }
    public static void observe() { }
}
