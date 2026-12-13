import java.util.Random;
import java.nio.file.*;
import java.util.List;

/**
 * Independent verifier for golden.txt.
 *
 * Re-derives every record from scratch using a *different* code path than
 * GenJavaSamples (it parses the emitted file and recomputes), so a bug in the
 * generator's bookkeeping shows up here rather than being baked into the
 * golden data that the C++ side is judged against.
 */
public class VerifyGolden {

    static long fold(long acc, long v) {
        acc ^= v;
        acc *= 0x100000001b3L;
        return acc;
    }

    static long scramble(long seed) {
        seed ^= seed >>> 32;
        seed *= 0xbea225f9eb34556dL;
        seed ^= seed >>> 29;
        seed *= 0xbea225f9eb34556dL;
        seed ^= seed >>> 32;
        seed *= 0xbea225f9eb34556dL;
        seed ^= seed >>> 29;
        return seed;
    }

    public static void main(String[] args) throws Exception {
        List<String> lines = Files.readAllLines(Paths.get(args[0]));
        int checked = 0, bad = 0, scrambleChecked = 0;

        for (String line : lines) {
            if (line.isEmpty() || line.startsWith("#")) continue;

            if (line.startsWith("scramble ")) {
                String[] p = line.split(" ");
                long in = Long.parseLong(p[1]);
                long want = Long.parseLong(p[2]);
                long got = scramble(in);
                if (got != want) {
                    System.out.println("BAD scramble " + in + ": " + want + " != " + got);
                    bad++;
                }
                scrambleChecked++;
                continue;
            }

            String[] f = line.split(" ");
            String name = f[0];
            long seed = Long.parseLong(f[1]);
            int n = Integer.parseInt(f[2]);
            long limit = Long.parseLong(f[3]);
            long wantSum = Long.parseLong(f[4]);

            // Recompute the same stream and fold.
            Random r = (name.startsWith("spn"))
                    ? new Random(scramble(seed))
                    : new Random(seed);
            long acc = 0xcbf29ce484222325L;
            for (int i = 0; i < n; i++) {
                long v;
                if (name.equals("nextInt"))              v = r.nextInt();
                else if (name.equals("nextLong"))        v = r.nextLong();
                else if (name.equals("nextBoolean"))     v = r.nextBoolean() ? 1 : 0;
                else if (name.equals("nextFloatBits"))   v = Float.floatToRawIntBits(r.nextFloat());
                else if (name.equals("nextDoubleBits"))  v = Double.doubleToRawLongBits(r.nextDouble());
                else if (name.startsWith("nextIntBound")) v = r.nextInt((int) limit);
                else if (name.equals("spnIntRange5_10")) v = 5 + r.nextInt(10 - 5 + 1);
                else if (name.equals("spnNormalIntRange0_10")) {
                    float f1 = r.nextFloat(), f2 = r.nextFloat();
                    v = (int) ((f1 + f2) * (10 - 0 + 1) / 2f);
                }
                else if (name.equals("spnOneIn4"))      v = (r.nextInt(4) == 0) ? 1 : 0;
                else { System.out.println("UNKNOWN " + name); bad++; v = 0; }
                acc = fold(acc, v);
            }
            checked++;
            if (acc != wantSum) {
                System.out.println("BAD " + name + " seed=" + seed + " sum " + wantSum + " != " + acc);
                bad++;
            }
        }

        System.out.println("verified " + checked + " records, " + scrambleChecked
                + " scramble vectors, " + bad + " bad");
        if (bad != 0) System.exit(1);
    }
}
