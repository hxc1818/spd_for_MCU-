// Java oracle for the Dungeon seed/limited-drop vectors.
//
// WHY THIS EXISTS
//   tests/dungeon/test_dungeon.cpp must not compare the C++ port against
//   numbers this author typed from memory. This program executes the REAL
//   algorithm -- com.watabou.utils.Random from the read-only reference tree,
//   driven by the Dungeon methods below copied verbatim from Dungeon.java
//   (v4.0.3) -- and prints the results. The C++ test replays the same inputs
//   and compares line by line.
//
// WHAT IS COPIED
//   class Dungeon is a SUBSET of the real one:
//     * `public static int depth;` and `public static long seed;` -- the two
//       fields the copied methods read (both exist in Dungeon.java:190/213);
//     * enum LimitedDrops -- constants, `count`, dropped() and drop() only.
//       reset()/store()/restore() are omitted because they need Bundle, which
//       this minimal classpath does not include; no vector below calls them;
//     * seedForDepth, posNeeded, souNeeded, asNeeded, enchStoneNeeded,
//       intStoneNeeded, trinketCataNeeded, labRoomNeeded -- copied VERBATIM
//       from Dungeon.java:418-599 (only the surrounding class differs).
//
//   `Random` is the unmodified game class; the only thing stubbed is
//   com.watabou.noosa.Game.reportException (the one noosa dependency), with
//   tests/bundle/java/com/watabou/noosa/Game.java.
//
// HOW TO REGENERATE (needs a JDK; see tests/dungeon/README.md)
//   javac -encoding UTF-8 -d build/dungeon-java \
//     tests/dungeon/java/GenDungeonVectors.java \
//     tests/bundle/java/com/watabou/noosa/Game.java \
//     "$JAVA_TREE/SPD-classes/src/main/java/com/watabou/utils/Random.java"
//   java -cp build/dungeon-java GenDungeonVectors > tests/dungeon/dungeon_golden.txt
//
//   Not part of the C++ build.

import com.watabou.utils.Random;

// A subset of com.shatteredpixel.shatteredpixeldungeon.Dungeon, in the default
// package so the copied method bodies resolve `Dungeon.depth`/`Dungeon.seed`
// exactly as they do in the game.
class Dungeon {

    public static int depth;
    public static long seed;

    // Dungeon.java:104-180, minus the Bundle-only statics (see header).
    public static enum LimitedDrops {
        STRENGTH_POTIONS,
        UPGRADE_SCROLLS,
        ARCANE_STYLI,
        ENCH_STONE,
        INT_STONE,
        TRINKET_CATA,
        LAB_ROOM,
        SWARM_HP,
        NECRO_HP,
        BAT_HP,
        WARLOCK_HP,
        COOKING_HP,
        BLANDFRUIT_SEED,
        SLIME_WEP,
        SKELE_WEP,
        THEIF_MISC,
        GUARD_ARM,
        SHAMAN_WAND,
        DM200_EQUIP,
        GOLEM_EQUIP,
        VELVET_POUCH,
        SCROLL_HOLDER,
        POTION_BANDOLIER,
        MAGICAL_HOLSTER,
        LORE_SEWERS,
        LORE_PRISON,
        LORE_CAVES,
        LORE_CITY,
        LORE_HALLS;

        public int count = 0;

        public boolean dropped() {
            return count != 0;
        }

        public void drop() {
            count = 1;
        }
    }

    // Dungeon.java:418-431
    public static long seedForDepth(int depth, int branch) {
        int lookAhead = depth;
        lookAhead += 30 * branch; // Assumes depth is always 1-30, and branch is always 0 or higher

        Random.pushGenerator(seed);

        for (int i = 0; i < lookAhead; i++) {
            Random.Long(); // we don't care about these values, just need to go through them
        }
        long result = Random.Long();

        Random.popGenerator();
        return result;
    }

    // Dungeon.java:529-543
    public static boolean posNeeded() {
        // 2 POS each floor set
        int posLeftThisSet = 2 - (LimitedDrops.STRENGTH_POTIONS.count - (depth / 5) * 2);
        if (posLeftThisSet <= 0) return false;

        int floorThisSet = (depth % 5);

        // pos drops every two floors, (numbers 1-2, and 3-4) with a 50% chance for the earlier one each time.
        int targetPOSLeft = 2 - floorThisSet / 2;
        if (floorThisSet % 2 == 1 && Random.Int(2) == 0) targetPOSLeft--;

        if (targetPOSLeft < posLeftThisSet) return true;
        else return false;
    }

    // Dungeon.java:545-554
    public static boolean souNeeded() {
        int souLeftThisSet;
        // 3 SOU each floor set
        souLeftThisSet = 3 - (LimitedDrops.UPGRADE_SCROLLS.count - (depth / 5) * 3);
        if (souLeftThisSet <= 0) return false;

        int floorThisSet = (depth % 5);
        // chance is floors left / scrolls left
        return Random.Int(5 - floorThisSet) < souLeftThisSet;
    }

    // Dungeon.java:556-564
    public static boolean asNeeded() {
        // 1 AS each floor set
        int asLeftThisSet = 1 - (LimitedDrops.ARCANE_STYLI.count - (depth / 5));
        if (asLeftThisSet <= 0) return false;

        int floorThisSet = (depth % 5);
        // chance is floors left / scrolls left
        return Random.Int(5 - floorThisSet) < asLeftThisSet;
    }

    // Dungeon.java:566-577
    public static boolean enchStoneNeeded() {
        // 1 enchantment stone, spawns on chapter 2 or 3
        if (!LimitedDrops.ENCH_STONE.dropped()) {
            int region = 1 + depth / 5;
            if (region > 1) {
                int floorsVisited = depth - 5;
                if (floorsVisited > 4) floorsVisited--; // skip floor 10
                return Random.Int(9 - floorsVisited) == 0; // 1/8 chance each floor
            }
        }
        return false;
    }

    // Dungeon.java:579-582
    public static boolean intStoneNeeded() {
        // one stone on floors 1-3
        return depth < 5 && !LimitedDrops.INT_STONE.dropped() && Random.Int(4 - depth) == 0;
    }

    // Dungeon.java:584-587
    public static boolean trinketCataNeeded() {
        // one trinket catalyst on floors 1-3
        return depth < 5 && !LimitedDrops.TRINKET_CATA.dropped() && Random.Int(4 - depth) == 0;
    }

    // Dungeon.java:589-599
    public static boolean labRoomNeeded() {
        // one laboratory each floor set, in floor 3 or 4, 1/2 chance each floor
        int region = 1 + depth / 5;
        if (region > LimitedDrops.LAB_ROOM.count) {
            int floorThisRegion = depth % 5;
            if (floorThisRegion >= 4 || (floorThisRegion == 3 && Random.Int(2) == 0)) {
                return true;
            }
        }
        return false;
    }
}

public class GenDungeonVectors {

    private static void printSeed(long seed, int depth, int branch) {
        Dungeon.seed = seed;
        System.out.println("seed " + seed + " " + depth + " " + branch + " "
                + Dungeon.seedForDepth(depth, branch));
    }

    // One query line: method depth count rngSeed result. The count is stored
    // in the LimitedDrop the method reads.
    private static void printQuery(String name, int depth, int count, long rngSeed) {
        Dungeon.depth = depth;
        for (Dungeon.LimitedDrops lim : Dungeon.LimitedDrops.values()) lim.count = 0;
        if (name.equals("pos")) Dungeon.LimitedDrops.STRENGTH_POTIONS.count = count;
        else if (name.equals("sou")) Dungeon.LimitedDrops.UPGRADE_SCROLLS.count = count;
        else if (name.equals("as")) Dungeon.LimitedDrops.ARCANE_STYLI.count = count;
        else if (name.equals("ench")) Dungeon.LimitedDrops.ENCH_STONE.count = count;
        else if (name.equals("int")) Dungeon.LimitedDrops.INT_STONE.count = count;
        else if (name.equals("cata")) Dungeon.LimitedDrops.TRINKET_CATA.count = count;
        else if (name.equals("lab")) Dungeon.LimitedDrops.LAB_ROOM.count = count;
        else throw new IllegalArgumentException(name);

        Random.pushGenerator(rngSeed);
        boolean result;
        switch (name) {
            case "pos":  result = Dungeon.posNeeded(); break;
            case "sou":  result = Dungeon.souNeeded(); break;
            case "as":   result = Dungeon.asNeeded(); break;
            case "ench": result = Dungeon.enchStoneNeeded(); break;
            case "int":  result = Dungeon.intStoneNeeded(); break;
            case "cata": result = Dungeon.trinketCataNeeded(); break;
            default:     result = Dungeon.labRoomNeeded(); break;
        }
        Random.popGenerator();

        System.out.println(name + " " + depth + " " + count + " " + rngSeed + " "
                + (result ? 1 : 0));
    }

    public static void main(String[] args) {
        // The production version's appVersionCode, not read by any vector.
        long[] seeds = {0L, 1L, 123456789L, -1L, Long.MIN_VALUE, 0x5DEECE66DL};
        for (long s : seeds) {
            for (int d = 0; d <= 30; d++) {
                for (int br = 0; br <= 2; br++) {
                    printSeed(s, d, br);
                }
            }
        }

        String[] methods = {"pos", "sou", "as", "ench", "int", "cata", "lab"};
        for (String m : methods) {
            int maxCount = (m.equals("ench") || m.equals("int")
                    || m.equals("cata") || m.equals("lab")) ? 2 : 6;
            for (int d = 0; d <= 30; d++) {
                for (int c = 0; c <= maxCount; c++) {
                    long rng = 1000L + d * 37L + c;
                    printQuery(m, d, c, rng);
                }
            }
        }
    }
}
