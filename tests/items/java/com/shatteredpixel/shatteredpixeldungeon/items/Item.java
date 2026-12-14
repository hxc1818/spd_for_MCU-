// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items;

import com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero;
import com.shatteredpixel.shatteredpixeldungeon.messages.Messages;
import com.shatteredpixel.shatteredpixeldungeon.sprites.ItemSprite;

public class Item {
    public int image;
    public int icon = -1;
    public int quantity = 1;
    public boolean stackable = false;
    public boolean bones = false;
    public boolean unique = false;
    public boolean usesTargeting = false;
    public boolean levelKnown = false;
    public boolean cursed = false;
    public boolean cursedKnown = false;
    public String defaultAction;
    public ItemSprite sprite = new ItemSprite();

    public static Hero curUser;

    public int value() { return 0; }
    public int energyVal() { return 0; }
    public String name() { return Messages.get(this, "name"); }
    public String desc() { return Messages.get(this, "desc"); }
    public String info() { return desc(); }

    public Item identify() { return this; }
    public Item detach(Object container) { return this; }
}
