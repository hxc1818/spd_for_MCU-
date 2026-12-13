import com.shatteredpixel.shatteredpixeldungeon.Challenges;
import com.shatteredpixel.shatteredpixeldungeon.Dungeon;
import com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop;
import com.shatteredpixel.shatteredpixeldungeon.items.Item;

import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;

/**
 * Golden table generator for the C++ Challenges port
 * (tests/challenges/test_challenges.cpp).
 *
 * Compiles the UNMODIFIED upstream Challenges.java against four tiny stubs
 * (tests/challenges/java/stubs/, same Java package names) that satisfy its
 * only dependencies: Dewdrop/Item exist so `item instanceof Dewdrop` can be
 * evaluated, and Dungeon.challenges is the static the class reads. All logic
 * under test is the real Challenges.java.
 *
 * Output format ('#' starts a comment line, fields are single-space separated):
 *
 *   MAX_VALUE <value>
 *   MAX_CHALS <value>
 *   NAME_IDS <n> <name>...            n entries, index-aligned with MASKS
 *   MASKS <n> <mask>...
 *   ACTIVE <mask> <count>            activeChallenges(mask), every 0..MAX_VALUE
 *   DEFAULT_MASK <mask>              value written to Dungeon.challenges
 *   ACTIVE_DEFAULT <count>           activeChallenges() with that mask
 *   ITEM_BLOCKED_DEWDROP <0|1>        isItemBlocked(new Dewdrop())
 *   ITEM_BLOCKED_ITEM <0|1>           isItemBlocked(new Item())
 *   HERBALISM_MASK <mask>            Dungeon.challenges = NO_HERBALISM
 *   ITEM_BLOCKED_DEWDROP_HERBALISM <0|1>
 *   ITEM_BLOCKED_ITEM_HERBALISM <0|1>
 *
 * Regenerate from the repo root (Java tree is the sibling checkout):
 *
 *   javac -encoding UTF-8 -d build/java-golden/challenges \
 *         -sourcepath tests/challenges/java/stubs \
 *         ../shattered-pixel-dungeon/core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/Challenges.java \
 *         tests/challenges/java/GenChallengesTable.java
 *   java -cp build/java-golden/challenges GenChallengesTable \
 *         tests/challenges/challenges_golden.txt
 */
public class GenChallengesTable {

    static int b(boolean v) {
        return v ? 1 : 0;
    }

    public static void main(String[] args) throws Exception {
        StringBuilder out = new StringBuilder();
        out.append("# Challenges golden table for the C++ port (tests/challenges/test_challenges.cpp).\n");
        out.append("# Generated from the UNMODIFIED upstream Challenges.java by\n");
        out.append("# tests/challenges/java/GenChallengesTable.java -- do not edit by hand.\n");

        out.append("MAX_VALUE ").append(Challenges.MAX_VALUE).append('\n');
        out.append("MAX_CHALS ").append(Challenges.MAX_CHALS).append('\n');

        out.append("NAME_IDS ").append(Challenges.NAME_IDS.length);
        for (String s : Challenges.NAME_IDS) out.append(' ').append(s);
        out.append('\n');

        out.append("MASKS ").append(Challenges.MASKS.length);
        for (int m : Challenges.MASKS) out.append(' ').append(m);
        out.append('\n');

        // Every mask the format can represent, counted by the real method.
        for (int mask = 0; mask <= Challenges.MAX_VALUE; mask++) {
            out.append("ACTIVE ").append(mask)
               .append(' ').append(Challenges.activeChallenges(mask))
               .append('\n');
        }

        // The no-arg overload reads Dungeon.challenges.
        int defaultMask = 0b101010101; // 341: five bits, includes no_herbalism? no
        Dungeon.challenges = defaultMask;
        out.append("DEFAULT_MASK ").append(defaultMask).append('\n');
        out.append("ACTIVE_DEFAULT ").append(Challenges.activeChallenges()).append('\n');
        out.append("ITEM_BLOCKED_DEWDROP ").append(b(Challenges.isItemBlocked(new Dewdrop()))).append('\n');
        out.append("ITEM_BLOCKED_ITEM ").append(b(Challenges.isItemBlocked(new Item()))).append('\n');

        // ... and with herbalism on, the one challenge isItemBlocked looks at.
        Dungeon.challenges = Challenges.NO_HERBALISM;
        out.append("HERBALISM_MASK ").append(Challenges.NO_HERBALISM).append('\n');
        out.append("ITEM_BLOCKED_DEWDROP_HERBALISM ").append(b(Challenges.isItemBlocked(new Dewdrop()))).append('\n');
        out.append("ITEM_BLOCKED_ITEM_HERBALISM ").append(b(Challenges.isItemBlocked(new Item()))).append('\n');

        if (args.length > 0) {
            Files.write(Paths.get(args[0]), out.toString().getBytes(StandardCharsets.UTF_8));
        } else {
            System.out.print(out);
        }
    }
}
