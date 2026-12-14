// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.effects;

public class CellEmitter {
    public static CellEmitter get(int pos) { return new CellEmitter(); }
    public static CellEmitter center(int pos) { return new CellEmitter(); }
    public void burst(Object factory, int amount) { }
    public void start(Object factory, float period, int amount) { }
}
