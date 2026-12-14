// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.sprites;

public class CharSprite {
    public static final int POSITIVE = 1;
    public static final int NEGATIVE = 2;
    public static final int NEUTRAL = 3;

    public void showStatusWithIcon(int color, String text, int icon) { }

    public Emitter centerEmitter() { return new Emitter(); }
    public Emitter emitter() { return new Emitter(); }
    public void read() { }
    public void operate(int pos) { }
    public void center() { }
}
