#!/usr/bin/env python3
"""Regenerate tests/rooms/room_golden.txt from the real Java room code.

The golden is produced by running the UNMODIFIED upstream Room.java,
StandardRoom.java, ExitRoom.java, Painter.java, LevelTransition.java, Terrain.java
and com.watabou.utils.{Rect,Point,Random,Graph} against minimal stubs, with a
fixed RNG seed (GenRoomGolden.java is the Java program).

Why a driver instead of a one-line javac:
  * StandardRoom's static table names all ~35 concrete standard rooms and
    ExitRoom's names all ~20 exit variants. They are only used as class
    literals (never instantiated), so the driver writes one-line stubs for
    exactly the names the two real files list -- parsed from the real files, so
    the list cannot drift.
  * The stub set (Level, Dungeon, Bundle, Bundlable, Reflection, Game) is small
    but has to live in the right Java packages; keeping it here means no fake
    .java files are committed next to the real test.

Nothing is written outside build/java-golden/rooms (gitignored) except the
golden file itself.

Usage (from the repo root; JAVA_TREE is the read-only reference checkout):

    python tests/rooms/java/gen_room_golden.py --src <JAVA_TREE>

Requires a JDK (javac/java on PATH). CI does not run this; the golden is
committed and test_rooms_golden.cpp consumes it.
"""
from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SCRATCH = ROOT / 'build' / 'java-golden' / 'rooms'
GOLDEN = ROOT / 'tests' / 'rooms' / 'room_golden.txt'
DEFAULT_JAVA = ROOT.parent / 'shattered-pixel-dungeon'

GAME_PKG = 'com/shatteredpixel/shatteredpixeldungeon'
JAVA_GAME_PKG = 'com.shatteredpixel.shatteredpixeldungeon'

# Rooms compiled from their REAL sources below (and therefore not stubbed).
# Keep in sync with the classes dumped by GenRoomGolden.java.
REAL_ROOMS = {'EmptyRoom', 'CircleWallRoom', 'SkullsRoom', 'CirclePitRoom'}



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


def write_stubs(java_tree: Path) -> None:
    stubs = SCRATCH / 'stubs'
    if stubs.exists():
        # A stale stub for a room that is now compiled for real would be a
        # duplicate class on the sourcepath.
        shutil.rmtree(stubs)

    # ---- the two static room tables of the classes under test -------------
    standard_dir = (stubs / GAME_PKG / 'levels' / 'rooms' / 'standard')
    standard_java = (java_tree / 'core' / 'src' / 'main' / 'java' / GAME_PKG /
                     'levels' / 'rooms' / 'standard' / 'StandardRoom.java')
    for name in room_stub_names(standard_java):
        if name in REAL_ROOMS:
            continue
        write(standard_dir / f'{name}.java',
              'package com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard;\n'
              'import com.shatteredpixel.shatteredpixeldungeon.levels.Level;\n'
              f'public class {name} extends StandardRoom {{\n'
              '    public void paint(Level level) { }\n'
              '}\n')

    exit_dir = (stubs / GAME_PKG / 'levels' / 'rooms' / 'standard' / 'exit')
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

    # ---- minimal stubs for the real classes' non-room dependencies --------
    write(stubs / GAME_PKG / 'levels' / 'Level.java', f'''\
package {JAVA_GAME_PKG}.levels;

import {JAVA_GAME_PKG}.levels.features.LevelTransition;
import com.watabou.utils.Point;

import java.util.ArrayList;

/** Stub: only the members Room/Painter/LevelTransition/ExitRoom actually use. */
public class Level {{
    public int[] map;
    public ArrayList<LevelTransition> transitions = new ArrayList<>();
    public int w = 20;
    public int h = 20;

    public int width() {{ return w; }}
    public int height() {{ return h; }}
    public int pointToCell(Point p) {{ return p.x + p.y * width(); }}
    public Point cellToPoint(int cell) {{ return new Point(cell % width(), cell / width()); }}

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

/** Stub: the two statics the room code reads. */
public class Dungeon {{
    public static int depth;
    public static int branch;
    public static com.shatteredpixel.shatteredpixeldungeon.levels.Level level;
}}
''')

    write(stubs / 'com' / 'watabou' / 'utils' / 'Bundle.java', '''\
package com.watabou.utils;

/** Stub: the Bundle surface Room/Door/LevelTransition compile against. The
 *  real save behaviour is pinned by the C++ Bundle tests, not here. */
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

    write(stubs / 'com' / 'watabou' / 'noosa' / 'Game.java', '''\
package com.watabou.noosa;

/** Stub: the only Game member com.watabou.utils.Random touches. */
public class Game {
    public static void reportException(Exception e) {
        throw new RuntimeException(e);
    }
}
''')


def real_sources(java_tree: Path) -> list[Path]:
    core = java_tree / 'core' / 'src' / 'main' / 'java'
    spd = java_tree / 'SPD-classes' / 'src' / 'main' / 'java'
    standard = core / GAME_PKG / 'levels' / 'rooms' / 'standard'
    return [
        core / GAME_PKG / 'levels' / 'Terrain.java',
        core / GAME_PKG / 'levels' / 'features' / 'LevelTransition.java',
        core / GAME_PKG / 'levels' / 'painters' / 'Painter.java',
        core / GAME_PKG / 'levels' / 'rooms' / 'Room.java',
        standard / 'StandardRoom.java',
        standard / 'EmptyRoom.java',
        standard / 'CircleWallRoom.java',
        standard / 'SkullsRoom.java',
        standard / 'CirclePitRoom.java',
        core / GAME_PKG / 'levels' / 'rooms' / 'standard' / 'exit' / 'ExitRoom.java',
        spd / 'com' / 'watabou' / 'utils' / 'Graph.java',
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

    stub_sources = [
        stubs / GAME_PKG / 'levels' / 'Level.java',
        stubs / GAME_PKG / 'Dungeon.java',
        stubs / 'com' / 'watabou' / 'utils' / 'Bundle.java',
        stubs / 'com' / 'watabou' / 'utils' / 'Bundlable.java',
        stubs / 'com' / 'watabou' / 'utils' / 'Reflection.java',
        stubs / 'com' / 'watabou' / 'noosa' / 'Game.java',
    ]

    sources = [str(p) for p in stub_sources + real_sources(java_tree)]
    sources.append(str(ROOT / 'tests' / 'rooms' / 'java' / 'GenRoomGolden.java'))

    javac = ['javac', '-encoding', 'UTF-8', '-nowarn', '-d', str(classes),
             '-sourcepath', str(stubs)] + sources
    print('+', ' '.join(javac))
    subprocess.run(javac, check=True)

    java = ['java', '-cp', str(classes), 'GenRoomGolden', str(GOLDEN)]
    print('+', ' '.join(java))
    subprocess.run(java, check=True)

    print(f'wrote {GOLDEN}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
