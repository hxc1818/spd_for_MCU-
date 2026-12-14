// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.actors.buffs;

public class Buff {
    public com.shatteredpixel.shatteredpixeldungeon.actors.Char target;

    public boolean attachTo(com.shatteredpixel.shatteredpixeldungeon.actors.Char target) {
        this.target = target;
        return true;
    }

    public void detach() { }

    public boolean act() { return true; }

    public static <T> T affect(com.shatteredpixel.shatteredpixeldungeon.actors.Char ch, Class<T> type) {
        return newInstance(type);
    }

    public static <T> T affect(com.shatteredpixel.shatteredpixeldungeon.actors.Char ch, Class<T> type, float duration) {
        return newInstance(type);
    }

    public static <T> void prolong(com.shatteredpixel.shatteredpixeldungeon.actors.Char ch, Class<T> type, float duration) { }

    public static <T> void detach(com.shatteredpixel.shatteredpixeldungeon.actors.Char ch, Class<T> type) { }

    private static <T> T newInstance(Class<T> type) {
        try {
            return type.getDeclaredConstructor().newInstance();
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }
}
