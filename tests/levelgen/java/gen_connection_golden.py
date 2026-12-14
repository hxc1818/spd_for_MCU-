#!/usr/bin/env python3
"""Regenerate tests/levelgen/connection_golden.txt from the real Java table.

Compiles the UNMODIFIED upstream ConnectionRoom.java with the real
com.watabou.utils.Random against stubs for its six concrete rooms and for
Room/Level/Dungeon/Reflection, then runs GenConnectionGolden.

Usage:
    python tests/levelgen/java/gen_connection_golden.py --src <JAVA_TREE>
"""
from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SCRATCH = ROOT / 'build' / 'java-golden' / 'levelgen-connection'
GOLDEN = ROOT / 'tests' / 'levelgen' / 'connection_golden.txt'
DEFAULT_JAVA = ROOT.parent / 'shattered-pixel-dungeon'

GAME_PKG = 'com/shatteredpixel/shatteredpixeldungeon'
JAVA_GAME_PKG = 'com.shatteredpixel.shatteredpixeldungeon'
CONN_PKG = GAME_PKG + '/levels/rooms/connection'
JAVA_CONN_PKG = JAVA_GAME_PKG + '.levels.rooms.connection'

ROOMS = ['TunnelRoom', 'BridgeRoom', 'PerimeterRoom', 'WalkwayRoom',
         'RingTunnelRoom', 'RingBridgeRoom']


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding='utf-8', newline='\n')


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--src', default=str(DEFAULT_JAVA))
    args = ap.parse_args(argv[1:])
    java_tree = Path(args.src)

    real = (java_tree / 'core' / 'src' / 'main' / 'java' / CONN_PKG /
            'ConnectionRoom.java')
    random_java = (java_tree / 'SPD-classes' / 'src' / 'main' / 'java' /
                   'com' / 'watabou' / 'utils' / 'Random.java')
    if not real.exists():
        raise SystemExit(f'ConnectionRoom.java not found under {java_tree}')

    if SCRATCH.exists():
        shutil.rmtree(SCRATCH)
    src = SCRATCH / 'src'
    out = SCRATCH / 'classes'
    src.mkdir(parents=True)
    out.mkdir(parents=True)

    write(src / CONN_PKG / 'ConnectionRoom.java',
          real.read_text(encoding='utf-8'))
    write(src / 'com' / 'watabou' / 'utils' / 'Random.java',
          random_java.read_text(encoding='utf-8'))
    write(src / 'com' / 'watabou' / 'noosa' / 'Game.java',
          'package com.watabou.noosa;\n\n'
          'public class Game {\n'
          '    public static float elapsed;\n'
          '    public static void reportException(Exception e) { throw new RuntimeException(e); }\n'
          '}\n')
    write(src / GAME_PKG / 'Dungeon.java',
          f'package {JAVA_GAME_PKG};\n\n'
          'public class Dungeon {\n    public static int depth = 1;\n}\n')
    write(src / GAME_PKG / 'levels' / 'Level.java',
          f'package {JAVA_GAME_PKG}.levels;\n\n'
          'public class Level { }\n')
    write(src / GAME_PKG / 'levels' / 'rooms' / 'Room.java',
          f'package {JAVA_GAME_PKG}.levels.rooms;\n\n'
          f'import {JAVA_GAME_PKG}.levels.Level;\n\n'
          'public abstract class Room {\n'
          '    public static final int ALL = 0;\n'
          '    public int minWidth() { return -1; }\n'
          '    public int maxWidth() { return -1; }\n'
          '    public int minHeight() { return -1; }\n'
          '    public int maxHeight() { return -1; }\n'
          '    public int minConnections(int direction) { return 0; }\n'
          '    public abstract void paint(Level level);\n}\n')
    write(src / 'com' / 'watabou' / 'utils' / 'Reflection.java',
          'package com.watabou.utils;\n\n'
          'public class Reflection {\n'
          '    public static <T> T newInstance(Class<T> cl) {\n'
          '        try { return cl.getDeclaredConstructor().newInstance(); }\n'
          '        catch (Exception e) { throw new RuntimeException(e); }\n'
          '    }\n}\n')
    for room in ROOMS:
        write(src / CONN_PKG / (room + '.java'),
              f'package {JAVA_CONN_PKG};\n\n'
              f'import {JAVA_GAME_PKG}.levels.Level;\n\n'
              f'public class {room} extends ConnectionRoom {{\n'
              '    public void paint(Level level) { }\n}\n')
    write(src / 'GenConnectionGolden.java',
          (Path(__file__).resolve().parent / 'GenConnectionGolden.java')
          .read_text(encoding='utf-8'))

    java_files = sorted(str(p) for p in src.rglob('*.java'))
    subprocess.run(['javac', '-d', str(out)] + java_files, check=True)
    result = subprocess.run(['java', '-cp', str(out), 'GenConnectionGolden'],
                            check=True, capture_output=True, text=True)
    GOLDEN.write_text(result.stdout, encoding='utf-8', newline='\n')
    print(f'wrote {GOLDEN.relative_to(ROOT)} '
          f'({len(result.stdout.splitlines())} lines)')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
