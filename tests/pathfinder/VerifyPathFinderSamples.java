import com.watabou.utils.PathFinder;

import java.nio.file.Files;
import java.util.List;
import java.nio.file.Path;
import java.nio.file.Paths;

/**
 * Independent verifier for tests/pathfinder/golden.txt.
 *
 * Re-derives every record from scratch by PARSING the emitted file and
 * re-executing it against the real Java PathFinder - a different code path
 * than GenPathFinderSamples (which recorded values inline while running), so
 * a bookkeeping bug in the generator shows up here instead of being baked
 * into the golden data the C++ side is judged against.
 *
 * Beyond recomputing the recorded values it checks invariants the format
 * does not spell out, which is what makes the golden data trustworthy:
 *
 *   - a successful find() path is non-empty, ends at `to`, and every step
 *     strictly decreases distance in the field the call left behind (the
 *     descent's whole contract, wrap reads included);
 *   - a getStep() result other than -1 strictly decreases distance too;
 *   - getStepBack() only ever CLEARS passable cells (Java writes only
 *     `passable[n] = false`), so the recorded passsums describe a mutation
 *     that is monotone in one direction;
 *   - a limited buildDistanceMap never leaves a value above `limit` that is
 *     not Integer.MAX_VALUE, and a negative limit leaves only the source.
 *
 * Counting follows VerifyGolden.java: `checked` counts records examined,
 * `bad` counts failures.
 */
public class VerifyPathFinderSamples {

    static long fold(long acc, long v) {
        acc ^= v;
        acc *= 0x100000001b3L;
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

    static int checked = 0, bad = 0, cases = 0;
    static boolean[] base = null;
    static String mapName = null;

    public static void main(String[] args) throws Exception {
        List<String> lines = Files.readAllLines(Paths.get(args[0]));
        for (String line : lines) {
            if (line.isEmpty() || line.startsWith("#")) continue;
            checked++;
            String[] f = line.split(" ");
            switch (f[0]) {
                case "map": {
                    mapName = f[1];
                    int w = Integer.parseInt(f[2]), h = Integer.parseInt(f[3]);
                    char[] bits = f[4].toCharArray();
                    if (bits.length != w * h) complain("map " + mapName + " bits length");
                    base = new boolean[w * h];
                    for (int i = 0; i < bits.length; i++) base[i] = (bits[i] == '1');
                    PathFinder.setMapSize(w, h);
                    break;
                }
                case "arrays": {
                    checkArrays(f);
                    break;
                }
                case "find": {
                    cases++;
                    int from = Integer.parseInt(f[2]), to = Integer.parseInt(f[3]);
                    int ok = Integer.parseInt(f[4]);
                    boolean[] pass = base.clone();
                    PathFinder.Path path = PathFinder.find(from, to, pass);
                    verifyFind(f, path, from, to, ok);
                    break;
                }
                case "getstep": {
                    cases++;
                    int from = Integer.parseInt(f[2]), to = Integer.parseInt(f[3]);
                    int want = Integer.parseInt(f[4]);
                    boolean[] pass = base.clone();
                    int step = PathFinder.getStep(from, to, pass);
                    if (step != want) complain("getstep " + mapName + " " + from + "->" + to
                            + ": want " + want + " got " + step);
                    else if (step != -1
                            && !(PathFinder.distance[step] < PathFinder.distance[from]))
                        complain("getstep " + mapName + " " + from + "->" + to
                                + ": step " + step + " does not decrease distance");
                    else if (distSum() != Long.parseLong(f[5]))
                        complain("getstep " + mapName + " distsum mismatch");
                    break;
                }
                case "getstepback": {
                    cases++;
                    int cur = Integer.parseInt(f[2]), from = Integer.parseInt(f[3]);
                    int la = Integer.parseInt(f[4]);
                    boolean can = f[5].equals("1");
                    int want = Integer.parseInt(f[6]);
                    long wantDist = Long.parseLong(f[7]);
                    long wantPass = Long.parseLong(f[8]);
                    boolean[] pass = base.clone();
                    int step = PathFinder.getStepBack(cur, from, la, pass, can);
                    if (step != want) complain("getstepback " + mapName + " step");
                    else if (distSum() != wantDist) complain("getstepback " + mapName + " distsum");
                    else if (passSum(pass) != wantPass) complain("getstepback " + mapName + " passsum");
                    else if (!onlyCleared(pass)) complain("getstepback " + mapName + " set a passable cell");
                    break;
                }
                case "getstepbacktwice": {
                    cases++;
                    int cur = Integer.parseInt(f[2]), from = Integer.parseInt(f[3]);
                    int la = Integer.parseInt(f[4]);
                    boolean can = f[5].equals("1");
                    int want1 = Integer.parseInt(f[6]);
                    long wantPass1 = Long.parseLong(f[7]);
                    int want2 = Integer.parseInt(f[8]);
                    boolean[] pass = base.clone();
                    int step1 = PathFinder.getStepBack(cur, from, la, pass, can);
                    long pass1 = passSum(pass);
                    int step2 = PathFinder.getStepBack(cur, from, la, pass, can);
                    if (step1 != want1) complain("getstepbacktwice " + mapName + " step1");
                    else if (pass1 != wantPass1) complain("getstepbacktwice " + mapName + " passsum1");
                    else if (step2 != want2) complain("getstepbacktwice " + mapName + " step2");
                    else if (passSum(pass) != Long.parseLong(f[9]))
                        complain("getstepbacktwice " + mapName + " passsum2");
                    else if (distSum() != Long.parseLong(f[10]))
                        complain("getstepbacktwice " + mapName + " distsum");
                    else if (!onlyCleared(pass)) complain("getstepbacktwice " + mapName + " set a passable cell");
                    break;
                }
                case "builddist": {
                    cases++;
                    int to = Integer.parseInt(f[2]);
                    long want = Long.parseLong(f[3]);
                    boolean[] pass = base.clone();
                    PathFinder.buildDistanceMap(to, pass);
                    if (distSum() != want) complain("builddist " + mapName + " distsum");
                    break;
                }
                case "builddistlimit": {
                    cases++;
                    int to = Integer.parseInt(f[2]);
                    int limit = Integer.parseInt(f[3]);
                    long want = Long.parseLong(f[4]);
                    boolean[] pass = base.clone();
                    PathFinder.buildDistanceMap(to, pass, limit);
                    if (distSum() != want) complain("builddistlimit " + mapName + " distsum");
                    else if (!limitInvariant(to, limit))
                        complain("builddistlimit " + mapName + " limit invariant");
                    break;
                }
                default:
                    complain("unknown record: " + f[0]);
            }
        }
        System.out.println("verified " + checked + " record(s), " + cases + " case(s), "
                + bad + " bad");
        if (cases == 0 || bad != 0) System.exit(1);
    }

    static void complain(String what) {
        System.out.println("BAD " + what);
        bad++;
    }

    // getStepBack may only ever clear passable cells (Java writes
    // `passable[n] = false`, nothing else).
    static boolean onlyCleared(boolean[] pass) {
        for (int i = 0; i < pass.length; i++)
            if (pass[i] && !base[i]) return false;
        return true;
    }

    static boolean limitInvariant(int to, int limit) {
        if (limit < 0) {
            for (int i = 0; i < PathFinder.distance.length; i++) {
                int want = (i == to) ? 0 : Integer.MAX_VALUE;
                if (PathFinder.distance[i] != want) return false;
            }
            return true;
        }
        for (int v : PathFinder.distance)
            if (v > limit && v != Integer.MAX_VALUE) return false;
        return true;
    }

    static void verifyFind(String[] f, PathFinder.Path path, int from, int to, int ok) {
        if ((path == null) != (ok == 0)) {
            complain("find " + mapName + " " + from + "->" + to + ": ok flag vs null");
            return;
        }
        int idx = 5; // len
        if (path != null) {
            int len = Integer.parseInt(f[idx]);
            if (path.size() != len) {
                complain("find " + mapName + " " + from + "->" + to + ": length");
                return;
            }
            for (int i = 0; i < len; i++) {
                int want = Integer.parseInt(f[idx + 1 + i]);
                int got = path.get(i);
                if (got != want) {
                    complain("find " + mapName + " " + from + "->" + to
                            + ": cell " + i + " want " + want + " got " + got);
                    return;
                }
                if (got < 0 || got >= PathFinder.distance.length) {
                    complain("find " + mapName + ": cell " + got + " out of range");
                    return;
                }
            }
            // Structural: non-empty, ends at `to`, every step strictly
            // decreases distance (this also covers the wrap-read case: the
            // wrapped neighbour wins only because its distance is smaller).
            if (len == 0) {
                complain("find " + mapName + " " + from + "->" + to + ": empty success");
                return;
            }
            if (path.getLast() != to) {
                complain("find " + mapName + " " + from + "->" + to + ": does not end at to");
                return;
            }
            int prev = from;
            for (int c : path) {
                if (!(PathFinder.distance[c] < PathFinder.distance[prev])) {
                    complain("find " + mapName + " " + from + "->" + to
                            + ": step " + prev + "->" + c + " does not decrease distance");
                    return;
                }
                prev = c;
            }
        }
        // distsum sits after [ok len cells...].
        int sumIdx = idx + 1 + (path == null ? 0 : path.size());
        if (distSum() != Long.parseLong(f[sumIdx])) {
            complain("find " + mapName + " " + from + "->" + to + ": distsum");
        }
    }

    static void checkArrays(String[] f) {
        // f = "arrays", then N4(4) N8(8) N9(9) C4(4) C8(8) = 34 tokens.
        int[][] want = {
            PathFinder.NEIGHBOURS4, PathFinder.NEIGHBOURS8, PathFinder.NEIGHBOURS9,
            PathFinder.CIRCLE4, PathFinder.CIRCLE8,
        };
        if (f.length != 1 + 4 + 8 + 9 + 4 + 8) {
            complain("arrays token count " + f.length);
            return;
        }
        int p = 1;
        for (int[] a : want) {
            for (int v : a) {
                if (Integer.parseInt(f[p++]) != v) {
                    complain("arrays entry " + (p - 1));
                    return;
                }
            }
        }
    }
}
