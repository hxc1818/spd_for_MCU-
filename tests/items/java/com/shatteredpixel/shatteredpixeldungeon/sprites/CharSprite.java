// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.sprites;

import com.watabou.utils.PointF;

public class CharSprite {
    public static final int POSITIVE = 1;
    public static final int NEGATIVE = 2;
    public static final int NEUTRAL = 3;

    public Group parent = new Group();

    public void showStatusWithIcon(int color, String text, int icon) { }
    public void showStatus(int color, String text) { }

    public Emitter centerEmitter() { return new Emitter(); }
    public Emitter emitter() { return new Emitter(); }
    public void read() { }
    public void operate(int pos) { }
    public void burst(int color, int amount) { }
    public void flash() { }
    public void zap(int cell) { }
    public PointF center() { return new PointF(); }
}
