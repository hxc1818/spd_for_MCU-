// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.actors.blobs;

public class Blob {
    public int volume;

    public static <T extends Blob> T seed(int pos, int amount, Class<T> type) {
        return null;
    }

    public void clear(int cell) { }
}
