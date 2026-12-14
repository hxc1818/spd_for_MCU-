// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.scenes;

public class InterlevelScene {
    public enum Mode { RETURN }

    public static Mode mode;
    public static int returnDepth;
    public static int returnBranch;
    public static int returnPos;
}
