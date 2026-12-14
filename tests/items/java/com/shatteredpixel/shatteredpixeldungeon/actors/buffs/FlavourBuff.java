// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.actors.buffs;

// Java FlavourBuff: a Buff with a duration. The harness only compiles the
// anonymous subclass WandOfFrost creates.
public class FlavourBuff extends Buff {
    public static final float VFX_PRIO = 0f;
    public float actPriority;
}
