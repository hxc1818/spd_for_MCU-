// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.actors;

import java.util.HashSet;

public class Char {
    public int pos;
    public Object sprite;

    public int HT = 20;
    public int HP = 20;

    public HashSet<Property> properties() { return new HashSet<>(); }

    public enum Property { IMMOVABLE }

    public enum Alignment { ENEMY, NEUTRAL, ALLY }

    public Alignment alignment = Alignment.NEUTRAL;

    public int id() { return 1; }

    public <T> T buff(Class<T> type) { return null; }
}
