// Stub of the real game class, for the messages golden harness only.
// The real RingOfForce extends Ring and owns the items.rings.ringofforce.*
// keys, so get(RingOfForce.class, "name") hits directly while
// get(RingOfForce.class, "diamond") falls back to Ring, exactly like the
// game's own calls.
package com.shatteredpixel.shatteredpixeldungeon.items.rings;

public class RingOfForce extends Ring {
}
