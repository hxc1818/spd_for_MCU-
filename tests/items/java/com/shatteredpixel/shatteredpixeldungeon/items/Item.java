// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items;

import com.shatteredpixel.shatteredpixeldungeon.messages.Messages;
import com.shatteredpixel.shatteredpixeldungeon.sprites.ItemSprite;

public class Item {
    public int image;
    public int quantity = 1;
    public boolean stackable = false;
    public boolean bones = false;
    public ItemSprite sprite = new ItemSprite();

    public int value() { return 0; }
    public int energyVal() { return 0; }
    public String name() { return Messages.get(this, "name"); }
}
