// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.levels;

import com.shatteredpixel.shatteredpixeldungeon.actors.Char;
import com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob;
import com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob;
import com.shatteredpixel.shatteredpixeldungeon.items.Heap;
import com.shatteredpixel.shatteredpixeldungeon.items.Item;

import java.util.ArrayList;
import java.util.HashMap;

public class Level {
    public boolean[] heroFOV = new boolean[100];
    public boolean[] solid = new boolean[100];
    public boolean[] pit = new boolean[100];
    public boolean[] water = new boolean[100];
    public boolean[] flamable = new boolean[100];
    public boolean[] mapped = new boolean[100];
    public boolean[] visited = new boolean[100];
    public boolean[] discoverable = new boolean[100];
    public int[] map = new int[100];
    public int viewDistance = 8;

    public ArrayList<Mob> mobs = new ArrayList<>();

    public HashMap<Integer, Heap> heaps = new HashMap<>();
    public HashMap<Class<?>, Blob> blobs = new HashMap<>();

    public Item drop(Item item, int cell) { return item; }
    public int randomDestination(Char ch) { return 0; }
    public void pressCell(int cell) { }
    public void destroy(int cell) { }
    public boolean insideMap(int cell) { return true; }
    public void discover(int cell) { }
    public boolean adjacent(int a, int b) { return true; }
    public int trueDistance(int a, int b) { return 0; }

    public static void beforeTransition() { }
}
