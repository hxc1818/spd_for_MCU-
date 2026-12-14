import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.List;
import java.util.Random;

/**
 * Golden vector generator for the C++ port's combat tests.
 *
 * It runs the exact Java arithmetic of the portable subsets of Char.hit(),
 * Char.attack() and Char.damage() (the expressions are copied from
 * core/.../actors/Char.java v4.0.3), driven by java.util.Random seeded exactly
 * like the game's Random wrapper: new Random(scrambleSeed(seed)), where
 * scrambleSeed is SPD-classes/.../utils/Random.java's MX3 hash (copied below).
 * The C++ side seeds its own Random with pushGenerator(seed), which applies
 * the same scramble.
 *
 * Every float is printed as Float.floatToRawIntBits, so the C++ test compares
 * bit patterns and never depends on decimal printing.
 *
 * Output records (one per line, '#' comments):
 *   hit    seed acu def bA hA dA bD hD dD acc acuRoll defRoll result
 *   attack seed dmgRoll dmgMulti dmgBonus drBase weak fury vuln dr effective
 *   bleed  seed level rolled total
 *   shield p0 s0 p1 s1 p2 s2 dmg leftover order0 order1 order2 rem0 rem1 rem2
 * All float fields are raw bits; ints/booleans are decimal.
 *
 * Build/run (from the repo root):
 *   javac -d build/java-golden tests/combat/java/GenCombatGolden.java
 *   java -cp build/java-golden GenCombatGolden tests/combat/combat_golden.txt
 */
public class GenCombatGolden {

    static final StringBuilder OUT = new StringBuilder();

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

    static int bits(float f) {
        return Float.floatToRawIntBits(f);
    }

    static final class Rng {
        final Random r;
        Rng(long seed) { r = new Random(scramble(seed)); }
        // com.watabou.utils.Random.Float()
        float f() { return r.nextFloat(); }
        // com.watabou.utils.Random.Float(max)
        float f(float max) { return f() * max; }
        // com.watabou.utils.Random.NormalFloat(min, max)
        float normalFloat(float min, float max) {
            return min + ((f() + f()) / 2f) * (max - min);
        }
        // com.watabou.utils.Random.NormalIntRange(min, max)
        int normalIntRange(int min, int max) {
            return min + (int) ((f() + f()) * (max - min + 1) / 2f);
        }
    }

    static final long[] SEEDS = {0L, 1L, 42L, 123456789L, -7L, 0x5DEECE66DL};

    static void hit(long seed, float acuStat, float defStat,
                    boolean blessA, boolean hexA, boolean dazeA,
                    boolean blessD, boolean hexD, boolean dazeD,
                    float accMulti) {
        Rng rng = new Rng(seed);
        // Char.java:646-660 (champion/ascension/talent factors are 1/false)
        float acuRoll = rng.f(acuStat);
        if (blessA) acuRoll *= 1.25f;
        if (hexA) acuRoll *= 0.8f;
        if (dazeA) acuRoll *= 0.5f;
        acuRoll *= accMulti;

        // Char.java:662-676
        float defRoll = rng.f(defStat);
        if (blessD) defRoll *= 1.25f;
        if (hexD) defRoll *= 0.8f;
        if (dazeD) defRoll *= 0.5f;

        boolean hit = acuRoll >= defRoll;
        OUT.append("hit ").append(seed)
           .append(' ').append(bits(acuStat))
           .append(' ').append(bits(defStat))
           .append(' ').append(blessA ? 1 : 0)
           .append(' ').append(hexA ? 1 : 0)
           .append(' ').append(dazeA ? 1 : 0)
           .append(' ').append(blessD ? 1 : 0)
           .append(' ').append(hexD ? 1 : 0)
           .append(' ').append(dazeD ? 1 : 0)
           .append(' ').append(bits(accMulti))
           .append(' ').append(bits(acuRoll))
           .append(' ').append(bits(defRoll))
           .append(' ').append(hit ? 1 : 0)
           .append('\n');
    }

    static void attack(long seed, int dmgRoll, float dmgMulti, float dmgBonus,
                       int drBase, boolean weakness, boolean fury,
                       boolean vulnerable) {
        Rng rng = new Rng(seed);
        // hit() with acuStat = 1000 (attackSkill), defStat = 0:
        //   acuRoll = Float(1000); defRoll = Float(0);
        float acuRoll = rng.f(1000f);
        float defRoll = rng.f(0f);
        if (!(acuRoll >= defRoll)) throw new AssertionError("expected a hit");
        // Char.java:390 -- enemy.drRoll() is NormalIntRange(0, base) here.
        int drRoll = rng.normalIntRange(0, drBase);
        int dr = Math.round(drRoll * 1f);
        // Char.java:407-421 (no Preparation, no multipliers beyond the args)
        float dmg = dmgRoll;
        dmg = dmg * dmgMulti;
        dmg += dmgBonus;
        if (fury) dmg *= 1.5f;      // :436-438
        if (weakness) dmg *= 0.67f; // :479-481
        // Char.java:483-486 -- defenseProc identity, then armor
        int effectiveDamage = Math.round(dmg);
        effectiveDamage = Math.max(effectiveDamage - dr, 0);
        // :493-496 -- vulnerable after armor
        if (vulnerable) effectiveDamage *= 1.33f;
        // :498 -- attackProc identity in this vector
        OUT.append("attack ").append(seed)
           .append(' ').append(dmgRoll)
           .append(' ').append(bits(dmgMulti))
           .append(' ').append(bits(dmgBonus))
           .append(' ').append(drBase)
           .append(' ').append(weakness ? 1 : 0)
           .append(' ').append(fury ? 1 : 0)
           .append(' ').append(vulnerable ? 1 : 0)
           .append(' ').append(dr)
           .append(' ').append(effectiveDamage)
           .append('\n');
    }

    static void bleed(long seed, float level) {
        Rng rng = new Rng(seed);
        // Bleeding.java:76-89
        float rolled = rng.normalFloat(level / 2f, level);
        float field = 0f;
        if (field < rolled) field = Math.max(field, rolled);
        // Bleeding.java:153-158
        int total = Math.round(field * 4f);
        OUT.append("bleed ").append(seed)
           .append(' ').append(bits(level))
           .append(' ').append(bits(rolled))
           .append(' ').append(total)
           .append('\n');
    }

    static final class Shield {
        final int priority;
        int shield;
        Shield(int p, int s) { priority = p; shield = s; }
        // ShieldBuff.java:70-82
        int absorbDamage(int dmg) {
            if (shield >= dmg) {
                shield -= dmg;
                dmg = 0;
            } else {
                dmg -= shield;
                shield = 0;
            }
            return dmg;
        }
    }

    static void shield(int p0, int s0, int p1, int s1, int p2, int s2,
                       int damage) {
        List<Shield> shields = new ArrayList<>();
        shields.add(new Shield(p0, s0));
        shields.add(new Shield(p1, s1));
        shields.add(new Shield(p2, s2));
        // ShieldBuff.java:84-110: descending priority, stable sort
        shields.sort(Comparator.comparingInt((Shield b) -> b.priority).reversed());
        int left = damage;
        for (Shield b : shields) {
            if (b.shield <= 0) continue;
            left = b.absorbDamage(left);
            if (left == 0) break;
        }
        OUT.append("shield ").append(p0).append(' ').append(s0)
           .append(' ').append(p1).append(' ').append(s1)
           .append(' ').append(p2).append(' ').append(s2)
           .append(' ').append(damage).append(' ').append(left);
        for (Shield b : shields) {
            OUT.append(' ').append(b.priority)
               .append(' ').append(b.shield);
        }
        OUT.append('\n');
    }

    public static void main(String[] args) throws Exception {
        OUT.append("# generated by GenCombatGolden.java -- do not edit\n");

        for (long seed : SEEDS) {
            hit(seed, 10f, 5f, false, false, false, false, false, false, 1f);
            hit(seed, 10f, 5f, true, false, false, false, false, false, 1f);
            hit(seed, 10f, 5f, false, true, false, false, false, false, 1f);
            hit(seed, 10f, 5f, false, false, true, false, false, false, 1f);
            hit(seed, 10f, 5f, false, false, false, true, false, false, 1f);
            hit(seed, 10f, 5f, false, false, false, false, true, false, 1f);
            hit(seed, 10f, 5f, false, false, false, false, false, true, 1f);
            hit(seed, 7f, 12f, false, false, false, false, false, false, 2f);
            hit(seed, 7f, 12f, false, false, false, false, false, false, 1f);

            attack(seed, 7, 1f, 0f, 0, false, false, false);
            attack(seed, 7, 1.5f, 2f, 0, false, false, false);
            attack(seed, 7, 1f, 0f, 5, false, false, false);
            attack(seed, 7, 1f, 0f, 5, true, false, false);
            attack(seed, 7, 1f, 0f, 5, false, true, false);
            attack(seed, 7, 1f, 0f, 5, false, false, true);
            attack(seed, 11, 2f, 3f, 4, true, true, true);

            bleed(seed, 6f);
            bleed(seed, 13f);
        }

        shield(2, 3, 0, 5, 1, 4, 10);
        shield(0, 5, 0, 5, 0, 5, 7);
        shield(1, 1, 2, 1, 0, 9, 100);

        Path out = Paths.get(args.length > 0 ? args[0] : "combat_golden.txt");
        Files.write(out, OUT.toString().getBytes(StandardCharsets.US_ASCII));
        System.out.println("wrote " + out.toAbsolutePath() + " ("
                + OUT.length() + " bytes)");
    }
}
