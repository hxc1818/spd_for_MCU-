// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.effects;

import com.watabou.noosa.Game;
import com.watabou.utils.Callback;

public class MagicMissile {
    public static final int MAGIC_MISSILE = 0;
    public static final int FROST = 1;
    public static final int CORROSION = 2;
    public static final int SHADOW = 3;
    public static final int FIRE_CONE = 4;

    public static void boltFromChar(Object parent, int type, Object sprite,
                                    int pos, Callback callback) { }
}
