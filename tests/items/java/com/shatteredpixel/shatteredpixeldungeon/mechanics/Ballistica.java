// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.mechanics;

import java.util.ArrayList;

public class Ballistica {

    // The real constants (Ballistica.java:42-51).
    public static final int STOP_TARGET = 1;
    public static final int STOP_CHARS = 2;
    public static final int STOP_SOLID = 4;
    public static final int IGNORE_SOFT_SOLID = 8;
    public static final int PROJECTILE = STOP_TARGET | STOP_CHARS | STOP_SOLID;
    public static final int MAGIC_BOLT = STOP_CHARS | STOP_SOLID;
    public static final int WONT_STOP = 0;

    public ArrayList<Integer> path = new ArrayList<>();
    public Integer sourcePos = 0;
    public Integer collisionPos = 0;
    public int dist = 0;

    public Ballistica() { }
    public Ballistica(int from, int to, int params) {
        sourcePos = from;
        collisionPos = to;
        dist = 1;
        path.add(from);
        path.add(to);
    }

    // Java (:73-...): the path slice between two indices.
    public java.util.ArrayList<Integer> subPath(int start, int end) {
        return new java.util.ArrayList<>(path.subList(start, Math.min(end, path.size())));
    }
}
