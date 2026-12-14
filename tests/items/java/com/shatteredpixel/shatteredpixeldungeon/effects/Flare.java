// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.effects;

public class Flare {
    public Flare(int size, int width) { }
    public Flare color(int color, boolean additive) { return this; }
    public void show(Object sprite, float duration) { }
}
