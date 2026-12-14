// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee;

import com.watabou.utils.PointF;

public class MagesStaff {

    public int buffedLvl() { return 0; }

    public static class StaffParticle {
        public float am;
        public PointF speed = new PointF();
        public PointF acc = new PointF();
        public float sizeJitter;
        public float x;
        public float y;

        public void color(int color) { }
        public void setLifespan(float lifespan) { }
        public void setSize(float min, float max) { }
        public void radiateXY(float magnitude) { }
        public void shuffleXY(float amount) { }
    }
}
