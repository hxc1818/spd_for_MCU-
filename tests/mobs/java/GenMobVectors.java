import com.watabou.utils.PathFinder;
import com.watabou.utils.Random;

import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Arrays;

/**
 * Golden vector generator for tests/mobs/test_mob.cpp.
 *
 * Two kinds of oracle:
 *
 *  1. The REAL com.watabou.utils.Random (compiled straight from SPD-classes):
 *     seeded float draws as raw bits, and NormalIntRange values (Gnoll's
 *     damageRoll/drRoll).
 *
 *  2. Mob's path logic COPIED VERBATIM from Mob.java (getCloser :591-713,
 *     cellIsPathable :571-589, getFurther :715-727) and Dungeon.java
 *     (findPassable :1034-1061, findPath :1063-1067, flee :1079-1094), over a
 *     tiny fake Level/Char. PathFinder is the real upstream one. The fake
 *     level is fully visible (vis all true) and the char never flies, is
 *     never LARGE and has no buffs, which is exactly what the C++ side
 *     configures.
 *
 * Output line format (whitespace separated, '#' comments):
 *   map    <name> <w> <h> <w*h bits '1'=passable>
 *   rnd    <seed> <3 raw float bits>
 *   normal <seed> <min> <max> <value>
 *   chance <kind> <dist> <stealth bits> <chance bits>
 *   closer <map> <state 0=HUNTING 1=WANDERING 2=INVESTIGATING> <start>
 *          <targets comma> <steps comma, -1 = no move>
 *   further <map> <start> <target> <steps comma, -1 = no move>
 *
 * Regenerate:
 *   javac -encoding UTF-8 -d tests/mobs/java/classes \
 *       -sourcepath "<java tree>/SPD-classes/src/main/java;tests/mobs/java" \
 *       tests/mobs/java/GenMobVectors.java
 *   java -cp tests/mobs/java/classes GenMobVectors tests/mobs/mob_golden.txt
 */
public class GenMobVectors {

    static final StringBuilder OUT = new StringBuilder();

    // ---------------------------------------------------------------- maps

    static final String[] OPEN = {
        "########",
        "#......#",
        "#..##..#",
        "#..##..#",
        "#......#",
        "#......#",
        "#......#",
        "########",
    };

    static final String[] RING = {
        "######",
        "#....#",
        "#.##.#",
        "#.##.#",
        "#....#",
        "######",
    };

    static final String[] ROOMS = {
        "##########",
        "#........#",
        "#..####..#",
        "#..#..#..#",
        "#..#..#..#",
        "#..#..#..#",
        "#..####..#",
        "#........#",
        "#........#",
        "##########",
    };

    // ------------------------------------------------------------ fake level

    static class FakeLevel {
        int w, h;
        boolean[] passable, avoid, openSpace;

        FakeLevel(String[] art) {
            h = art.length;
            w = art[0].length();
            passable = new boolean[w * h];
            for (int y = 0; y < h; y++) {
                for (int x = 0; x < w; x++) {
                    passable[x + y * w] = art[y].charAt(x) == '.';
                }
            }
            avoid = new boolean[w * h];
            openSpace = new boolean[w * h];
            Arrays.fill(openSpace, true);
        }

        int length() { return w * h; }

        int distance(int a, int b) {
            int ax = a % w, ay = a / w, bx = b % w, by = b / w;
            return Math.max(Math.abs(ax - bx), Math.abs(ay - by));
        }

        boolean adjacent(int a, int b) { return distance(a, b) == 1; }

        boolean insideMap(int cell) {
            // Level.insideMap, copied exactly: excludes the border row/col.
            return !((cell < w || cell >= w * h - w) ||
                     (cell % w == 0 || cell % w == w - 1));
        }
    }

    static FakeLevel level;

    // -------------------------------------------------------------- fake mob

    static class FakeMob {
        int pos;
        int state; // 0 HUNTING, 1 WANDERING, 2 INVESTIGATING
        PathFinder.Path path;
        int lastStep = -1;
        final ArrayList<Integer> occupied = new ArrayList<>();

        boolean flying = false;
        boolean large = false;

        boolean buffAmok() { return false; }
        boolean buffTerror() { return false; }
        boolean buffDread() { return false; }

        boolean[] modifyPassable(boolean[] passable) { return passable; }

        void move(int step) {
            pos = step;
            lastStep = step;
        }
    }

    static Integer findChar(int cell) {
        return mob.occupied.contains(cell) ? cell : null;
    }

    static FakeMob mob;

    // ------------------------------------------------- Dungeon.java, copied

    static boolean[] passableScratch;

    static void setupPassable(int length) {
        if (passableScratch == null || passableScratch.length != length) {
            passableScratch = new boolean[length];
        } else {
            Arrays.fill(passableScratch, false);
        }
    }

    static boolean[] findPassable(FakeMob ch, boolean[] pass, boolean[] vis,
                                  boolean chars, boolean considerLarge) {
        setupPassable(level.length());
        if (ch.flying || ch.buffAmok()) {
            for (int i = 0; i < pass.length; i++) {
                passableScratch[i] = pass[i] || level.avoid[i];
            }
        } else {
            System.arraycopy(pass, 0, passableScratch, 0, level.length());
        }

        if (considerLarge && ch.large) {
            for (int i = 0; i < pass.length; i++) {
                passableScratch[i] &= level.openSpace[i];
            }
        }

        ch.modifyPassable(passableScratch);

        if (chars) {
            for (int cell : ch.occupied) {
                if (vis[cell]) {
                    passableScratch[cell] = false;
                }
            }
        }
        return passableScratch;
    }

    static PathFinder.Path findPath(FakeMob ch, int to, boolean[] pass,
                                    boolean[] vis, boolean chars) {
        return PathFinder.find(ch.pos, to, findPassable(ch, pass, vis, chars, chars));
    }

    static int flee(FakeMob ch, int from, boolean[] pass, boolean[] visible,
                    boolean chars) {
        boolean[] passable = findPassable(ch, pass, visible, false, true);
        passable[ch.pos] = true;

        boolean canApproachFromPos = !ch.buffTerror() && !ch.buffDread();
        int step = PathFinder.getStepBack(ch.pos, from,
                canApproachFromPos ? 8 : 4, passable, canApproachFromPos);

        while (step != -1 && findChar(step) != null && chars) {
            passable[step] = false;
            step = PathFinder.getStepBack(ch.pos, from,
                    canApproachFromPos ? 8 : 4, passable, canApproachFromPos);
        }
        return step;
    }

    // ---------------------------------------------------- Mob.java, copied

    static boolean cellIsPathable(int cell) {
        if (!level.passable[cell]) {
            if (mob.flying || mob.buffAmok()) {
                if (!level.avoid[cell]) {
                    return false;
                }
            } else {
                return false;
            }
        }
        if (mob.large && !level.openSpace[cell]) {
            return false;
        }
        return findChar(cell) == null;
    }

    static boolean getCloser(int target) {
        if (mob.pos == target || !level.insideMap(target)) {
            return false;
        }

        int step = -1;

        if (level.adjacent(mob.pos, target)) {
            mob.path = null;
            if (cellIsPathable(target)) {
                step = target;
            }
        } else {
            boolean newPath = false;
            float longFactor = mob.state == 1 ? 2f : 1.33f;
            if (mob.path == null || mob.path.isEmpty()
                    || !level.adjacent(mob.pos, mob.path.getFirst())
                    || mob.path.size() > longFactor * level.distance(mob.pos, target)) {
                newPath = true;
            } else if (mob.path.getLast() != target) {
                if (level.adjacent(target, mob.path.getLast())) {
                    int last = mob.path.removeLast();
                    if (mob.path.isEmpty()) {
                        if (level.adjacent(target, mob.pos)) {
                            mob.path.add(target);
                        } else {
                            mob.path.add(last);
                            mob.path.add(target);
                        }
                    } else {
                        if (mob.path.getLast() == target) {
                        } else if (level.adjacent(target, mob.path.getLast())) {
                            mob.path.add(target);
                        } else {
                            mob.path.add(last);
                            mob.path.add(target);
                        }
                    }
                } else {
                    newPath = true;
                }
            }

            if (!newPath) {
                int nextCell = mob.path.removeFirst();
                if (!cellIsPathable(nextCell)) {
                    newPath = true;
                    if (!mob.path.isEmpty()) {
                        for (int i : PathFinder.NEIGHBOURS8) {
                            if (level.adjacent(mob.pos, nextCell + i)
                                    && level.adjacent(nextCell + i, mob.path.getFirst())) {
                                if (cellIsPathable(nextCell + i)) {
                                    mob.path.addFirst(nextCell + i);
                                    newPath = false;
                                    break;
                                }
                            }
                        }
                    }
                } else {
                    mob.path.addFirst(nextCell);
                }
            }

            if (newPath) {
                PathFinder.Path full = findPath(mob, target, level.passable, visible, true);
                if (mob.state != 0 && mob.state != 2) {
                    mob.path = full;
                } else {
                    PathFinder.Path ignoreChars =
                            findPath(mob, target, level.passable, visible, false);
                    if (ignoreChars != null && (full == null || full.size() > 2 * ignoreChars.size())) {
                        mob.path = ignoreChars;
                        if (!cellIsPathable(ignoreChars.getFirst())) {
                            return false;
                        }
                    } else {
                        mob.path = full;
                    }
                }
            }

            if (mob.path != null) {
                step = mob.path.removeFirst();
            } else {
                return false;
            }
        }
        if (step != -1) {
            mob.move(step);
            return true;
        }
        return false;
    }

    static boolean getFurther(int target) {
        if (target == mob.pos) {
            return false;
        }
        int step = flee(mob, target, level.passable, visible, true);
        if (step != -1) {
            mob.move(step);
            return true;
        }
        return false;
    }

    // ------------------------------------------------------- case emitters

    static boolean[] visible;

    static void useMap(String name, String[] art) {
        level = new FakeLevel(art);
        PathFinder.setMapSize(level.w, level.h);
        visible = new boolean[level.length()];
        Arrays.fill(visible, true);
        StringBuilder bits = new StringBuilder();
        for (boolean b : level.passable) bits.append(b ? '1' : '0');
        OUT.append("map ").append(name).append(' ').append(level.w).append(' ')
           .append(level.h).append(' ').append(bits).append('\n');
    }

    static void newMob(int start) {
        mob = new FakeMob();
        mob.pos = start;
    }

    static void emitCloser(String mapName, int state, int start, int[] targets) {
        useMap(mapName, mapFor(mapName));
        newMob(start);
        mob.state = state;
        StringBuilder steps = new StringBuilder();
        StringBuilder targetList = new StringBuilder();
        for (int t : targets) {
            if (targetList.length() > 0) targetList.append(',');
            targetList.append(t);
            mob.lastStep = -1;
            getCloser(t);
            if (steps.length() > 0) steps.append(',');
            steps.append(mob.lastStep);
        }
        OUT.append("closer ").append(mapName).append(' ').append(state)
           .append(' ').append(start).append(' ').append(targetList)
           .append(' ').append(steps).append('\n');
    }

    static void emitFurther(String mapName, int start, int target) {
        useMap(mapName, mapFor(mapName));
        newMob(start);
        mob.state = 0;
        StringBuilder steps = new StringBuilder();
        for (int i = 0; i < 8; i++) {
            mob.lastStep = -1;
            boolean moved = getFurther(target);
            if (steps.length() > 0) steps.append(',');
            steps.append(mob.lastStep);
            if (!moved) break;
        }
        OUT.append("further ").append(mapName).append(' ').append(start)
           .append(' ').append(target).append(' ').append(steps).append('\n');
    }

    static String[] mapFor(String name) {
        if (name.equals("open")) return OPEN;
        if (name.equals("ring")) return RING;
        return ROOMS;
    }

    // ------------------------------------------------------------ RNG golden

    static void emitRandom(long seed) {
        Random.pushGenerator(seed);
        int b0 = Float.floatToRawIntBits(Random.Float());
        int b1 = Float.floatToRawIntBits(Random.Float());
        int b2 = Float.floatToRawIntBits(Random.Float());
        Random.popGenerator();
        OUT.append("rnd ").append(seed).append(' ').append(b0).append(' ')
           .append(b1).append(' ').append(b2).append('\n');
    }

    static void emitNormal(long seed, int min, int max) {
        Random.pushGenerator(seed);
        int v = Random.NormalIntRange(min, max);
        Random.popGenerator();
        OUT.append("normal ").append(seed).append(' ').append(min).append(' ')
           .append(max).append(' ').append(v).append('\n');
    }

    // The composed drRoll: Char.drRoll() draws NormalIntRange(0,0) first
    // (Barkskin level 0), then the mob adds NormalIntRange(0,extra).
    static void emitDr(long seed, int extra) {
        Random.pushGenerator(seed);
        int base = Random.NormalIntRange(0, 0);
        int v = base + Random.NormalIntRange(0, extra);
        Random.popGenerator();
        OUT.append("dr ").append(seed).append(' ').append(extra).append(' ')
           .append(v).append('\n');
    }

    static void emitChance(String kind, int dist, float stealth) {
        float chance;
        if (kind.equals("sleep")) {
            chance = 1 / (dist + stealth);
        } else if (kind.equals("wander")) {
            chance = 1 / (dist / 2f + stealth);
        } else if (kind.equals("stealthSleep")) {
            chance = 1 / (float) Math.pow((dist + stealth), 2);
            if (chance < 0.1f) chance = 0;
        } else {
            throw new IllegalArgumentException(kind);
        }
        OUT.append("chance ").append(kind).append(' ').append(dist).append(' ')
           .append(Float.floatToRawIntBits(stealth)).append(' ')
           .append(Float.floatToRawIntBits(chance)).append('\n');
    }

    public static void main(String[] args) throws Exception {
        OUT.append("# Golden data for tests/mobs/test_mob.cpp.\n")
           .append("# Generated by GenMobVectors.java: real Random/PathFinder, Mob and\n")
           .append("# Dungeon path logic copied verbatim. See the file header.\n");

        // ---- Random ----
        for (long seed : new long[] {0L, 1L, 42L, 123456789L, -987654321L}) {
            emitRandom(seed);
        }
        for (long seed : new long[] {0L, 7L, 42L, 1234L}) {
            emitNormal(seed, 1, 6);   // Gnoll.damageRoll
            emitNormal(seed, 0, 2);   // Gnoll.drRoll's second term
            emitNormal(seed, 1, 7);   // Crab.damageRoll
            emitNormal(seed, 0, 4);   // Crab.drRoll's second term
            emitDr(seed, 2);         // Gnoll.drRoll, composed
            emitDr(seed, 4);         // Crab.drRoll, composed
        }

        // ---- detection chances ----
        for (int d = 1; d <= 6; d++) {
            for (float s : new float[] {0f, 1f, 2.5f}) {
                emitChance("sleep", d, s);
                emitChance("wander", d, s);
                emitChance("stealthSleep", d, s);
            }
        }

        // ---- getCloser: open map ----
        // Plain walk, retarget mid-path (adjacent to path end), path scrapped
        // when the new target is far from the end.
        emitCloser("open", 0, 9, new int[] {54, 54, 54});
        emitCloser("open", 1, 9, new int[] {54, 54, 54});
        emitCloser("open", 2, 54, new int[] {9, 9, 9});
        emitCloser("open", 0, 9, new int[] {19, 20, 21, 22, 23});
        // Adjacent target: direct step, and a blocked adjacent target.
        emitCloser("open", 0, 9, new int[] {10});
        emitCloser("open", 0, 9, new int[] {8});

        // ---- getCloser: ring (equal routes) ----
        emitCloser("ring", 0, 7, new int[] {28, 28, 28, 28, 28, 28});
        emitCloser("ring", 1, 7, new int[] {28, 28, 28, 28, 28, 28});

        // ---- getCloser: rooms ----
        emitCloser("rooms", 0, 11, new int[] {88, 88, 88, 88, 88, 88, 88, 88});
        emitCloser("rooms", 0, 11, new int[] {21, 23, 24, 25, 26, 27});
        emitCloser("rooms", 2, 67, new int[] {22, 22, 22});

        // ---- getFurther ----
        emitFurther("open", 9, 25);
        emitFurther("open", 54, 36);
        emitFurther("ring", 7, 9);
        emitFurther("rooms", 11, 22);

        Path out = Paths.get(args.length > 0 ? args[0]
                                            : "tests/mobs/mob_golden.txt");
        Files.write(out, OUT.toString().getBytes(StandardCharsets.US_ASCII));
        System.out.println("wrote " + out.toAbsolutePath() + " ("
                + OUT.length() + " bytes)");
    }
}
