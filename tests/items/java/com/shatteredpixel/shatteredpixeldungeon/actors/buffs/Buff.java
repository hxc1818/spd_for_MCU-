// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.actors.buffs;

public class Buff {
    public static <T> T affect(com.shatteredpixel.shatteredpixeldungeon.actors.Char ch, Class<T> type) {
        return newInstance(type);
    }

    public static <T> T affect(com.shatteredpixel.shatteredpixeldungeon.actors.Char ch, Class<T> type, float duration) {
        return newInstance(type);
    }

    public static <T> void prolong(com.shatteredpixel.shatteredpixeldungeon.actors.Char ch, Class<T> type, float duration) { }

    private static <T> T newInstance(Class<T> type) {
        try {
            return type.getDeclaredConstructor().newInstance();
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }
}
