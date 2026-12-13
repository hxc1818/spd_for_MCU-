// Stub of the real game class, for the messages golden harness only.
// The real Ring extends KindofMisc and owns the items.rings.ring.* keys
// (the gem names), which the harness resolves through the superclass
// fallback: get(RingOfForce.class, "diamond") lands here.
package com.shatteredpixel.shatteredpixeldungeon.items.rings;

import com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc;

public class Ring extends KindofMisc {
}
