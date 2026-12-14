// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.plants;

import com.shatteredpixel.shatteredpixeldungeon.actors.Char;
import com.shatteredpixel.shatteredpixeldungeon.actors.hero.HeroSubClass;
import com.shatteredpixel.shatteredpixeldungeon.Dungeon;
import com.shatteredpixel.shatteredpixeldungeon.items.Item;
import com.shatteredpixel.shatteredpixeldungeon.messages.Messages;

public abstract class Plant {

    public int image;
    public int pos;

    protected Class<? extends Plant.Seed> seedClass;

    public abstract void activate(Char ch);

    public static class Seed extends Item {

        public static final String AC_PLANT = "PLANT";

        protected Class<? extends Plant> plantClass;

        {
            stackable = true;
        }

        // Copied verbatim from Plant.java (:202-220).
        public int value() { return 10 * quantity; }
        public int energyVal() { return 2 * quantity; }

        // Copied verbatim from Plant.java (:222-234); Dungeon.hero is null in
        // the harness, exactly the port's state.
        public String desc() {
            String desc = Messages.get(plantClass, "desc");
            if (Dungeon.hero != null && Dungeon.hero.subClass == HeroSubClass.WARDEN) {
                desc += "\n\n" + Messages.get(plantClass, "warden_desc");
            }
            return desc;
        }

        public String info() {
            return Messages.get(Seed.class, "info", "");
        }
    }
}
