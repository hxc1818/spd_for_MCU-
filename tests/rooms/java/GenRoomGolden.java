import com.shatteredpixel.shatteredpixeldungeon.Dungeon;
import com.shatteredpixel.shatteredpixeldungeon.levels.Level;
import com.shatteredpixel.shatteredpixeldungeon.levels.Terrain;
import com.shatteredpixel.shatteredpixeldungeon.levels.features.LevelTransition;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CirclePitRoom;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CircleWallRoom;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.EmptyRoom;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SkullsRoom;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StandardRoom;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.ExitRoom;
import com.watabou.utils.Point;
import com.watabou.utils.Random;
import com.watabou.utils.Rect;

import java.io.FileOutputStream;
import java.io.PrintStream;
import java.util.ArrayList;
import java.util.Arrays;

/**
 * Java golden generator for the C++ Room/StandardRoom/ExitRoom port
 * (tests/rooms/test_rooms_golden.cpp).
 *
 * Runs the UNMODIFIED upstream Room.java, StandardRoom.java and ExitRoom.java
 * against minimal stubs (tests/rooms/java/gen_room_golden.py writes them into a
 * scratch tree): Level, Dungeon, Bundle, Bundlable, Reflection, Game. It fixes
 * the RNG seed, constructs the same ExitRoom, dumps its rect/geometry, a
 * random-cell sequence, the painted map and the exit transition.
 *
 * The C++ test replays the exact same sequence and compares line by line. Any
 * divergence in Room's geometry, inclusive size, RNG draw order or painting is
 * therefore a diff, not a guess.
 *
 * Regenerate with tests/rooms/java/gen_room_golden.py --src <JAVA_TREE>
 * (writes tests/rooms/room_golden.txt).
 */
public class GenRoomGolden {

    /** Minimal concrete Room: Room.paint is abstract and this golden only
     *  needs an instance for the intersect/set-copy checks. */
    static class PlainRoom extends Room {
        @Override
        public void paint(Level level) {
        }
    }

    /**
     * Shared dump for the standard-room section: the data methods (dimensions,
     * weights, flag arrays) and the painted map. The C++ test
     * (tests/rooms/test_rooms_golden.cpp) replays exactly these calls.
     *
     * The room is forced to min+3 clamped to max so every size category is
     * paintable, then a door is put on its right edge so the shared door-loop
     * branch is exercised. PROBS are printed as raw float bits: Java's
     * Float.toString and C++'s printf do not agree on float formatting, and
     * the bit pattern is the exact value.
     */
    static void dumpStandardRoom(PrintStream out, StandardRoom room) {
        out.println("ROOM " + room.getClass().getSimpleName());
        out.println("SIZE_CAT " + room.sizeCat.name());
        out.print("PROBS");
        for (float p : room.sizeCatProbs()) {
            out.print(" " + Float.floatToIntBits(p));
        }
        out.println();

        int forceW = Math.min(room.minWidth() + 3, room.maxWidth());
        int forceH = Math.min(room.minHeight() + 3, room.maxHeight());
        out.println("FORCED " + (room.forceSize(forceW, forceH) ? 1 : 0));
        out.println("RECT " + room.left + " " + room.top + " " +
                room.right + " " + room.bottom);
        out.println("WIDTH " + room.width());
        out.println("HEIGHT " + room.height());
        out.println("MINMAX " + room.minWidth() + " " + room.maxWidth() + " " +
                room.minHeight() + " " + room.maxHeight());
        out.println("WEIGHTS " + room.sizeFactor() + " " +
                room.mobSpawnWeight() + " " + room.connectionWeight());

        PlainRoom nb = new PlainRoom();
        nb.set(room.right, room.top + 1, room.right + 6, room.bottom - 1);
        room.addNeigbour(nb);
        Room.Door door = new Room.Door(room.right, room.top + room.height() / 2);
        room.connected.put(nb, door);
        nb.connected.put(room, door);

        // A second door on the bottom edge exercises the height() branch of
        // the shared door loop; insertion order is the map's iteration order.
        PlainRoom nb2 = new PlainRoom();
        nb2.set(room.left + 1, room.bottom, room.left + 6, room.bottom + 6);
        room.addNeigbour(nb2);
        Room.Door door2 = new Room.Door(room.left + room.width() / 2,
                room.bottom);
        room.connected.put(nb2, door2);
        nb2.connected.put(room, door2);

        Level level = new Level();
        level.map = new int[level.width() * level.height()];
        Arrays.fill(level.map, Terrain.WALL);

        room.paint(level);

        out.println("DOORTYPE " + door.type + " " + door2.type);
        for (int i = 0; i < level.map.length; i++) {
            out.println("CELL " + i + " " + level.map[i]);
        }
    }

    public static void main(String[] args) throws Exception {
        PrintStream out = new PrintStream(new FileOutputStream(args[0]), true,
                "UTF-8");
        out.println("# Room/ExitRoom golden for tests/rooms/test_rooms_golden.cpp.");
        out.println("# Generated by tests/rooms/java/GenRoomGolden.java from the");
        out.println("# UNMODIFIED upstream Room/StandardRoom/ExitRoom sources --");
        out.println("# do not edit by hand.");

        // The generator stack is what every draw below comes from.
        long seed = 0x5EEDL;
        Random.pushGenerator(seed);
        try {
            out.println("SEED " + seed);

            // Construction consumes the sizeCat draw; forceSize consumes the
            // two NormalIntRange draws (x first, then y).
            ExitRoom room = new ExitRoom();
            out.println("SIZE_CAT " + room.sizeCat.name());
            out.println("FORCED " + (room.forceSize(7, 6) ? 1 : 0));
            out.println("RECT " + room.left + " " + room.top + " " +
                    room.right + " " + room.bottom);
            out.println("WIDTH " + room.width());
            out.println("HEIGHT " + room.height());

            int[][] probe = {{1, 2}, {2, 3}, {4, 4}, {7, 6}, {8, 7},
                    {8, 4}, {2, 7}, {9, 9}, {0, 0}, {6, 5}};
            for (int[] p : probe) {
                out.println("INSIDE " + p[0] + " " + p[1] + " " +
                        (room.inside(new Point(p[0], p[1])) ? 1 : 0));
            }

            PlainRoom other = new PlainRoom();
            other.set(5, 4, 10, 9);
            Rect inter = room.intersect(other);
            out.println("INTERSECT " + inter.left + " " + inter.top + " " +
                    inter.right + " " + inter.bottom);

            PlainRoom copySource = new PlainRoom();
            copySource.set(11, 12, 14, 16);
            PlainRoom copy = new PlainRoom();
            copy.set(copySource);
            out.println("SETCOPY " + copy.left + " " + copy.top + " " +
                    copy.right + " " + copy.bottom);

            // Connection logic: no RNG involved.
            PlainRoom na = new PlainRoom();
            na.set(0, 0, 4, 4);
            PlainRoom nb = new PlainRoom();
            nb.set(4, 0, 8, 4);
            out.println("ADDNEIGHBOUR " + (na.addNeigbour(nb) ? 1 : 0));
            out.println("CANCONNECT " + (na.canConnect(nb) ? 1 : 0));
            out.println("CONNECT " + (na.connect(nb) ? 1 : 0));
            out.println("CURCONN " + na.curConnections(Room.ALL) + " " +
                    na.curConnections(Room.RIGHT) + " " +
                    na.curConnections(Room.LEFT) + " " +
                    na.curConnections(Room.TOP) + " " +
                    na.curConnections(Room.BOTTOM));
            out.println("REMCONN " + na.remConnections(Room.ALL) + " " +
                    na.remConnections(Room.RIGHT) + " " +
                    na.remConnections(Room.LEFT));
            Room.Door nd = new Room.Door(4, 2);
            na.connected.put(nb, nd);
            nb.connected.put(na, nd);
            out.println("EDGES " + na.edges().size());
            nd.set(Room.Door.Type.REGULAR);
            out.println("EDGES " + na.edges().size());
            nd.set(Room.Door.Type.LOCKED);
            out.println("EDGES " + na.edges().size());
            out.println("DOORTYPE " + nd.type);
            na.clearConnections();
            out.println("CLEARED " + na.neigbours.size() + " " +
                    na.connected.size() + " " + nb.neigbours.size() + " " +
                    nb.connected.size());

            for (int i = 0; i < 5; i++) {
                Point p = room.random();
                out.println("RANDOM " + p.x + " " + p.y);
            }
            for (int i = 0; i < 5; i++) {
                Point p = room.random(2);
                out.println("RANDOM2 " + p.x + " " + p.y);
            }
            Point c = room.center();
            out.println("CENTER " + c.x + " " + c.y);

            // Painting. The Level stub starts as a WALL map, exactly like
            // Level.setSize() does.
            Level level = new Level();
            level.map = new int[level.width() * level.height()];
            Arrays.fill(level.map, Terrain.WALL);

            Dungeon.depth = 1;
            Dungeon.branch = 0;
            room.paint(level);

            for (int i = 0; i < level.map.length; i++) {
                out.println("CELL " + i + " " + level.map[i]);
            }

            LevelTransition t = level.transitions.get(0);
            out.println("TRANSITION " + t.centerCell + " " + t.type + " " +
                    t.destDepth + " " + t.destBranch + " " + t.destType);
            out.println("EXIT " + level.exit());

            Point ep = level.cellToPoint(t.centerCell);
            out.println("CANPLACE " + ep.x + " " + ep.y + " " +
                    (room.canPlaceCharacter(ep, level) ? 1 : 0));
            Point ip = new Point(2, 2);
            out.println("CANPLACE " + ip.x + " " + ip.y + " " +
                    (room.canPlaceCharacter(ip, level) ? 1 : 0));
            Point wp = new Point(0, 0);
            out.println("CANPLACE " + wp.x + " " + wp.y + " " +
                    (room.canPlaceCharacter(wp, level) ? 1 : 0));

            // ---- generated standard rooms + the CirclePitRoom exception ----
            // Each construction draws its size category from the same seeded
            // stream, then forceSize draws twice, exactly like the C++ replay.
            dumpStandardRoom(out, new CircleWallRoom());
            dumpStandardRoom(out, new EmptyRoom());
            dumpStandardRoom(out, new SkullsRoom());
            dumpStandardRoom(out, new CirclePitRoom());
        } finally {
            Random.popGenerator();
        }
    }
}
