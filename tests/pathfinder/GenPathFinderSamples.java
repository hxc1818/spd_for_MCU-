import com.watabou.utils.PathFinder;

import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;

/**
 * Golden sample generator for the C++ port's PathFinder parity test.
 *
 * Drives the UNMODIFIED upstream PathFinder.java (compiled straight from
 * shattered-pixel-dungeon/SPD-classes/src/main/java via javac -sourcepath,
 * exactly like tests/random drives the real Random.java) and records, for a
 * fixed list of deterministic cases:
 *
 *   - the return value (path cells / step / -1 / nothing),
 *   - an FNV-1a-64 checksum over the FULL public PathFinder.distance array
 *     after the call (the field is public in Java and callers observe it,
 *     including the cells a failed call leaves behind),
 *   - for getStepBack, an FNV-1a-64 checksum over the passable array AFTER
 *     the call: the Java method mutates it (passable[n] = false) and
 *     Dungeon.flee re-calls it on the same array, so the mutation is part of
 *     the contract being tested,
 *   - the first 6 distance values, so a checksum mismatch can be localized.
 *
 * Line format (whitespace-separated, '#' starts a comment line):
 *
 *   map <name> <w> <h> <w*h bits, row-major, '1' = passable>
 *   arrays <N4 x4> <N8 x8> <N9 x9> <C4 x4> <C8 x8>     (emitted after each
 *       setMapSize; dir/dirLR are private in Java and covered behaviourally)
 *   find <map> <from> <to> <ok> <len> <cells...> <distsum> <d0..d5>
 *   getstep <map> <from> <to> <step> <distsum> <d0..d5>
 *   getstepback <map> <cur> <from> <lookahead> <can> <step>
 *       <distsum> <passsum> <d0..d5>
 *   getstepbacktwice <map> <cur> <from> <lookahead> <can>
 *       <step1> <passsum1> <step2> <passsum2> <distsum> <d0..d5>
 *   builddist <map> <to> <distsum> <d0..d5>
 *   builddistlimit <map> <to> <limit> <distsum> <d0..d5>
 *
 * CASE ORDER IS LOAD-BEARING. PathFinder.distance is static and a failed
 * from==to call does not reset it (Java checks from == to before the
 * arraycopy), so the from==to cases deliberately observe the PREVIOUS case's
 * field. The C++ test replays lines in file order against the same static
 * state, which is the only faithful way to compare.
 *
 * All case positions are chosen so the Java descents never index outside the
 * map (the original would throw there; see the C++ header's distAt note for
 * how the port treats those reads instead).
 *
 * Regenerate (from the repo root; the Java tree is the sibling checkout):
 *
 *   javac -encoding UTF-8 -d tests/pathfinder/classes \
 *         -sourcepath ../shattered-pixel-dungeon/SPD-classes/src/main/java \
 *         tests/pathfinder/GenPathFinderSamples.java \
 *         tests/pathfinder/VerifyPathFinderSamples.java
 *   java -cp tests/pathfinder/classes GenPathFinderSamples \
 *         tests/pathfinder/golden.txt
 *   java -cp tests/pathfinder/classes VerifyPathFinderSamples \
 *         tests/pathfinder/golden.txt
 */
public class GenPathFinderSamples {

    static final StringBuilder OUT = new StringBuilder();

    // --- checksum ---------------------------------------------------------

    // FNV-1a 64, the same fold as tests/random/GenJavaSamples.java, so the
    // C++ side has one reference implementation for both suites.
    static long fold(long acc, long v) {
        acc ^= v;
        acc *= 0x100000001b3L; // FNV-64 prime
        return acc;
    }

    static long distSum() {
        long acc = 0xcbf29ce484222325L;
        for (int v : PathFinder.distance) acc = fold(acc, v);
        return acc;
    }

    static long passSum(boolean[] p) {
        long acc = 0xcbf29ce484222325L;
        for (boolean b : p) acc = fold(acc, b ? 1 : 0);
        return acc;
    }

    static String distHead(int n) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < Math.min(n, PathFinder.distance.length); i++) {
            sb.append(' ').append(PathFinder.distance[i]);
        }
        return sb.toString();
    }

    // --- maps ('#' wall, '.' floor) ---------------------------------------

    // Almost fully open. The 7-cell wall patch in the top-left is NOT
    // decoration: Java's queue is int[size] and the from/to build can
    // re-enqueue `from` several times (the `n == from` branch skips the
    // distance check), so on a 100%-open map the wave that reaches `from`
    // fills the queue exactly and the next re-enqueue dies with
    // ArrayIndexOutOfBoundsException - the real Java behaviour, which the
    // port reproduces as a fatal ArrayIndexOutOfBoundsException. The patch
    // keeps every case below on the non-crashing side of that limit while
    // leaving the left/right edge cells the descent tie-cases need.
    static final String[] OPEN = {
        "...###..",
        "...###..",
        "..#.....",
        "........",
        "........",
        "........",
        "........",
        "........",
    };

    // A ring corridor around a 2x2 block: two equal-length routes between
    // any two cells, which pins the descent's dir-order tie-breaking.
    static final String[] RING = {
        "######",
        "#....#",
        "#.##.#",
        "#.##.#",
        "#....#",
        "######",
    };

    // Two sealed floor cells at (3,3)/(3,4): passable but unreachable, so
    // the distance field keeps Integer.MAX_VALUE there and path queries
    // against them fail. idx (3,3) = 27, (3,4) = 28 at w=8.
    static final String[] SEALED = {
        "########",
        "#......#",
        "#.####.#",
        "#.#..#.#",
        "#.####.#",
        "########",
    };

    // One floor cell with no passable neighbour at all: (2,4) = 20 at w=8.
    // getStepBack(cur==from==20) must hit the d==0 early return.
    static final String[] ISLAND = {
        "########",
        "########",
        "####.###",
        "########",
        "########",
        "########",
    };

    static String name;
    static boolean[] base;

    static void map(String[] art, String mapName) {
        int h = art.length;
        int w = art[0].length();
        base = new boolean[w * h];
        StringBuilder bits = new StringBuilder();
        for (String row : art) {
            for (char c : row.toCharArray()) {
                boolean pass = (c == '.');
                bits.append(pass ? '1' : '0');
                base[bits.length() - 1] = pass;
            }
        }
        name = mapName;
        PathFinder.setMapSize(w, h);
        OUT.append("map ").append(name).append(' ').append(w).append(' ').append(h)
           .append(' ').append(bits).append('\n');
        // dir/dirLR are private in Java (and in the port); the public
        // neighbour tables are verified directly, the private ones
        // behaviourally through every case below.
        OUT.append("arrays");
        appendArr(PathFinder.NEIGHBOURS4);
        appendArr(PathFinder.NEIGHBOURS8);
        appendArr(PathFinder.NEIGHBOURS9);
        appendArr(PathFinder.CIRCLE4);
        appendArr(PathFinder.CIRCLE8);
        OUT.append('\n');
    }

    static void appendArr(int[] a) {
        for (int v : a) OUT.append(' ').append(v);
    }

    static boolean[] freshPassable() { return base.clone(); }

    // --- case emitters ----------------------------------------------------

    static void emitFind(int from, int to) {
        boolean[] pass = freshPassable();
        PathFinder.Path path = PathFinder.find(from, to, pass);
        StringBuilder line = new StringBuilder("find ").append(name)
            .append(' ').append(from).append(' ').append(to)
            .append(' ').append(path == null ? 0 : 1)
            .append(' ').append(path == null ? 0 : path.size());
        if (path != null) for (int c : path) line.append(' ').append(c);
        line.append(' ').append(distSum()).append(distHead(6));
        OUT.append(line).append('\n');
    }

    static void emitGetStep(int from, int to) {
        boolean[] pass = freshPassable();
        int step = PathFinder.getStep(from, to, pass);
        OUT.append("getstep ").append(name).append(' ').append(from).append(' ')
           .append(to).append(' ').append(step)
           .append(' ').append(distSum()).append(distHead(6)).append('\n');
    }

    static void emitGetStepBack(int cur, int from, int lookahead, boolean can) {
        boolean[] pass = freshPassable();
        int step = PathFinder.getStepBack(cur, from, lookahead, pass, can);
        OUT.append("getstepback ").append(name).append(' ').append(cur).append(' ')
           .append(from).append(' ').append(lookahead).append(' ')
           .append(can ? 1 : 0).append(' ').append(step)
           .append(' ').append(distSum()).append(' ').append(passSum(pass))
           .append(distHead(6)).append('\n');
    }

    // The Dungeon.flee shape (Dungeon.java:1085-1090): call getStepBack
    // twice on the SAME array, so the second call must observe the first
    // call's passable mutation.
    static void emitGetStepBackTwice(int cur, int from, int lookahead, boolean can) {
        boolean[] pass = freshPassable();
        int step1 = PathFinder.getStepBack(cur, from, lookahead, pass, can);
        long passSum1 = passSum(pass);
        int step2 = PathFinder.getStepBack(cur, from, lookahead, pass, can);
        OUT.append("getstepbacktwice ").append(name).append(' ').append(cur).append(' ')
           .append(from).append(' ').append(lookahead).append(' ')
           .append(can ? 1 : 0).append(' ').append(step1)
           .append(' ').append(passSum1).append(' ').append(step2)
           .append(' ').append(passSum(pass))
           .append(' ').append(distSum()).append(distHead(6)).append('\n');
    }

    static void emitBuildDist(int to) {
        boolean[] pass = freshPassable();
        PathFinder.buildDistanceMap(to, pass);
        OUT.append("builddist ").append(name).append(' ').append(to)
           .append(' ').append(distSum()).append(distHead(6)).append('\n');
    }

    static void emitBuildDistLimit(int to, int limit) {
        boolean[] pass = freshPassable();
        PathFinder.buildDistanceMap(to, pass, limit);
        OUT.append("builddistlimit ").append(name).append(' ').append(to)
           .append(' ').append(limit)
           .append(' ').append(distSum()).append(distHead(6)).append('\n');
    }

    public static void main(String[] args) throws Exception {
        OUT.append("# Golden data for tests/pathfinder/test_pathfinder.cpp.\n")
           .append("# Generated by GenPathFinderSamples.java against the UNMODIFIED\n")
           .append("# com.watabou.utils.PathFinder (see that file's header for the exact\n")
           .append("# javac/java commands). Case order is load-bearing: a failed from==to\n")
           .append("# call does not reset PathFinder.distance, so those cases observe the\n")
           .append("# previous case's field.\n");

        // ---- open: edge sources, tie-breaks, escape map ------------------

        map(OPEN, "open");

        // LEFT-EDGE source (row 3, col 0). The descents read `s + dir[i]`
        // with no column guard, so from col 0 the -1 read lands on 23 (the
        // PREVIOUS row's right end, dist 3) and the +7 read lands on 31
        // (this row's right end, dist 2). The strict-< descent ends on 31,
        // so the first path step crosses the row to the far end - a step a
        // column-guarded "fix" would never take. This pins the unguarded
        // reads AND the dir order (-1 is read first and briefly wins).
        emitFind(24, 45);

        // Wide-open diagonals: many equal-distance neighbours, so every step
        // is decided by the strict-< / first-in-dir-order rule.
        emitFind(9, 54);

        // from == to: returns null and must NOT reset distance (the field
        // below is the previous case's).
        emitFind(33, 33);

        // Adjacent source/target: the do/while still emits exactly [to].
        emitFind(28, 36);

        emitGetStep(9, 54);
        emitGetStep(33, 33);   // -1, stale field again
        emitGetStep(24, 45);   // edge source, wrap read in getStep too
        emitGetStep(45, 9);    // reversed

        // canApproachFromPos = true: no passable mutation, passsum unchanged.
        emitGetStepBack(45, 9, 4, true);
        // canApproachFromPos = false: passable mutated, passsum must differ.
        emitGetStepBack(45, 9, 4, false);
        // cur == from: retreat from own position.
        emitGetStepBack(9, 9, 3, true);
        // lookahead 0 with cur == from: buildEscapeDistanceMap returns 0, so
        // getStepBack must return -1 BEFORE touching passable.
        emitGetStepBack(9, 9, 0, false);
        // Integer.MAX_VALUE lookahead: destDist = dist + lookAhead overflows
        // Java's int and wraps negative, goals ends up empty, result is -1.
        // Pins the port's uint32_t wrap of the same addition.
        emitGetStepBack(45, 9, Integer.MAX_VALUE, true);
        // lookahead beyond the map radius: d = min(newD, d) with newD from the
        // can't-approach walk.
        emitGetStepBack(45, 9, 10, false);
        // A different retreat geometry, mutating variant.
        emitGetStepBack(33, 27, 5, false);
        // The Dungeon.flee loop shape: same array twice.
        emitGetStepBackTwice(45, 9, 4, false);

        emitBuildDist(9);
        emitBuildDist(0);      // corner source: the flood's edge guards run

        emitBuildDistLimit(9, 3);
        emitBuildDistLimit(9, 0);
        emitBuildDistLimit(9, 100);  // beyond the diameter: same as unbounded
        emitBuildDistLimit(9, -1);   // negative: only the source gets a value

        // ---- ring: equal-length routes, tie-breaks ------------------------

        map(RING, "ring");

        // Corridor descent: the route over the top via 8 (dist 4) is
        // genuinely shorter than the route down the left side via 13
        // (dist 5), so the first step is decided by value.
        emitFind(7, 28);
        // THE tie-break case: from 13 the neighbours 19 (dir +6) and 8
        // (dir -5) both sit at distance 3. Strict `<` keeps whichever is
        // read FIRST, and +6 comes before -5 in dir order, so the path goes
        // 19-26-27-22, not through 8. Turning `<` into `<=` (or reordering
        // dir) flips this case.
        emitFind(13, 22);
        emitGetStep(7, 28);
        emitGetStepBack(7, 26, 2, false);
        emitBuildDist(7);
        emitBuildDistLimit(7, 2);

        // ---- sealed: unreachable cells, d==0 goals ------------------------

        map(SEALED, "sealed");

        // From inside the sealed pocket: unreachable, null result.
        emitFind(27, 1);
        // getStep with the pocket cell as source (-1) and as target (-1).
        emitGetStep(27, 1);
        emitGetStep(1, 27);
        // The full field keeps Integer.MAX_VALUE on the pocket cells.
        emitBuildDist(1);
        // cur inside the pocket: the goals build cannot reach it -> -1.
        emitGetStepBack(27, 1, 3, true);
        // Same, mutating variant: the walk inside the pocket cannot go below
        // distance[cur], so passable is NOT mutated and the passsum pins that.
        emitGetStepBack(27, 1, 3, false);
        // cur == from at the minimum distance: no cell is closer, no
        // mutation, d comes from the min(newD, d) path.
        emitGetStepBack(9, 9, 2, false);

        // ---- island: no passable neighbours at all ------------------------

        map(ISLAND, "island");

        // cur == from == the isolated floor cell: buildEscapeDistanceMap
        // drains with dist 0, getStepBack returns -1 without mutating.
        emitGetStepBack(20, 20, 2, false);
        // from == to after a getStepBack: the stale field is the escape map.
        emitFind(20, 20);
        emitBuildDist(20);
        emitBuildDistLimit(20, 0);

        Path out = Paths.get(args.length > 0 ? args[0] : "tests/pathfinder/golden.txt");
        Files.write(out, OUT.toString().getBytes(StandardCharsets.US_ASCII));
        System.out.println("wrote " + out.toAbsolutePath()
                + " (" + OUT.length() + " bytes, "
                + OUT.toString().split("\n", -1).length + " lines)");
    }
}
