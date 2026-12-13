// Minimal stub for the Challenges golden generator: Challenges reads only
// Dungeon.challenges. The real Dungeon is not ported yet. Never shipped.
package com.shatteredpixel.shatteredpixeldungeon;

public class Dungeon {
    public static int challenges;

    // Same one-liner as the real Dungeon.java:289; the real class is not
    // ported yet, but Challenges.isItemBlocked calls this.
    public static boolean isChallenged(int mask) {
        return (challenges & mask) != 0;
    }
}
