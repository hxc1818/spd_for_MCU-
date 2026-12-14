#!/usr/bin/env python3
"""Regenerate tests/levelgen/generator_golden.txt from the real Java Generator.

The golden is produced by compiling and running the UNMODIFIED upstream
Generator.java together with the real com.watabou.utils.Random/GameMath, against
one-line stubs for every item class Generator's static tables name. The stubs
only need to exist as class literals and as instantiable Items for the seeded
trace; the trace records the selected class name plus a probe Long(), so an
RNG-order divergence is visible even when the same class is picked.

Nothing is written outside build/java-golden/levelgen (gitignored) except the
golden file itself.

Usage (from the repo root; JAVA_TREE is the read-only reference checkout):

    python tests/levelgen/java/gen_generator_golden.py --src <JAVA_TREE>

Requires a JDK (javac/java on PATH). CI does not run this; the golden is
committed and consumed by ctest.
"""
from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SCRATCH = ROOT / 'build' / 'java-golden' / 'levelgen'
GOLDEN = ROOT / 'tests' / 'levelgen' / 'generator_golden.txt'
DEFAULT_JAVA = ROOT.parent / 'shattered-pixel-dungeon'

GAME_PKG = 'com/shatteredpixel/shatteredpixeldungeon'
JAVA_GAME_PKG = 'com.shatteredpixel.shatteredpixeldungeon'
WATABOU_PKG = 'com/watabou/utils'

# Base classes and their parent, mirroring the real item hierarchy where
# Generator casts (Armor, MeleeWeapon, MissileWeapon, Artifact, ...).
BASE_PARENTS = {
    'Item': None,
    'Armor': 'Item',
    'MeleeWeapon': 'Item',
    'MissileWeapon': 'Item',
    'Wand': 'Item',
    'Ring': 'Item',
    'Artifact': 'Item',
    'Food': 'Item',
    'Potion': 'Item',
    'Scroll': 'Item',
    'Runestone': 'Item',
    'Trinket': 'Item',
    'Plant': 'Item',
    'Gold': 'Item',
    'Bomb': 'Item',
    'Brew': 'Potion',
    'Elixir': 'Potion',
    'ExoticPotion': 'Potion',
    'ExoticScroll': 'Scroll',
    'Waterskin': 'Item',
    'LiquidMetal': 'Item',
    'Spell': 'Item',
    'ArcaneResin': 'Item',
    'TrinketCatalyst': 'Trinket',
}

# Where each base lives, so the stubs land in the package Generator imports.
BASE_PACKAGES = {
    'Item': 'items',
    'Gold': 'items',
    'Waterskin': 'items',
    'LiquidMetal': 'items',
    'ArcaneResin': 'items',
    'Armor': 'items/armor',
    'MeleeWeapon': 'items/weapon/melee',
    'MissileWeapon': 'items/weapon/missiles',
    'Bomb': 'items/bombs',
    'Wand': 'items/wands',
    'Ring': 'items/rings',
    'Artifact': 'items/artifacts',
    'Food': 'items/food',
    'Potion': 'items/potions',
    'ExoticPotion': 'items/potions/exotic',
    'Brew': 'items/potions/brews',
    'Elixir': 'items/potions/elixirs',
    'Scroll': 'items/scrolls',
    'ExoticScroll': 'items/scrolls/exotic',
    'Runestone': 'items/stones',
    'Trinket': 'items/trinkets',
    'TrinketCatalyst': 'items/trinkets',
    'Plant': 'plants',
}


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding='utf-8', newline='\n')


def base_for(fq: str, simple: str) -> str:
    if simple in BASE_PARENTS:
        return BASE_PARENTS[simple] or ''
    if '.items.armor.' in fq:
        return 'Armor'
    if '.items.weapon.melee.' in fq:
        return 'MeleeWeapon'
    if '.items.weapon.missiles.' in fq:
        return 'MissileWeapon'
    if '.items.wands.' in fq:
        return 'Wand'
    if '.items.rings.' in fq:
        return 'Ring'
    if '.items.artifacts.' in fq:
        return 'Artifact'
    if '.items.food.' in fq:
        return 'Food'
    if '.items.potions.exotic.' in fq:
        return 'ExoticPotion'
    if '.items.potions.brews.' in fq:
        return 'Brew'
    if '.items.potions.elixirs.' in fq:
        return 'Elixir'
    if '.items.potions.' in fq:
        return 'Potion'
    if '.items.scrolls.exotic.' in fq:
        return 'ExoticScroll'
    if '.items.scrolls.' in fq:
        return 'Scroll'
    if '.items.spells.' in fq:
        return 'Spell'
    if '.items.stones.' in fq:
        return 'Runestone'
    if '.items.trinkets.' in fq:
        return 'Trinket'
    if '.items.' in fq:
        return 'Item'
    if '.plants.' in fq:
        return 'Plant'
    return 'Item'


def class_stub(fq: str) -> str:
    pkg, _, simple = fq.rpartition('.')
    base = base_for(fq, simple)
    imports = set()
    if base:
        base_pkg = JAVA_GAME_PKG + '.' + BASE_PACKAGES.get(base, 'items').replace('/', '.')
        if base_pkg != pkg:
            imports.add(f'import {base_pkg}.{base};')
    body = ''
    if simple == 'Item':
        body = ('\n    public Item random() { return this; }\n'
                '    public int image() { return 0; }\n')
    if simple == 'Plant':
        body = '\n    public static class Seed extends Item { }\n'
        imports.add(f'import {JAVA_GAME_PKG}.items.Item;')
    if pkg.endswith('.plants') and simple != 'Plant':
        body = '\n    public static class Seed extends Plant.Seed { }\n'
    if simple == 'ExoticPotion':
        body = ('\n    public static java.util.HashMap<Class<?>, Class<?>> regToExo'
                ' = new java.util.HashMap<>();\n')
    if simple == 'ExoticScroll':
        body = ('\n    public static java.util.HashMap<Class<?>, Class<?>> regToExo'
                ' = new java.util.HashMap<>();\n')
    extends = f' extends {base}' if base else ''
    imp = ''.join(i + '\n' for i in sorted(imports))
    return f'package {pkg};\n\n{imp}\npublic class {simple}{extends} {{{body}}}\n'


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--src', default=str(DEFAULT_JAVA),
                    help='the read-only Java reference checkout')
    args = ap.parse_args(argv[1:])

    java_tree = Path(args.src)
    src_root = (java_tree / 'core' / 'src' / 'main' / 'java')
    classes_root = (java_tree / 'SPD-classes' / 'src' / 'main' / 'java')
    generator_java = (src_root / GAME_PKG / 'items' / 'Generator.java')
    if not generator_java.exists():
        raise SystemExit(f'Generator.java not found under {java_tree}')

    if SCRATCH.exists():
        shutil.rmtree(SCRATCH)
    src = SCRATCH / 'src'
    out = SCRATCH / 'classes'
    src.mkdir(parents=True)
    out.mkdir(parents=True)

    text = generator_java.read_text(encoding='utf-8')
    game_imports = re.findall(
        r'^import\s+(com\.shatteredpixel\.shatteredpixeldungeon\.[\w.]+)\s*;',
        text, re.M)

    written: set[str] = set()
    for fq in game_imports:
        simple = fq.rsplit('.', 1)[-1]
        if simple == 'Dungeon':
            write(src / GAME_PKG / 'Dungeon.java',
                  f'package {JAVA_GAME_PKG};\n\n'
                  'public class Dungeon {\n    public static int depth = 1;\n}\n')
            written.add(fq)
            continue
        if fq in written:
            continue
        pkg_path = fq.replace('.', '/')
        write(src / (pkg_path + '.java'), class_stub(fq))
        written.add(fq)

    # Base classes that Generator names without importing (same package).
    for base, pkg in BASE_PACKAGES.items():
        fq = f'{JAVA_GAME_PKG}.{pkg.replace("/", ".")}.{base}'
        if fq in written:
            continue
        write(src / (fq.replace('.', '/') + '.java'), class_stub(fq))
        written.add(fq)

    # ExoticCrystals: a trinket with the one static Generator calls.
    write(src / GAME_PKG / 'items' / 'trinkets' / 'ExoticCrystals.java',
          f'package {JAVA_GAME_PKG}.items.trinkets;\n\n'
          'public class ExoticCrystals extends Trinket {\n'
          '    public static float consumableExoticChance() { return 0f; }\n}\n')

    # Real framework classes: Random is the RNG oracle, GameMath is used by
    # the tier selection. Game only supplies the two members they touch.
    for real in ('Random', 'GameMath'):
        write(src / WATABOU_PKG / (real + '.java'),
              (classes_root / 'com' / 'watabou' / 'utils' / (real + '.java')).read_text(encoding='utf-8'))
    write(src / 'com' / 'watabou' / 'noosa' / 'Game.java',
          'package com.watabou.noosa;\n\n'
          'public class Game {\n'
          '    public static float elapsed;\n'
          '    public static void reportException(Exception e) { throw new RuntimeException(e); }\n'
          '}\n')
    write(src / WATABOU_PKG / 'Bundle.java',
          'package com.watabou.utils;\n\n'
          'public class Bundle {\n'
          '    public void put(String k, boolean v) { }\n'
          '    public void put(String k, int v) { }\n'
          '    public void put(String k, long v) { }\n'
          '    public void put(String k, float[] v) { }\n'
          '    public boolean getBoolean(String k) { return false; }\n'
          '    public int getInt(String k) { return 0; }\n'
          '    public long getLong(String k) { return 0; }\n'
          '    public float[] getFloatArray(String k) { return new float[0]; }\n'
          '    public boolean contains(String k) { return false; }\n}\n')
    write(src / WATABOU_PKG / 'Reflection.java',
          'package com.watabou.utils;\n\n'
          'public class Reflection {\n'
          '    public static <T> T newInstance(Class<T> cl) {\n'
          '        try { return cl.getDeclaredConstructor().newInstance(); }\n'
          '        catch (Exception e) { throw new RuntimeException(e); }\n'
          '    }\n}\n')

    # The real Generator, copied unmodified.
    write(src / GAME_PKG / 'items' / 'Generator.java', text)
    write(src / 'GenGeneratorGolden.java',
          (Path(__file__).resolve().parent / 'GenGeneratorGolden.java').read_text(encoding='utf-8'))

    java_files = sorted(str(p) for p in src.rglob('*.java'))
    subprocess.run(['javac', '-d', str(out)] + java_files, check=True)
    result = subprocess.run(['java', '-cp', str(out), 'GenGeneratorGolden'],
                            check=True, capture_output=True, text=True)
    GOLDEN.write_text(result.stdout, encoding='utf-8', newline='\n')
    print(f'wrote {GOLDEN.relative_to(ROOT)} ({len(result.stdout.splitlines())} lines)')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
