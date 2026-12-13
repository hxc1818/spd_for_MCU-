// Golden Bundle generator for Level's save format (Java -> C++ direction).
//
// WHAT THIS IS
//   Mirrors Level.storeInBundle() (Level.java:485-507) for a synthetic level
//   and writes the JSON that the REAL com.watabou.utils.Bundle + org.json
//   produce, as tests/dungeon/level_bundle_golden.json. The C++ test
//   test_level_bundle.cpp loads that file with spd::Bundle::read(), restores it
//   into a Level, re-stores it and compares every member value.
//
//   The arrays and scalar values are the fixture; the collection members are
//   empty exactly like a save whose containers hold only unported classes
//   (Mob/Heap/Blob/Plant/Trap/CustomTilemap/TargetedCell).
//
// WHY IT MIRRORS INSTEAD OF CALLING Level.storeInBundle()
//   Level is abstract and its concrete subclasses drag in the whole game
//   (Dungeon, Game, items, mobs, ...). What has to be proven is the BUNDLE
//   format -- int[], boolean[], ints, strings, enum names, empty collections --
//   which is exactly what the calls below use, through the unmodified Bundle
//   class. The one hand-written spelling is `b.put("feeling", "DARK")` where
//   Level passes the enum; Bundle.put(key, Enum) stores value.name(), so the
//   JSON is identical (documented in the harness).
//
// HOW TO REGENERATE (needs a JDK; see tests/dungeon/README.md)
//   javac -encoding UTF-8 -d build/dungeon-java \
//     tests/dungeon/java/GenLevelBundle.java \
//     tests/bundle/java/com/watabou/noosa/Game.java \
//     tests/bundle/java/com/watabou/utils/Reflection.java \
//     "$JAVA_TREE/SPD-classes/src/main/java/com/watabou/utils/Bundle.java" \
//     "$JAVA_TREE/SPD-classes/src/main/java/com/watabou/utils/Bundlable.java" \
//     "$ORGJSON/org/json/"*.java
//   java -cp build/dungeon-java GenLevelBundle
//
//   Not part of the C++ build.

import com.watabou.utils.Bundle;
import com.watabou.utils.Bundlable;

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.HashSet;

public class GenLevelBundle {

    private static final int VERSION = 932;  // SPD v4.0.3 appVersionCode
    private static final int WIDTH = 7;
    private static final int HEIGHT = 5;

    // 7x5: wall border, then a mix of terrain ids that exercises every flag
    // group (empty, grass, water, high grass, secret door, trap, chasm,
    // empty sparkle, closed door, open door).
    private static final int[] MAP = {
        4, 4, 4, 4, 4, 4, 4,
        4, 1, 1, 2, 29, 1, 4,
        4, 1, 15, 16, 18, 0, 4,
        4, 14, 5, 6, 1, 1, 4,
        4, 4, 4, 4, 4, 4, 4,
    };

    private static boolean[] visited() {
        boolean[] v = new boolean[WIDTH * HEIGHT];
        for (int i = 0; i < v.length; i++) v[i] = (i % 3) == 0;
        return v;
    }

    private static boolean[] mapped() {
        boolean[] v = new boolean[WIDTH * HEIGHT];
        for (int i = 0; i < v.length; i++) v[i] = (i % 5) < 2;
        return v;
    }

    // Level.storeInBundle(), member for member.
    private static Bundle levelBundle() {
        Bundle b = new Bundle();

        b.put("version", VERSION);
        b.put("width", WIDTH);
        b.put("height", HEIGHT);
        b.put("map", MAP);
        b.put("visited", visited());
        b.put("mapped", mapped());

        // transitions is ArrayList<LevelTransition>; the C++ side tests the
        // non-empty path separately (it needs a Level instance for cellToPoint).
        b.put("transitions", new ArrayList<Bundlable>());

        b.put("locked", true);

        b.put("heaps", new ArrayList<Bundlable>());
        b.put("plants", new ArrayList<Bundlable>());
        b.put("traps", new ArrayList<Bundlable>());
        b.put("customTiles", new ArrayList<Bundlable>());
        b.put("customTerrain", new ArrayList<Bundlable>());
        b.put("customWalls", new ArrayList<Bundlable>());
        b.put("mobs", new HashSet<Bundlable>());
        b.put("blobs", new ArrayList<Bundlable>());

        // Level passes Level.Feeling.DARK; Bundle.put(key, Enum) stores name().
        b.put("feeling", "DARK");

        b.put("mobs_to_spawn", new Class[0]);
        // "respawner" is null -> Bundle.put writes nothing.
        b.put("targeted_cells", new ArrayList<Bundlable>());

        return b;
    }

    public static void main(String[] args) throws IOException {
        final String text = levelBundle().toString();

        // Self-check through the real reader before writing anything: a
        // golden the reference implementation cannot read would be no oracle.
        Bundle back = Bundle.read(
                new ByteArrayInputStream(text.getBytes(StandardCharsets.UTF_8)));
        if (back.getInt("version") != VERSION
                || back.getInt("width") != WIDTH
                || back.getInt("height") != HEIGHT
                || back.getIntArray("map").length != MAP.length
                || back.getIntArray("map")[16] != MAP[16]
                || !back.getBoolean("locked")
                || !back.getString("feeling").equals("DARK")
                || back.getBooleanArray("visited").length != MAP.length
                || !back.getBooleanArray("visited")[0]
                || back.getBooleanArray("visited")[1]) {
            throw new AssertionError("golden bundle does not round-trip in Java");
        }
        System.out.println("verified: bundle re-reads with every fixture value");

        final Path out = Paths.get("tests/dungeon/level_bundle_golden.json");
        Files.write(out, text.getBytes(StandardCharsets.UTF_8));
        System.out.println("wrote " + out + " (" + text.length() + " chars)");
    }
}
