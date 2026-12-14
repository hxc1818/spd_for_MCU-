// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.levels;

import com.shatteredpixel.shatteredpixeldungeon.actors.Char;
import com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob;
import com.shatteredpixel.shatteredpixeldungeon.items.Item;

import java.util.ArrayList;

public class Level {
    public boolean[] heroFOV = new boolean[100];
    public boolean[] solid = new boolean[100];
    public boolean[] pit = new boolean[100];
    public int[] map = new int[100];

    public ArrayList<Mob> mobs = new ArrayList<>();

    public Item drop(Item item, int cell) { return item; }
    public int randomDestination(Char ch) { return 0; }
    public void pressCell(int cell) { }

    public static void beforeTransition() { }
}
