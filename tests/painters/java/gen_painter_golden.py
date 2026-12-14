#!/usr/bin/env python3
"""Regenerate tests/painters/painter_golden.txt from the real Java painters.

The golden is produced by running the UNMODIFIED upstream Painter,
RegularPainter, SewerPainter, PrisonPainter, CavesPainter, CityPainter,
HallsPainter, MiningLevelPainter, Patch, Room, StandardRoom, four standard
rooms, ExitRoom, LevelTransition, Terrain, PathFinder and
com.watabou.utils.{Graph,Point,Random,Rect} against minimal stubs, with a
fixed RNG seed per scenario (GenPainterGolden.java is the Java program).

The stub set (Level, Dungeon, ShatteredPixelDungeon, SPDSettings, Document,
DungeonTileSheet, Trap, TrapMechanism, Heap, Item, DarkGold, Mob,
SpecialRoom, ConnectionRoom, the concrete rooms only used in instanceof,
Bundle, Bundlable, Reflection, SparseArray, Game) is written into
build/java-golden/painters (gitignored); nothing is committed except the
golden file itself.

Usage (from the repo root; JAVA_TREE is the read-only reference checkout):

    python tests/painters/java/gen_painter_golden.py --src <JAVA_TREE>

Requires a JDK (javac/java on PATH). CI does not run this; the golden is
committed and test_painters_golden.cpp consumes it.
"""
from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SCRATCH = ROOT / 'build' / 'java-golden' / 'painters'
GOLDEN = ROOT / 'tests' / 'painters' / 'painter_golden.txt'
DEFAULT_JAVA = ROOT.parent / 'shattered-pixel-dungeon'

GAME_PKG = 'com/shatteredpixel/shatteredpixeldungeon'
JAVA_GAME_PKG = 'com.shatteredpixel.shatteredpixeldungeon'

# Rooms compiled from their REAL sources below (and therefore not stubbed).
REAL_STANDARD_ROOMS = {'EmptyRoom', 'CircleWallRoom', 'SkullsRoom', 'CirclePitRoom'}


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding='utf-8', newline='\n')


def room_stub_names(java_file: Path) -> list[str]:
    """Every `rooms.add(X.class);` name in declaration order, deduplicated."""
    text = java_file.read_text(encoding='utf-8')
    names: list[str] = []
    for m in re.finditer(r'rooms\.add\(\s*([A-Za-z_$][\w$]*)\.class\s*\)', text):
        if m.group(1) not in names:
            names.append(m.group(1))
    if not names:
        raise SystemExit(f'no rooms.add(...) entries found in {java_file}')
    return names


def write_room_table_stubs(java_tree: Path, stubs: Path) -> None:
    standard_dir = stubs / GAME_PKG / 'levels' / 'rooms' / 'standard'
    standard_java = (java_tree / 'core' / 'src' / 'main' / 'java' / GAME_PKG /
                     'levels' / 'rooms' / 'standard' / 'StandardRoom.java')
    for name in room_stub_names(standard_java):
        if name in REAL_STANDARD_ROOMS:
            continue
        write(standard_dir / f'{name}.java',
              'package com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard;\n'
              'import com.shatteredpixel.shatteredpixeldungeon.levels.Level;\n'
              f'public class {name} extends StandardRoom {{\n'
              '    public void paint(Level level) { }\n'
              '}\n')

    exit_dir = stubs / GAME_PKG / 'levels' / 'rooms' / 'standard' / 'exit'
    exit_java = (java_tree / 'core' / 'src' / 'main' / 'java' / GAME_PKG /
                 'levels' / 'rooms' / 'standard' / 'exit' / 'ExitRoom.java')
    for name in room_stub_names(exit_java):
        write(exit_dir / f'{name}.java',
              'package com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit;\n'
              'import com.shatteredpixel.shatteredpixeldungeon.levels.Level;\n'
              'import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StandardRoom;\n'
              f'public class {name} extends StandardRoom {{\n'
              '    public void paint(Level level) { }\n'
              '}\n')


def write_stubs(java_tree: Path) -> None:
    stubs = SCRATCH / 'stubs'
    if stubs.exists():
        shutil.rmtree(stubs)

    write_room_table_stubs(java_tree, stubs)

    # ---- minimal stubs for the real classes' non-room dependencies --------
    write(stubs / GAME_PKG / 'levels' / 'Level.java', f'''\
package {JAVA_GAME_PKG}.levels;

import {JAVA_GAME_PKG}.levels.features.LevelTransition;
import {JAVA_GAME_PKG}.actors.mobs.Mob;
import {JAVA_GAME_PKG}.items.Heap;
import {JAVA_GAME_PKG}.levels.traps.Trap;
import com.watabou.utils.Point;
import com.watabou.utils.SparseArray;

import java.util.ArrayList;
import java.util.Arrays;

/** Stub: only the members the painters, Patch and the golden rooms use. The
 *  behaviour mirrors the C++ test fixture (WALL fill on setSize, CHASM on the
 *  CHASM feeling). */
public class Level {{
    public static enum Feeling {{ NONE, CHASM, WATER, GRASS, DARK, LARGE, TRAPS, SECRETS; }}

    public int[] map = new int[0];
    public boolean[] passable = new boolean[0];
    public Feeling feeling = Feeling.NONE;
    public SparseArray<Heap> heaps = new SparseArray<>();
    public SparseArray<Trap> traps = new SparseArray<>();
    public ArrayList<LevelTransition> transitions = new ArrayList<>();

    private int w = 0;
    private int h = 0;

    public int width() {{ return w; }}
    public int height() {{ return h; }}
    public int length() {{ return map.length; }}

    public void setSize(int width, int height) {{
        w = width;
        h = height;
        map = new int[w * h];
        passable = new boolean[w * h];
        Arrays.fill(map, feeling == Feeling.CHASM ? Terrain.CHASM : Terrain.WALL);
        com.watabou.utils.PathFinder.setMapSize(width, height);
    }}

    public int tunnelTile() {{
        return feeling == Feeling.CHASM ? Terrain.EMPTY_SP : Terrain.EMPTY;
    }}

    public int pointToCell(Point p) {{ return p.x + p.y * width(); }}
    public Point cellToPoint(int cell) {{
        return new Point(cell % width(), cell / width());
    }}
    public boolean insideMap(int tile) {{ return tile >= 0 && tile < length(); }}

    public Mob findMob(int pos) {{ return null; }}

    public void setTrap(Trap trap, int pos) {{ traps.put(pos, trap); }}

    public int exit() {{
        for (LevelTransition t : transitions) {{
            if (t.type == LevelTransition.Type.REGULAR_EXIT) return t.cell();
        }}
        return 0;
    }}
}}
''')

    write(stubs / GAME_PKG / 'Dungeon.java', f'''\
package {JAVA_GAME_PKG};

/** Stub: the statics the painters read. */
public class Dungeon {{
    public static int depth;
    public static int branch;
    public static long seed;
    public static com.shatteredpixel.shatteredpixeldungeon.levels.Level level;
}}
''')

    write(stubs / GAME_PKG / 'ShatteredPixelDungeon.java', f'''\
package {JAVA_GAME_PKG};

/** Stub: RegularPainter reports recoverable problems here and continues. */
public class ShatteredPixelDungeon {{
    public static void reportException(Exception e) {{
        throw new RuntimeException(e);
    }}
}}
''')

    write(stubs / GAME_PKG / 'SPDSettings.java', f'''\
package {JAVA_GAME_PKG};

/** Stub: the tutorial flag behind RegularPainter's hidden-door rule. */
public class SPDSettings {{
    public static boolean intro = false;
    public static boolean intro() {{ return intro; }}
}}
''')

    write(stubs / GAME_PKG / 'journal' / 'Document.java', f'''\
package {JAVA_GAME_PKG}.journal;

/** Stub: the guide page flag behind RegularPainter's hidden-door rule. */
public class Document {{
    public static final int GUIDE_SEARCHING = 0;
    public static final Document ADVENTURERS_GUIDE = new Document();
    public static boolean guideSearchingFound = true;
    public boolean isPageFound(int page) {{ return guideSearchingFound; }}
}}
''')

    write(stubs / GAME_PKG / 'tiles' / 'DungeonTileSheet.java', f'''\
package {JAVA_GAME_PKG}.tiles;

import {JAVA_GAME_PKG}.levels.Terrain;

/** Stub: the two pure predicates the painters read, copied from the real
 *  DungeonTileSheet (:178-180, :249-254). The visual half is rendering and is
 *  not needed for level generation. */
public class DungeonTileSheet {{
    public static final int NULL_TILE = -1;

    // final directVisuals values that can affect the CHASM comparison;
    // CHASM = xy(9,2) = 24, WATER = xy(1,3) = 32 (xy is (x-1)+16*(y-1)).
    private static int directVisual(int tile) {{
        switch (tile) {{
            case Terrain.EMPTY: return 0;
            case Terrain.GRASS: return 2;
            case Terrain.EMPTY_WELL: return 19;
            case Terrain.ENTRANCE: return 16;
            case Terrain.EXIT: return 17;
            case Terrain.EMBERS: return 3;
            case Terrain.PEDESTAL: return 20;
            case Terrain.EMPTY_SP: return 4;
            case Terrain.ENTRANCE_SP: return 22;
            case Terrain.SECRET_TRAP:
            case Terrain.TRAP:
            case Terrain.INACTIVE_TRAP:
            case Terrain.CUSTOM_DECO:
            case Terrain.CUSTOM_DECO_EMPTY: return 0;
            case Terrain.CUSTOM_DECO_WTR: return 32;
            case Terrain.EMPTY_DECO: return 1;
            case Terrain.LOCKED_EXIT: return 61;
            case Terrain.UNLOCKED_EXIT: return 60;
            case Terrain.WELL: return 18;
            default: return 24; // CHASM
        }}
    }}

    public static boolean floorTile(int tile) {{
        return tile == Terrain.WATER || directVisual(tile) < 24;
    }}

    private static int[] wallStitcheable = new int[]{{
        Terrain.WALL, Terrain.WALL_DECO, Terrain.SECRET_DOOR,
        Terrain.LOCKED_EXIT, Terrain.UNLOCKED_EXIT, Terrain.BOOKSHELF, NULL_TILE
    }};

    public static boolean wallStitcheable(int tile) {{
        for (int i : wallStitcheable)
            if (tile == i)
                return true;
        return false;
    }}
}}
''')

    write(stubs / GAME_PKG / 'levels' / 'traps' / 'Trap.java', f'''\
package {JAVA_GAME_PKG}.levels.traps;

/** Stub: the members RegularPainter.paintTraps touches. No trap is ever
 *  created in the golden scenarios (setTraps is not called). */
public class Trap {{
    public boolean avoidsClosedSpaces = false;
    public boolean visible = false;
    public boolean canBeHidden = true;

    public Trap reveal() {{ visible = true; return this; }}
    public Trap hide() {{ visible = canBeHidden ? false : true; return this; }}
}}
''')

    write(stubs / GAME_PKG / 'items' / 'trinkets' / 'TrapMechanism.java', f'''\
package {JAVA_GAME_PKG}.items.trinkets;

/** Stub: the trinket-scaled chance RegularPainter.paintTraps uses. */
public class TrapMechanism {{
    public static float revealHiddenTrapChance() {{ return 0.5f; }}
}}
''')

    write(stubs / GAME_PKG / 'items' / 'Heap.java', f'''\
package {JAVA_GAME_PKG}.items;

import java.util.ArrayList;

/** Stub: MiningLevelPainter.generateGold scans heap items for DarkGold. */
public class Heap {{
    public ArrayList<Item> items = new ArrayList<>();
}}
''')

    write(stubs / GAME_PKG / 'items' / 'Item.java', f'''\
package {JAVA_GAME_PKG}.items;

/** Stub: only quantity() is read by MiningLevelPainter.generateGold. */
public class Item {{
    public int quantity() {{ return 1; }}
}}
''')

    write(stubs / GAME_PKG / 'items' / 'quest' / 'DarkGold.java', f'''\
package {JAVA_GAME_PKG}.items.quest;

import {JAVA_GAME_PKG}.items.Item;

/** Stub: the instanceof target in MiningLevelPainter.generateGold. */
public class DarkGold extends Item {{
}}
''')

    write(stubs / GAME_PKG / 'actors' / 'mobs' / 'Mob.java', f'''\
package {JAVA_GAME_PKG}.actors.mobs;

/** Stub: Level.findMob's return type; always null in the golden. */
public class Mob {{
}}
''')

    write(stubs / GAME_PKG / 'levels' / 'rooms' / 'special' / 'SpecialRoom.java', f'''\
package {JAVA_GAME_PKG}.levels.rooms.special;

import {JAVA_GAME_PKG}.levels.rooms.Room;

/** Stub base for the instanceof checks. Abstract: it does not paint. */
public abstract class SpecialRoom extends Room {{
}}
''')

    write(stubs / GAME_PKG / 'levels' / 'rooms' / 'connection' / 'ConnectionRoom.java', f'''\
package {JAVA_GAME_PKG}.levels.rooms.connection;

import {JAVA_GAME_PKG}.levels.rooms.Room;

/** Stub base for the instanceof checks. Abstract: it does not paint. */
public abstract class ConnectionRoom extends Room {{
}}
''')

    write(stubs / GAME_PKG / 'levels' / 'rooms' / 'standard' / 'FissureRoom.java', f'''\
package {JAVA_GAME_PKG}.levels.rooms.standard;

import {JAVA_GAME_PKG}.levels.Level;

/** Stub: only an instanceof target in PrisonPainter. */
public class FissureRoom extends StandardRoom {{
    public void paint(Level level) {{ }}
}}
''')

    write(stubs / GAME_PKG / 'levels' / 'rooms' / 'standard' / 'ChasmBridgeRoom.java', f'''\
package {JAVA_GAME_PKG}.levels.rooms.standard;

import {JAVA_GAME_PKG}.levels.Level;

/** Stub: only an instanceof target in PrisonPainter. */
public class ChasmBridgeRoom extends StandardRoom {{
    public void paint(Level level) {{ }}
}}
''')

    write(stubs / GAME_PKG / 'levels' / 'rooms' / 'quest' / 'BlacksmithRoom.java', f'''\
package {JAVA_GAME_PKG}.levels.rooms.quest;

import {JAVA_GAME_PKG}.levels.Level;
import {JAVA_GAME_PKG}.levels.rooms.standard.StandardRoom;

/** Stub: only an instanceof target in CavesPainter. */
public class BlacksmithRoom extends StandardRoom {{
    public void paint(Level level) {{ }}
}}
''')

    write(stubs / GAME_PKG / 'levels' / 'rooms' / 'quest' / 'MineSecretRoom.java', f'''\
package {JAVA_GAME_PKG}.levels.rooms.quest;

import {JAVA_GAME_PKG}.levels.Level;
import {JAVA_GAME_PKG}.levels.rooms.special.SpecialRoom;

/** Stub: only an instanceof target in MiningLevelPainter. */
public class MineSecretRoom extends SpecialRoom {{
    public void paint(Level level) {{ }}
}}
''')

    write(stubs / 'com' / 'watabou' / 'utils' / 'Bundle.java', '''\
package com.watabou.utils;

/** Stub: the Bundle surface Room/Door/LevelTransition compile against. */
public class Bundle {
    public void put(String key, int value) { }
    public void put(String key, boolean value) { }
    public void put(String key, Object value) { }
    public int getInt(String key) { return 0; }
    public boolean getBoolean(String key) { return false; }
    public boolean contains(String key) { return false; }
    public <T extends Enum<T>> T getEnum(String key, Class<T> type) { return null; }
}
''')

    write(stubs / 'com' / 'watabou' / 'utils' / 'Bundlable.java', '''\
package com.watabou.utils;

public interface Bundlable {
    void restoreFromBundle(Bundle bundle);
    void storeInBundle(Bundle bundle);
}
''')

    write(stubs / 'com' / 'watabou' / 'utils' / 'Reflection.java', '''\
package com.watabou.utils;

/** Stub of the libGDX-backed Reflection, using plain java.lang.reflect. */
public class Reflection {
    @SuppressWarnings("unchecked")
    public static <T> T newInstance(Class<?> cls) {
        try {
            return (T) cls.getDeclaredConstructor().newInstance();
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }
}
''')

    write(stubs / 'com' / 'watabou' / 'utils' / 'SparseArray.java', '''\
package com.watabou.utils;

import java.util.ArrayList;
import java.util.List;
import java.util.TreeMap;

/** Stub of the IntMap-backed SparseArray: only the members the painters use.
 *  A TreeMap gives the ascending-key valueList() order of the real IntMap for
 *  the small non-negative keys levels store. */
public class SparseArray<T> {
    private final TreeMap<Integer, T> map = new TreeMap<>();

    public T put(int key, T value) { return map.put(key, value); }
    public T get(int key) { return map.get(key); }
    public T remove(int key) { return map.remove(key); }
    public int size() { return map.size(); }
    public void clear() { map.clear(); }
    public List<T> valueList() { return new ArrayList<>(map.values()); }
}
''')

    write(stubs / 'com' / 'watabou' / 'noosa' / 'Game.java', '''\
package com.watabou.noosa;

/** Stub: the only Game member com.watabou.utils.Random and
 *  RegularPainter's no-connection report touch. Java logs and continues, so
 *  this prints and continues (the report is not part of the golden). */
public class Game {
    public static void reportException(Exception e) {
        System.err.println("Game.reportException: " + e);
    }
}
''')


def real_sources(java_tree: Path) -> list[Path]:
    core = java_tree / 'core' / 'src' / 'main' / 'java'
    spd = java_tree / 'SPD-classes' / 'src' / 'main' / 'java'
    game = core / GAME_PKG
    standard = game / 'levels' / 'rooms' / 'standard'
    painters = game / 'levels' / 'painters'
    return [
        game / 'levels' / 'Terrain.java',
        game / 'levels' / 'Patch.java',
        game / 'levels' / 'features' / 'LevelTransition.java',
        painters / 'Painter.java',
        painters / 'RegularPainter.java',
        painters / 'SewerPainter.java',
        painters / 'PrisonPainter.java',
        painters / 'CavesPainter.java',
        painters / 'CityPainter.java',
        painters / 'HallsPainter.java',
        painters / 'MiningLevelPainter.java',
        game / 'levels' / 'rooms' / 'Room.java',
        standard / 'StandardRoom.java',
        standard / 'EmptyRoom.java',
        standard / 'CircleWallRoom.java',
        standard / 'SkullsRoom.java',
        standard / 'CirclePitRoom.java',
        standard / 'exit' / 'ExitRoom.java',
        spd / 'com' / 'watabou' / 'utils' / 'BArray.java',
        spd / 'com' / 'watabou' / 'utils' / 'Graph.java',
        spd / 'com' / 'watabou' / 'utils' / 'PathFinder.java',
        spd / 'com' / 'watabou' / 'utils' / 'Point.java',
        spd / 'com' / 'watabou' / 'utils' / 'Random.java',
        spd / 'com' / 'watabou' / 'utils' / 'Rect.java',
    ]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--src', type=Path, default=DEFAULT_JAVA,
                        help='read-only Java reference tree')
    args = parser.parse_args()
    java_tree = args.src.resolve()
    if not (java_tree / 'core' / 'src' / 'main' / 'java').is_dir():
        raise SystemExit(f'not a Shattered Pixel Dungeon tree: {java_tree}')

    SCRATCH.mkdir(parents=True, exist_ok=True)
    write_stubs(java_tree)

    stubs = SCRATCH / 'stubs'
    classes = SCRATCH / 'classes'
    classes.mkdir(exist_ok=True)

    stub_sources = sorted(stubs.rglob('*.java'))

    sources = [str(p) for p in stub_sources + real_sources(java_tree)]
    sources.append(str(ROOT / 'tests' / 'painters' / 'java' / 'GenPainterGolden.java'))

    javac = ['javac', '-encoding', 'UTF-8', '-nowarn', '-d', str(classes),
             '-sourcepath', str(stubs)] + sources
    print(f'+ javac ({len(sources)} sources)')
    subprocess.run(javac, check=True)

    java = ['java', '-cp', str(classes), 'GenPainterGolden', str(GOLDEN)]
    print('+', ' '.join(java))
    subprocess.run(java, check=True)

    print(f'wrote {GOLDEN}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
