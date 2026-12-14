// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.watabou.utils;

public class PointF {
    public static final float PI2 = (float) (Math.PI * 2);

    public float x;
    public float y;

    public PointF() { }
    public PointF(float x, float y) {
        this.x = x;
        this.y = y;
    }

    public void polar(float angle, float speed) { }
    public void set(float x, float y) {
        this.x = x;
        this.y = y;
    }
}
