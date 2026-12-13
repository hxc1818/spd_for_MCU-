import java.util.Random;
import java.util.ArrayList;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;

/**
 * Golden sample generator for the C++ port's java.util.Random parity test.
 *
 * Emits a compact, self-describing text file that a C++ test can parse with no
 * JSON library and no JVM. Format, one record per line:
 *
 *   NAME SEED N LIMIT CHECKSUM v0 v1 v2 ... v49
 *
 *   NAME     method name
 *   SEED     the literal seed passed to new Random(seed), as a decimal long
 *   N        how many values were drawn
 *   LIMIT    the bound for nextInt(bound), else 0
 *   CHECKSUM a simple order-sensitive fold over all N values, so the C++ side
 *            can verify 100k draws without a 100k-line file
 *   v0..v49  the first 50 raw values, so a failure shows *where* it diverged
 *
 * Values are printed so that they round-trip exactly:
 *   int / long   -> decimal integer
 *   float        -> Float.floatToRawIntBits, as decimal int (bit-exact!)
 *   double       -> Double.doubleToRawLongBits, as decimal long (bit-exact!)
 *   boolean      -> 0 / 1
 * Printing the raw bits rather than the decimal value is deliberate: it makes
 * the comparison independent of float printing/parsing, which is exactly the
 * kind of thing that silently differs across platforms.
 *
 * The SPN wrapper's scrambleSeed (MX3) is emitted as an explicit vector table
 * because it feeds every seeded level layout.
 */
public class GenJavaSamples {

    static final StringBuilder OUT = new StringBuilder();

    // Order-sensitive fold, chosen to be trivial to reproduce in C++ with
    // unsigned 64-bit arithmetic and no library support.
    static long checksum(long acc, long v) {
        acc ^= v;
        acc *= 0x100000001b3L; // FNV-64 prime
        return acc;
    }

    static void record(String name, long seed, long limit, long[] first, int n, long[] all) {
        long acc = 0xcbf29ce484222325L;
        for (int i = 0; i < n; i++) acc = checksum(acc, all[i]);
        OUT.append(name).append(' ')
           .append(seed).append(' ')
           .append(n).append(' ')
           .append(limit).append(' ')
           .append(acc);
        for (int i = 0; i < Math.min(50, n); i++) {
            OUT.append(' ').append(all[i]);
        }
        OUT.append('\n');
    }

    static final long[] SEEDS = {
        0L, 1L, 42L, 123456789L, -1L, -123456789L,
        0x5DEECE66DL, 0xFFFFFFFFFFFFL, Long.MIN_VALUE, Long.MAX_VALUE,
        931451545L, // a seed style used by SPN daily runs
    };

    public static void main(String[] args) throws Exception {
        final int N = 100_000;

        for (long seed : SEEDS) {

            // --- nextInt() raw 32-bit -------------------------------------
            {
                Random r = new Random(seed);
                long[] a = new long[N];
                for (int i = 0; i < N; i++) a[i] = r.nextInt();
                record("nextInt", seed, 0, null, N, a);
            }

            // --- nextInt(bound) for several bounds ------------------------
            int[] bounds = {2, 3, 10, 100, 1000, 1, 1 << 30, Integer.MAX_VALUE};
            for (int b : bounds) {
                Random r = new Random(seed);
                long[] a = new long[N];
                for (int i = 0; i < N; i++) a[i] = r.nextInt(b);
                record("nextIntBound" + b, seed, b, null, N, a);
            }

            // --- nextLong -------------------------------------------------
            {
                Random r = new Random(seed);
                long[] a = new long[N];
                for (int i = 0; i < N; i++) a[i] = r.nextLong();
                record("nextLong", seed, 0, null, N, a);
            }

            // --- nextBoolean ----------------------------------------------
            {
                Random r = new Random(seed);
                long[] a = new long[N];
                for (int i = 0; i < N; i++) a[i] = r.nextBoolean() ? 1 : 0;
                record("nextBoolean", seed, 0, null, N, a);
            }

            // --- nextFloat, as raw bits -----------------------------------
            {
                Random r = new Random(seed);
                long[] a = new long[N];
                for (int i = 0; i < N; i++) a[i] = Float.floatToRawIntBits(r.nextFloat());
                record("nextFloatBits", seed, 0, null, N, a);
            }

            // --- nextDouble, as raw bits ----------------------------------
            {
                Random r = new Random(seed);
                long[] a = new long[N];
                for (int i = 0; i < N; i++) a[i] = Double.doubleToRawLongBits(r.nextDouble());
                record("nextDoubleBits", seed, 0, null, N, a);
            }

            // --- nextGaussian-free path only; SPN does not use it ---------
        }

        // ---------------------------------------------------------------
        // SPN's Random wrapper semantics, reimplemented here from
        // SPD-classes/.../utils/Random.java so the C++ side is compared
        // against Java, not against my reading of Java.
        // ---------------------------------------------------------------

        for (long seed : SEEDS) {
            // IntRange(min, max) = min + nextInt(max-min+1)
            Random r = new Random(scramble(seed));
            long[] a = new long[N];
            for (int i = 0; i < N; i++) a[i] = 5 + r.nextInt(10 - 5 + 1);
            record("spnIntRange5_10", seed, 0, null, N, a);

            // NormalIntRange(min,max) = min + (int)((f1+f2)*(max-min+1)/2f)
            r = new Random(scramble(seed));
            a = new long[N];
            for (int i = 0; i < N; i++) {
                float f1 = r.nextFloat();
                float f2 = r.nextFloat();
                a[i] = 0 + (int) ((f1 + f2) * (10 - 0 + 1) / 2f);
            }
            record("spnNormalIntRange0_10", seed, 0, null, N, a);

            // oneIn(n) == nextInt(n)==0
            r = new Random(scramble(seed));
            a = new long[N];
            for (int i = 0; i < N; i++) a[i] = (r.nextInt(4) == 0) ? 1 : 0;
            record("spnOneIn4", seed, 0, null, N, a);
        }

        // ---------------------------------------------------------------
        // scrambleSeed (MX3 by Jon Maiga, as used by SPN) vector table.
        // ---------------------------------------------------------------
        OUT.append("# scrambleSeed vectors: input output\n");
        long[] sv = {0L, 1L, -1L, 42L, 123456789L, 931451545L,
                     0x5DEECE66DL, Long.MIN_VALUE, Long.MAX_VALUE, 850L, 861L};
        for (long v : sv) {
            OUT.append("scramble ").append(v).append(' ').append(scramble(v)).append('\n');
        }

        Path out = Paths.get(args.length > 0 ? args[0] : "golden.txt");
        Files.write(out, OUT.toString().getBytes(StandardCharsets.US_ASCII));
        System.out.println("wrote " + out.toAbsolutePath()
                + " (" + OUT.length() + " bytes, "
                + OUT.toString().split("\n").length + " lines)");
    }

    /** SPD-classes/.../utils/Random.java scrambleSeed, MX3 by Jon Maiga. */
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
}
