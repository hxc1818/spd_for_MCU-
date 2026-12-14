// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.effects;

import com.watabou.utils.PointF;

public class Beam {
    public static class DeathRay {
        public DeathRay(PointF from, PointF to) { }
    }

    public static class LightRay {
        public LightRay(PointF from, PointF to) { }
    }

    public static class HealthRay {
        public HealthRay(PointF from, PointF to) { }
    }
}
