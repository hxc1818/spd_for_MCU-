#!/usr/bin/env python3
"""Unit tests for tools/gen_rooms.py.

What is covered
    * Planning: a mechanical room (size clamp, size-category weights, flag,
      Painter-only paint with the shared door loop) is planned; unique
      overrides, static room tables, nested types and non-3-entry weight
      arrays are refused with a reason.
    * Determinism: the CLI output is byte-identical under different
      PYTHONHASHSEED values.
    * --check drift detection: fresh output passes; one changed byte in the
      header, the implementation or the skip report fails.

The fixture is a small synthetic Java tree in the real room package (so the
real ported StandardRoom is recognised as its base); the shattered-pixel-
dungeon checkout is never needed. No external deps, plain checks, nonzero
exit.
"""
from __future__ import annotations

import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLS = ROOT / 'tools'
GEN = TOOLS / 'gen_rooms.py'

sys.path.insert(0, str(TOOLS))
import gen_rooms  # noqa: E402  (needs tools/ on sys.path)

PKG = 'com.shatteredpixel.shatteredpixeldungeon'
PKG_PATH = PKG.replace('.', '/')
ROOM_PKG = f'{PKG}.levels.rooms.standard'
SUBTREE = f'core/src/main/java/{PKG_PATH}/levels/rooms/standard'

failures = 0
checks = 0


def check(ok: bool, what: str) -> None:
    global failures, checks
    checks += 1
    if not ok:
        print(f'FAIL: {what}')
        failures += 1


def check_eq(got, want, what: str) -> None:
    check(got == want, f'{what} (got {got!r}, want {want!r})')


PACKAGE = f'package {ROOM_PKG};\n\n'

BASE = '''\
public abstract class StandardRoom {
	public float[] sizeCatProbs() { return new float[]{1, 0, 0}; }
	public int minWidth() { return 4; }
	public int maxWidth() { return 10; }
	public int minHeight() { return 4; }
	public int maxHeight() { return 10; }
	public abstract void paint(Level level);
}
'''

PLAIN = '''\
public class PlainRoom extends StandardRoom {

	@Override
	public float[] sizeCatProbs() {
		return new float[]{0, 3, 1};
	}

	@Override
	public int minWidth() {
		return Math.max(super.minWidth(), 7);
	}

	@Override
	public boolean isExit() {
		return true;
	}

	@Override
	public void paint(Level level) {
		Painter.fill( level, this, Terrain.WALL );
		Painter.fillEllipse( level, this, 1 , Terrain.EMPTY );
		for (Door door : connected.values()) {
			door.set( Door.Type.REGULAR );
			if (door.x == left || door.x == right){
				Painter.drawInside(level, this, door, width()/2, Terrain.EMPTY);
			} else {
				Painter.drawInside(level, this, door, height()/2, Terrain.EMPTY);
			}
		}
	}
}
'''

UNIQUE = '''\
public class UniqueRoom extends StandardRoom {

	@Override
	public void paint(Level level) {
		int x = 3;
		Painter.fill( level, this, Terrain.WALL );
	}
}
'''

NESTED = '''\
public class NestedRoom extends StandardRoom {

	static class Inner { }

	@Override
	public void paint(Level level) {
		Painter.fill( level, this, Terrain.WALL );
	}
}
'''

TABLE = '''\
public class TableRoom extends StandardRoom {

	private static final java.util.ArrayList<Class<?>> rooms =
			new java.util.ArrayList<>();

	@Override
	public void paint(Level level) {
		Painter.fill( level, this, Terrain.WALL );
	}
}
'''

BAD_PROBS = '''\
public class BadProbsRoom extends StandardRoom {

	@Override
	public float[] sizeCatProbs() {
		return new float[]{1, 0, 0, 0};
	}

	@Override
	public void paint(Level level) {
		Painter.fill( level, this, Terrain.WALL );
	}
}
'''

UNPORTED_TERRAIN = '''\
public class UnportedTerrainRoom extends StandardRoom {

	@Override
	public void paint(Level level) {
		Painter.fill( level, this, Terrain.NOT_A_REAL_TERRAIN );
	}
}
'''

MIN_CLAMP = '''\
public class MinClampRoom extends StandardRoom {

	@Override
	public int minWidth() {
		return Math.min(super.minWidth(), 9);
	}

	@Override
	public void paint(Level level) {
		Painter.fill( level, this, Terrain.WALL );
	}
}
'''

ABS_SIZE = '''\
public class AbsSizeRoom extends StandardRoom {

	@Override
	public int minWidth() {
		return Math.abs(super.minWidth());
	}

	@Override
	public void paint(Level level) {
		Painter.fill( level, this, Terrain.WALL );
	}
}
'''

DOOR_SET = '''\
public class DoorSetRoom extends StandardRoom {

	@Override
	public void paint(Level level) {
		Painter.fill( level, this, Terrain.WALL );
		for (Door door : connected.values()) {
			door.set( Door.Type.REGULAR );
			Painter.set(level, door, Terrain.EMPTY);
		}
	}
}
'''

DOOR_SET_BAD_TERRAIN = '''\
public class DoorSetBadTerrainRoom extends StandardRoom {

	@Override
	public void paint(Level level) {
		Painter.fill( level, this, Terrain.WALL );
		for (Door door : connected.values()) {
			door.set( Door.Type.REGULAR );
			Painter.set(level, door, Terrain.NOT_A_REAL_TERRAIN);
		}
	}
}
'''

DOOR_INSET = '''\
public class DoorInsetRoom extends StandardRoom {

	@Override
	public void paint(Level level) {
		Painter.fill( level, this, Terrain.WALL );
		for (Door door : connected.values()) {
			Painter.drawInside(level, this, door, 2, Terrain.EMPTY_SP);
			door.set( Door.Type.REGULAR );
		}
	}
}
'''

DOOR_INSET_NONLITERAL = '''\
public class DoorInsetNonLiteralRoom extends StandardRoom {

	@Override
	public void paint(Level level) {
		Painter.fill( level, this, Terrain.WALL );
		for (Door door : connected.values()) {
			Painter.drawInside(level, this, door, width()/3, Terrain.EMPTY);
			door.set( Door.Type.REGULAR );
		}
	}
}
'''


def make_java_tree(tmp: Path) -> Path:
    base = tmp / SUBTREE
    base.mkdir(parents=True)
    (base / 'StandardRoom.java').write_text(PACKAGE + BASE, encoding='utf-8')
    for name, text in (('PlainRoom', PLAIN), ('UniqueRoom', UNIQUE),
                       ('NestedRoom', NESTED), ('TableRoom', TABLE),
                       ('BadProbsRoom', BAD_PROBS),
                       ('UnportedTerrainRoom', UNPORTED_TERRAIN)):
        (base / f'{name}.java').write_text(PACKAGE + text, encoding='utf-8')
    return tmp


def plan_one(tmp: Path, name: str, text: str):
    root = tmp / f'one_{name}'
    base = root / SUBTREE
    base.mkdir(parents=True)
    (base / 'StandardRoom.java').write_text(PACKAGE + BASE, encoding='utf-8')
    (base / f'{name}.java').write_text(PACKAGE + text, encoding='utf-8')
    index = gen_rooms.gj.scan_java_tree(root)
    gen_rooms.gj.resolve_supers(index, list(index.by_fqcn.values()))
    return gen_rooms.plan_class(index.by_fqcn[f'{ROOM_PKG}.{name}'],
                               gen_rooms.ported_terrain_names())


def run_cli(java_root: Path, out_h: Path, out_cpp: Path, out_skip: Path,
            *extra: str, seed: str | None = None) -> subprocess.CompletedProcess:
    env = dict(os.environ)
    if seed is not None:
        env['PYTHONHASHSEED'] = seed
    return subprocess.run(
        [sys.executable, str(GEN), '--src', str(java_root),
         '--java-subtree', SUBTREE.replace('/', os.sep),
         '--out-h', str(out_h), '--out-cpp', str(out_cpp),
         '--skip-out', str(out_skip), *extra],
        capture_output=True, text=True, env=env, cwd=str(ROOT))


def test_planning(tmp: Path) -> None:
    java_root = make_java_tree(tmp / 'plan')
    index = gen_rooms.gj.scan_java_tree(java_root)
    gen_rooms.gj.resolve_supers(index, list(index.by_fqcn.values()))
    terrain = gen_rooms.ported_terrain_names()

    plain = gen_rooms.plan_class(index.by_fqcn[f'{ROOM_PKG}.PlainRoom'], terrain)
    check(plain.ok, f'PlainRoom is mechanical ({plain.reason})')
    check_eq([(m.java.name, m.kind) for m in plain.methods],
             [('sizeCatProbs', 'probs'), ('minWidth', 'size'),
              ('isExit', 'flag'), ('paint', 'paint')],
             'mechanical methods in source order')
    check(any(m.needs_ctor for m in plain.methods),
          'sizeCatProbs override asks for the deferred constructor')
    paint = [m for m in plain.methods if m.kind == 'paint'][0]
    joined = '\n'.join(paint.body)
    check('Painter::fillEllipse(level, *this, 1, Terrain::EMPTY);' in joined,
          'fillEllipse with margin emitted')
    check('entry.value->x == left || entry.value->x == right' in joined,
          'door branch emitted')
    check('width() / 2' in joined and 'height() / 2' in joined,
          'drawInside dimensions emitted')

    unique = gen_rooms.plan_class(index.by_fqcn[f'{ROOM_PKG}.UniqueRoom'],
                                  terrain)
    check(not unique.ok, 'UniqueRoom is refused')
    check(unique.reason.startswith('paint() statement not supported'),
          f'UniqueRoom reason ({unique.reason})')

    nested = gen_rooms.plan_class(index.by_fqcn[f'{ROOM_PKG}.NestedRoom'],
                                  terrain)
    check(not nested.ok and 'nested type' in nested.reason,
          f'NestedRoom is refused ({nested.reason})')

    table = gen_rooms.plan_class(index.by_fqcn[f'{ROOM_PKG}.TableRoom'], terrain)
    check(not table.ok and 'static field' in table.reason,
          f'TableRoom is refused ({table.reason})')

    bad = gen_rooms.plan_class(index.by_fqcn[f'{ROOM_PKG}.BadProbsRoom'],
                               terrain)
    check(not bad.ok and '4 entries' in bad.reason,
          f'BadProbsRoom is refused ({bad.reason})')

    unported = gen_rooms.plan_class(
        index.by_fqcn[f'{ROOM_PKG}.UnportedTerrainRoom'], terrain)
    check(not unported.ok and 'unported Terrain' in unported.reason,
          f'UnportedTerrainRoom is refused ({unported.reason})')


def test_matchers(tmp: Path) -> None:
    p = plan_one(tmp, 'MinClampRoom', MIN_CLAMP)
    check(p.ok, f'Math.min size clamp is mechanical ({p.reason})')
    size = [m for m in p.methods if m.java.name == 'minWidth'][0]
    check_eq(size.body,
             ['return spd::Math::min(StandardRoom::minWidth(), 9);'],
             'Math.min clamp emitted')

    p = plan_one(tmp, 'AbsSizeRoom', ABS_SIZE)
    check(not p.ok and 'Math.max/Math.min' in p.reason,
          f'Math.abs size formula is refused ({p.reason})')

    p = plan_one(tmp, 'DoorSetRoom', DOOR_SET)
    check(p.ok, f'door-loop Painter.set is mechanical ({p.reason})')
    joined = '\n'.join([m for m in p.methods if m.kind == 'paint'][0].body)
    check('Painter::set(level, *entry.value, Terrain::EMPTY);' in joined,
          'door-loop Painter.set emitted')

    p = plan_one(tmp, 'DoorSetBadTerrainRoom', DOOR_SET_BAD_TERRAIN)
    check(not p.ok and 'unported Terrain' in p.reason,
          f'door-loop Painter.set with unported terrain is refused '
          f'({p.reason})')

    p = plan_one(tmp, 'DoorInsetRoom', DOOR_INSET)
    check(p.ok, f'door-loop drawInside inset is mechanical ({p.reason})')
    joined = '\n'.join([m for m in p.methods if m.kind == 'paint'][0].body)
    check('Painter::drawInside(level, *this, *entry.value, 2, '
          'Terrain::EMPTY_SP);' in joined, 'door-loop drawInside emitted')
    check(joined.index('drawInside') < joined.index('set(Door::Type::REGULAR)'),
          'door-loop statements keep Java source order')

    p = plan_one(tmp, 'DoorInsetNonLiteralRoom', DOOR_INSET_NONLITERAL)
    check(not p.ok and 'door loop statement not supported' in p.reason,
          f'door-loop drawInside with non-literal inset is refused '
          f'({p.reason})')


def test_cli(tmp: Path) -> None:
    java_root = make_java_tree(tmp / 'cli')
    out1 = tmp / 'out1'
    out2 = tmp / 'out2'
    out1.mkdir()
    out2.mkdir()
    paths = (out1 / 'gen.h', out1 / 'gen.cpp', out1 / 'gen.skip.txt')

    r = run_cli(java_root, *paths, seed='0')
    check_eq(r.returncode, 0, f'CLI generation succeeds\n{r.stderr}')
    check(all(p.exists() for p in paths), 'CLI wrote all three files')

    text = paths[0].read_text(encoding='utf-8')
    check('class PlainRoom : public StandardRoom {' in text,
          'header declares PlainRoom')
    check('PlainRoom();' in text, 'deferred constructor declared')
    check('std::array<float, 3> sizeCatProbs() const override;' in text,
          'weight override declared const override')
    check('int minWidth() const override;' in text,
          'size override declared const override')
    check('class UniqueRoom' not in text, 'refused class is not emitted')
    check('UniqueRoom' not in text, 'skip report stays out of the header')

    cpp = paths[1].read_text(encoding='utf-8')
    check('PlainRoom::PlainRoom()' in cpp, 'deferred constructor defined')
    check('StandardRoom(StandardRoom::DeferSizeCat{})' in cpp,
          'deferred tag passed to the base')
    check('setSizeCat();' in cpp, 'size category rolled exactly once here')
    check('spd::Math::max(StandardRoom::minWidth(), 7)' in cpp,
          'size clamp emitted')
    check('return {0.0f, 3.0f, 1.0f};' in cpp, 'weights emitted as floats')
    check('SPD_REGISTER_CLASS(' in cpp, 'registration emitted')
    check(f'"{ROOM_PKG}.PlainRoom"' in cpp,
          'registration uses the binary name')

    skip = paths[2].read_text(encoding='utf-8')
    check('SKIP' in skip, 'skip report lists refusals')
    for name in ('UniqueRoom', 'NestedRoom', 'TableRoom', 'BadProbsRoom',
                 'UnportedTerrainRoom'):
        check(name in skip, f'skip report names {name}')

    # --check: fresh output passes, one changed byte fails.
    r = run_cli(java_root, *paths, '--check', '--quiet')
    check_eq(r.returncode, 0, f'--check passes on fresh output\n{r.stderr}')

    for victim in paths:
        original = victim.read_text(encoding='utf-8')
        victim.write_text(original + '// drift\n', encoding='utf-8')
        r = run_cli(java_root, *paths, '--check', '--quiet')
        check_eq(r.returncode, 1, f'--check detects drift in {victim.name}')
        check('out of date' in r.stderr,
              f'--check explains the drift in {victim.name}')
        victim.write_text(original, encoding='utf-8', newline='\n')

    # Determinism: different PYTHONHASHSEED, same bytes.
    paths2 = (out2 / 'gen.h', out2 / 'gen.cpp', out2 / 'gen.skip.txt')
    r = run_cli(java_root, *paths2, '--quiet', seed='12345')
    check_eq(r.returncode, 0, f'second CLI run succeeds\n{r.stderr}')
    for a, b in zip(paths, paths2):
        check_eq(a.read_bytes(), b.read_bytes(),
                 f'{a.name} is byte-identical across PYTHONHASHSEED')


def main() -> int:
    with tempfile.TemporaryDirectory(prefix='gen_rooms_test_') as td:
        tmp = Path(td)
        test_planning(tmp)
        test_matchers(tmp)
        test_cli(tmp)
    if failures:
        print(f'\ntest_gen_rooms: {failures} of {checks} checks FAILED')
        return 1
    print(f'test_gen_rooms: all {checks} checks passed')
    return 0


if __name__ == '__main__':
    sys.exit(main())
