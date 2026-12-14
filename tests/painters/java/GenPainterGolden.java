import com.shatteredpixel.shatteredpixeldungeon.Dungeon;
import com.shatteredpixel.shatteredpixeldungeon.levels.Level;
import com.shatteredpixel.shatteredpixeldungeon.levels.painters.CavesPainter;
import com.shatteredpixel.shatteredpixeldungeon.levels.painters.CityPainter;
import com.shatteredpixel.shatteredpixeldungeon.levels.painters.HallsPainter;
import com.shatteredpixel.shatteredpixeldungeon.levels.painters.MiningLevelPainter;
import com.shatteredpixel.shatteredpixeldungeon.levels.painters.PrisonPainter;
import com.shatteredpixel.shatteredpixeldungeon.levels.painters.RegularPainter;
import com.shatteredpixel.shatteredpixeldungeon.levels.painters.SewerPainter;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CirclePitRoom;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CircleWallRoom;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.EmptyRoom;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SkullsRoom;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StandardRoom;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.ExitRoom;
import com.watabou.utils.Random;

import java.io.FileOutputStream;
import java.io.PrintStream;
import java.util.ArrayList;

/**
 * Java golden generator for the C++ level-painter port
 * (tests/painters/test_painters_golden.cpp).
 *
 * Runs the UNMODIFIED upstream painter sources (RegularPainter, SewerPainter,
 * PrisonPainter, CavesPainter, CityPainter, HallsPainter, MiningLevelPainter),
 * Patch, Room and four concrete standard rooms against minimal stubs (written
 * by gen_painter_golden.py), with a fresh fixed RNG seed per scenario.
 *
 * Each scenario dumps, in a stable line format:
 *   SCENARIO <name> / SEED / DEPTH / FEELING / WIDTH / HEIGHT
 *   ROOMS <n> + ROOM <i> <rect> <sizeCat>
 *   DOORS <n> + DOOR <i> <j> <x> <y> <type>          (both directions)
 *   MAP <y> <terrain ids...>                          (one line per row)
 *   POST <4 int draws> <2 float bit patterns>
 *
 * MAP pins the painted geometry; POST pins that the painter consumed exactly
 * the Java number of RNG draws (the generator stack is balanced again after
 * paint(), so the next draws are deterministic).
 *
 * Regenerate with tests/painters/java/gen_painter_golden.py --src <JAVA_TREE>.
 */
public class GenPainterGolden {

    static PrintStream out;

    /** Concrete painter for the "no rooms" path; decorate does nothing. */
    static class PlainPainter extends RegularPainter {
        @Override
        protected void decorate(Level level, ArrayList<Room> rooms) {
        }
    }

    // ---- room helpers: construction draws the size category, set() does not
    static EmptyRoom empty(int l, int t, int r, int b) {
        EmptyRoom x = new EmptyRoom();
        x.set(l, t, r, b);
        return x;
    }

    static CircleWallRoom circleWall(int l, int t, int r, int b) {
        CircleWallRoom x = new CircleWallRoom();
        x.set(l, t, r, b);
        return x;
    }

    static SkullsRoom skulls(int l, int t, int r, int b) {
        SkullsRoom x = new SkullsRoom();
        x.set(l, t, r, b);
        return x;
    }

    static CirclePitRoom circlePit(int l, int t, int r, int b) {
        CirclePitRoom x = new CirclePitRoom();
        x.set(l, t, r, b);
        return x;
    }

    static ExitRoom exit(int l, int t, int r, int b) {
        ExitRoom x = new ExitRoom();
        x.set(l, t, r, b);
        return x;
    }

    static void connect(Room a, Room b) {
        if (!a.connect(b)) {
            throw new RuntimeException("connect failed: "
                    + a.getClass().getSimpleName() + " - "
                    + b.getClass().getSimpleName());
        }
    }

    static void neighbour(Room a, Room b) {
        if (!a.addNeigbour(b)) {
            throw new RuntimeException("addNeigbour failed: "
                    + a.getClass().getSimpleName() + " - "
                    + b.getClass().getSimpleName());
        }
    }

    // ---- dump ---------------------------------------------------------
    static String sizeCatName(Room r) {
        return r instanceof StandardRoom ? ((StandardRoom) r).sizeCat.name()
                : "none";
    }

    static int indexOf(ArrayList<Room> rooms, Room r) {
        for (int i = 0; i < rooms.size(); i++) {
            if (rooms.get(i) == r) return i;
        }
        return -1;
    }

    static void dump(String name, Level level, ArrayList<Room> rooms) {
        out.println("SCENARIO " + name);
        out.println("DEPTH " + Dungeon.depth);
        out.println("FEELING " + level.feeling);
        out.println("WIDTH " + level.width());
        out.println("HEIGHT " + level.height());

        out.println("ROOMS " + rooms.size());
        for (int i = 0; i < rooms.size(); i++) {
            Room r = rooms.get(i);
            out.println("ROOM " + i + " " + r.left + " " + r.top + " "
                    + r.right + " " + r.bottom + " " + sizeCatName(r));
        }

        int doorCount = 0;
        for (Room r : rooms) doorCount += r.connected.size();
        out.println("DOORS " + doorCount);
        for (int i = 0; i < rooms.size(); i++) {
            Room r = rooms.get(i);
            for (Room n : r.connected.keySet()) {
                Room.Door d = r.connected.get(n);
                out.println("DOOR " + i + " " + indexOf(rooms, n) + " "
                        + (d == null ? "null"
                        : d.x + " " + d.y + " " + d.type));
            }
        }

        for (int y = 0; y < level.height(); y++) {
            out.print("MAP " + y);
            for (int x = 0; x < level.width(); x++) {
                out.print(" " + level.map[x + y * level.width()]);
            }
            out.println();
        }

        out.print("POST");
        for (int i = 0; i < 4; i++) {
            out.print(" " + Random.Int(1000));
        }
        for (int i = 0; i < 2; i++) {
            out.print(" " + Float.floatToIntBits(Random.Float()));
        }
        out.println();
    }

    // ---- scenarios ----------------------------------------------------
    // Each pushes its own seeded generator, builds the rooms in a fixed
    // order, paints, dumps, and pops. The C++ replay mirrors this exactly.

    static void sewer() {
        Random.pushGenerator(0x5EEDL);
        try {
            ArrayList<Room> rooms = new ArrayList<>();
            EmptyRoom r0 = empty(2, 3, 13, 10);
            rooms.add(r0);
            CircleWallRoom r1 = circleWall(13, 3, 22, 11);
            rooms.add(r1);
            SkullsRoom r2 = skulls(13, 11, 21, 19);
            rooms.add(r2);
            ExitRoom r3 = exit(4, 11, 13, 19);
            rooms.add(r3);
            CirclePitRoom r4 = circlePit(22, 3, 31, 12);
            rooms.add(r4);

            connect(r0, r1);
            connect(r1, r2);
            connect(r2, r3);
            connect(r1, r4);

            Dungeon.depth = 4;
            Dungeon.branch = 0;
            Dungeon.seed = 0x5EEDL;

            SewerPainter p = new SewerPainter();
            p.setWater(0.35f, 3).setGrass(0.25f, 2);

            Level level = new Level();
            p.paint(level, rooms);
            dump("Sewer", level, rooms);
        } finally {
            Random.popGenerator();
        }
    }

    static void prison() {
        Random.pushGenerator(0x5EEE1L);
        try {
            ArrayList<Room> rooms = new ArrayList<>();
            EmptyRoom r0 = empty(3, 4, 12, 12);
            rooms.add(r0);
            CirclePitRoom r1 = circlePit(12, 4, 21, 13);
            rooms.add(r1);
            SkullsRoom r2 = skulls(12, 13, 20, 20);
            rooms.add(r2);
            EmptyRoom r3 = empty(4, 12, 12, 20);
            rooms.add(r3);

            connect(r0, r1);
            connect(r1, r2);
            connect(r2, r3);
            neighbour(r0, r3);

            Dungeon.depth = 8;
            Dungeon.branch = 0;
            Dungeon.seed = 0x5EEE1L;

            Level level = new Level();
            level.feeling = Level.Feeling.CHASM;
            new PrisonPainter().paint(level, rooms);
            dump("Prison", level, rooms);
        } finally {
            Random.popGenerator();
        }
    }

    static void caves() {
        Random.pushGenerator(0x5EEE2L);
        try {
            ArrayList<Room> rooms = new ArrayList<>();
            EmptyRoom r0 = empty(3, 4, 14, 12);
            rooms.add(r0);
            EmptyRoom r1 = empty(14, 4, 24, 12);
            rooms.add(r1);
            SkullsRoom r2 = skulls(14, 12, 23, 20);
            rooms.add(r2);
            CirclePitRoom r3 = circlePit(4, 12, 14, 21);
            rooms.add(r3);
            EmptyRoom r4 = empty(24, 4, 31, 12);
            rooms.add(r4);

            connect(r0, r1);
            connect(r1, r2);
            connect(r2, r3);
            connect(r1, r4);
            neighbour(r0, r3);

            Dungeon.depth = 10;
            Dungeon.branch = 0;
            Dungeon.seed = 0x5EEE2L;

            Level level = new Level();
            new CavesPainter().paint(level, rooms);
            dump("Caves", level, rooms);
        } finally {
            Random.popGenerator();
        }
    }

    static void city() {
        Random.pushGenerator(0x5EEE3L);
        try {
            ArrayList<Room> rooms = new ArrayList<>();
            EmptyRoom r0 = empty(3, 4, 14, 11);
            rooms.add(r0);
            CircleWallRoom r1 = circleWall(14, 4, 24, 12);
            rooms.add(r1);
            SkullsRoom r2 = skulls(14, 12, 23, 20);
            rooms.add(r2);

            connect(r0, r1);
            connect(r1, r2);

            Dungeon.depth = 14;
            Dungeon.branch = 0;
            Dungeon.seed = 0x5EEE3L;

            Level level = new Level();
            new CityPainter().paint(level, rooms);
            dump("City", level, rooms);
        } finally {
            Random.popGenerator();
        }
    }

    static void cityDeep() {
        Random.pushGenerator(0x5EEE4L);
        try {
            ArrayList<Room> rooms = new ArrayList<>();
            EmptyRoom r0 = empty(5, 5, 12, 12);
            rooms.add(r0);

            Dungeon.depth = 25;
            Dungeon.branch = 0;
            Dungeon.seed = 0x5EEE4L;

            Level level = new Level();
            new CityPainter().paint(level, rooms);
            dump("CityDeep", level, rooms);
        } finally {
            Random.popGenerator();
        }
    }

    static void halls() {
        Random.pushGenerator(0x5EEE5L);
        try {
            ArrayList<Room> rooms = new ArrayList<>();
            EmptyRoom r0 = empty(3, 4, 14, 12);
            rooms.add(r0);
            CircleWallRoom r1 = circleWall(14, 4, 23, 12);
            rooms.add(r1);
            SkullsRoom r2 = skulls(14, 12, 22, 20);
            rooms.add(r2);
            CirclePitRoom r3 = circlePit(4, 12, 14, 21);
            rooms.add(r3);

            connect(r0, r1);
            connect(r1, r2);
            connect(r2, r3);
            neighbour(r0, r3);

            Dungeon.depth = 16;
            Dungeon.branch = 0;
            Dungeon.seed = 0x5EEE5L;

            Level level = new Level();
            new HallsPainter().paint(level, rooms);
            dump("Halls", level, rooms);
        } finally {
            Random.popGenerator();
        }
    }

    static void mining() {
        Random.pushGenerator(0x5EEE6L);
        try {
            ArrayList<Room> rooms = new ArrayList<>();
            EmptyRoom r0 = empty(3, 4, 14, 11);
            rooms.add(r0);
            EmptyRoom r1 = empty(14, 4, 24, 12);
            rooms.add(r1);
            CircleWallRoom r2 = circleWall(14, 12, 23, 20);
            rooms.add(r2);
            EmptyRoom r3 = empty(4, 12, 14, 21);
            rooms.add(r3);

            connect(r0, r1);
            connect(r1, r2);
            connect(r2, r3);

            Dungeon.depth = 17;
            Dungeon.branch = 1;
            Dungeon.seed = 0x5EEE6L;

            MiningLevelPainter p = new MiningLevelPainter();
            p.setGold(60);

            Level level = new Level();
            p.paint(level, rooms);
            dump("Mining", level, rooms);
        } finally {
            Random.popGenerator();
        }
    }

    static void sewerSecrets() {
        Random.pushGenerator(0x5EEE8L);
        try {
            ArrayList<Room> rooms = new ArrayList<>();
            EmptyRoom r0 = empty(2, 3, 13, 10);
            rooms.add(r0);
            CircleWallRoom r1 = circleWall(13, 3, 22, 11);
            rooms.add(r1);
            SkullsRoom r2 = skulls(13, 11, 21, 19);
            rooms.add(r2);
            EmptyRoom r3 = empty(2, 11, 13, 19);
            rooms.add(r3);

            connect(r0, r1);
            connect(r1, r2);
            connect(r2, r3);

            Dungeon.depth = 6;
            Dungeon.branch = 0;
            Dungeon.seed = 0x5EEE8L;

            Level level = new Level();
            level.feeling = Level.Feeling.SECRETS;
            SewerPainter p = new SewerPainter();
            p.setWater(0.2f, 2);
            p.paint(level, rooms);
            dump("SewerSecrets", level, rooms);
        } finally {
            Random.popGenerator();
        }
    }

    static void regularNoRooms() {
        Random.pushGenerator(0x5EEE7L);
        try {
            Dungeon.depth = 5;
            Dungeon.branch = 0;
            Dungeon.seed = 0x5EEE7L;

            Level level = new Level();
            level.setSize(25, 20);

            PlainPainter p = new PlainPainter();
            p.setWater(0.4f, 3).setGrass(0.3f, 2);
            p.paint(level, null);
            dump("RegularNoRooms", level, new ArrayList<>());
        } finally {
            Random.popGenerator();
        }
    }

    public static void main(String[] args) throws Exception {
        out = new PrintStream(new FileOutputStream(args[0]), true, "UTF-8");
        out.println("# Painter golden for tests/painters/test_painters_golden.cpp.");
        out.println("# Generated by tests/painters/java/GenPainterGolden.java from");
        out.println("# the UNMODIFIED upstream painter sources -- do not edit by hand.");

        sewer();
        prison();
        caves();
        city();
        cityDeep();
        halls();
        mining();
        sewerSecrets();
        regularNoRooms();

        out.close();
    }
}
