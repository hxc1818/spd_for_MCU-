import com.shatteredpixel.shatteredpixeldungeon.levels.Terrain;

import java.lang.reflect.Field;
import java.lang.reflect.Modifier;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.Map;
import java.util.TreeMap;

/**
 * Golden table generator for the C++ Terrain port (tests/levels/test_terrain.cpp).
 *
 * Compiles against the UNMODIFIED upstream Terrain.java (the oracle is the
 * real code, not a re-implementation) and prints, for every one of the 256
 * table entries, the id's flags and -- when the id has a name -- that name.
 * The terrain names are collected by reflection over Terrain's public static
 * int fields, so adding a terrain in Java automatically shows up in the
 * golden as long as this generator is re-run.
 *
 * Output format ('#' starts a comment line, fields are single-space separated):
 *
 *   BITS <NAME> <value>              one flag-bit constant
 *   TERRAIN <ordinal> <flags> <NAME|->  all 256 entries, in ordinal order
 *   DISCOVER <from> <to>             Terrain.discover(from), all 256 ids
 *
 * flags are printed as decimal ints (Java's int[]); an unnamed id prints '-'.
 *
 * Regenerate from the repo root (Java tree is the sibling checkout):
 *
 *   javac -encoding UTF-8 -d build/java-golden/levels \
 *         -sourcepath ../shattered-pixel-dungeon/core/src/main/java \
 *         tests/levels/java/GenTerrainTable.java
 *   java -cp build/java-golden/levels GenTerrainTable \
 *         tests/levels/terrain_golden.txt
 */
public class GenTerrainTable {

    // Fields of Terrain that are flag bits, not terrain ids. Everything else
    // that is `public static int` names a terrain.
    static final String[] FLAG_NAMES = {
            "PASSABLE", "LOS_BLOCKING", "FLAMABLE", "SECRET",
            "SOLID", "AVOID", "LIQUID", "PIT"
    };

    static boolean isFlagName(String name) {
        for (String f : FLAG_NAMES) if (f.equals(name)) return true;
        return false;
    }

    public static void main(String[] args) throws Exception {
        StringBuilder out = new StringBuilder();
        out.append("# Terrain golden table for the C++ port (tests/levels/test_terrain.cpp).\n");
        out.append("# Generated from the UNMODIFIED upstream Terrain.java by\n");
        out.append("# tests/levels/java/GenTerrainTable.java -- do not edit by hand.\n");
        out.append("# Format: BITS <NAME> <value> | TERRAIN <ordinal> <flags> <NAME|-> |\n");
        out.append("#         DISCOVER <from> <to>\n");

        // --- flag bits ---------------------------------------------------
        out.append("BITS PASSABLE ").append(Terrain.PASSABLE).append('\n');
        out.append("BITS LOS_BLOCKING ").append(Terrain.LOS_BLOCKING).append('\n');
        out.append("BITS FLAMABLE ").append(Terrain.FLAMABLE).append('\n');
        out.append("BITS SECRET ").append(Terrain.SECRET).append('\n');
        out.append("BITS SOLID ").append(Terrain.SOLID).append('\n');
        out.append("BITS AVOID ").append(Terrain.AVOID).append('\n');
        out.append("BITS LIQUID ").append(Terrain.LIQUID).append('\n');
        out.append("BITS PIT ").append(Terrain.PIT).append('\n');

        // --- names by ordinal, via reflection ----------------------------
        Map<Integer, String> nameByValue = new TreeMap<>();
        int named = 0;
        for (Field f : Terrain.class.getDeclaredFields()) {
            int mods = f.getModifiers();
            if (!Modifier.isPublic(mods) || !Modifier.isStatic(mods)) continue;
            if (f.getType() != int.class) continue;
            if (f.getName().equals("flags") || isFlagName(f.getName())) continue;
            int value = f.getInt(null);
            String prev = nameByValue.put(value, f.getName());
            if (prev != null) {
                throw new IllegalStateException(
                        "two terrain names share id " + value + ": " + prev
                                + " and " + f.getName());
            }
            named++;
        }
        if (named != nameByValue.size()) {
            throw new IllegalStateException("terrain id collision");
        }

        // --- the 256-entry table -----------------------------------------
        for (int i = 0; i < Terrain.flags.length; i++) {
            out.append("TERRAIN ").append(i)
               .append(' ').append(Terrain.flags[i])
               .append(' ').append(nameByValue.getOrDefault(i, "-"))
               .append('\n');
        }
        if (Terrain.flags.length != 256) {
            throw new IllegalStateException("flags is not 256 entries");
        }

        // --- discover() over the whole id space --------------------------
        for (int i = 0; i < 256; i++) {
            out.append("DISCOVER ").append(i)
               .append(' ').append(Terrain.discover(i))
               .append('\n');
        }

        if (args.length > 0) {
            Files.write(Paths.get(args[0]), out.toString().getBytes(StandardCharsets.UTF_8));
        } else {
            System.out.print(out);
        }
    }
}
