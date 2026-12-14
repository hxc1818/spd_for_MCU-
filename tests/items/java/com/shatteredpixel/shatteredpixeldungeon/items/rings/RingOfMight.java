// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items.rings;

// RingOfSharpshooting's statsInfo names RingOfMight.Might.class; the harness
// never calls statsInfo, it only needs the type to compile.
public class RingOfMight extends Ring {
    public class Might extends RingBuff {
    }
}
