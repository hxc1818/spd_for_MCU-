#!/usr/bin/env python3
"""Unit tests for tools/gen_items.py.

What is covered
    * Java parsing: package/class/parent, JVM binary names ('$' for nested
      classes), initializer blocks, constants and method spans.
    * Expression translation: the accepted arithmetic subset, Math.round,
      Java float literals, and the refusal of anything else.
    * Planning: a mechanical class is planned (field data, max/min,
      targetingPrompt) and a unique override is refused with a reason.
    * Determinism: the CLI output is byte-identical under different
      PYTHONHASHSEED values.
    * --check drift detection: fresh output passes, one changed byte fails.

The fixture is a small synthetic Java tree; the real shattered-pixel-dungeon
checkout is never needed. No external deps, plain checks, nonzero exit.
"""
from __future__ import annotations

import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLS = ROOT / 'tools'
GEN = TOOLS / 'gen_items.py'

sys.path.insert(0, str(TOOLS))
import gen_items  # noqa: E402  (needs tools/ on sys.path)

PKG = 'com.shatteredpixel.shatteredpixeldungeon'
PKG_PATH = PKG.replace('.', '/')
SUBTREE = f'core/src/main/java/{PKG_PATH}/items/weapon/melee'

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


BASE_CLASSES = {
    'Item': 'public abstract class Item { }',
    'EquipableItem': 'public abstract class EquipableItem extends Item { }',
    'KindOfWeapon': '''\
public abstract class KindOfWeapon extends EquipableItem {
	public int min() { return 0; }
	public int max() { return 0; }
	public abstract int min(int lvl);
	public abstract int max(int lvl);
}''',
    'Weapon': '''\
public abstract class Weapon extends KindOfWeapon {
	public int STRReq() { return 0; }
}''',
    'MeleeWeapon': '''\
public abstract class MeleeWeapon extends Weapon {
	public int tier = 0;
	public float ACC = 1f;
	public float DLY = 1f;
	public int RCH = 1;
	public float hitSoundPitch = 1f;
	public int max(int lvl) { return 5 * (tier + 1) + lvl * (tier + 1); }
	public String targetingPrompt() { return ""; }
	public String abilityInfo() { return ""; }
}''',
}

TEST_AXE = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee;

public class TestAxe extends MeleeWeapon {

	public static final int BASE = 4;

	{
		image = ItemSpriteSheet.TEST_AXE;
		hitSound = Assets.Sounds.HIT_SLASH;
		hitSoundPitch = 1.2f;

		tier = 3;
		ACC = 1.25f;
		bones = false;
	}

	@Override
	public int max(int lvl) {
		return 4*(tier+1) + lvl*(tier+1);
	}

	@Override
	public int min(int lvl) {
		return Math.round(2.5f*(tier+1)) + lvl;
	}

	@Override
	public String targetingPrompt() {
		return Messages.get(this, "prompt");
	}

	@Override
	public String abilityInfo() {
		return Messages.get(this, "ability_desc", tier);
	}
}
'''

TEST_UNIQUE = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee;

public class TestUnique extends MeleeWeapon {

	{
		tier = 2;
	}

	@Override
	public int damageRoll(Char owner) {
		return super.damageRoll(owner) * 2;
	}
}
'''

TEST_BUNDLE = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee;

public class TestBundle extends MeleeWeapon {

	{
		tier = 2;
	}

	@Override
	public void storeInBundle(Bundle bundle) {
		super.storeInBundle(bundle);
		bundle.putInt("tier", tier);
		bundle.putBoolean("levelKnown", levelKnown);
	}

	@Override
	public void restoreFromBundle(Bundle bundle) {
		super.restoreFromBundle(bundle);
		tier = bundle.getInt("tier");
		levelKnown = bundle.getBoolean("levelKnown");
	}
}
'''

OUTER = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee;

public class Outer {
	static class Inner {
		{
			tier = 1;
		}
	}
}
'''


def make_java_tree(tmp: Path) -> Path:
    base = tmp / SUBTREE
    base.mkdir(parents=True)
    pkg_line = f'package {PKG}.items.weapon.melee;\n\n'
    for name, text in BASE_CLASSES.items():
        (base / f'{name}.java').write_text(pkg_line + text, encoding='utf-8')
    (base / 'TestAxe.java').write_text(TEST_AXE, encoding='utf-8')
    (base / 'TestUnique.java').write_text(TEST_UNIQUE, encoding='utf-8')
    (base / 'TestBundle.java').write_text(TEST_BUNDLE, encoding='utf-8')
    (base / 'Outer.java').write_text(OUTER, encoding='utf-8')
    return tmp


def run_cli(java_root: Path, out_h: Path, out_cpp: Path, *extra: str,
            seed: str | None = None) -> subprocess.CompletedProcess:
    env = dict(os.environ)
    if seed is not None:
        env['PYTHONHASHSEED'] = seed
    return subprocess.run(
        [sys.executable, str(GEN), '--src', str(java_root),
         '--java-subtree', SUBTREE.replace('/', os.sep),
         '--out-h', str(out_h), '--out-cpp', str(out_cpp), *extra],
        capture_output=True, text=True, env=env, cwd=str(ROOT))


def test_parsing(tmp: Path) -> None:
    java_root = make_java_tree(tmp / 'parse')
    index = gen_items.scan_java_tree(java_root)
    axe = index.by_fqcn[f'{PKG}.items.weapon.melee.TestAxe']
    check_eq(axe.name, 'TestAxe', 'parsed class name')
    check_eq(axe.extends_tok, 'MeleeWeapon', 'parsed extends token')
    gen_items.resolve_supers(index, list(index.by_fqcn.values()))
    check_eq(axe.superclass.binary_name,
             f'{PKG}.items.weapon.melee.MeleeWeapon', 'resolved superclass')
    outer = index.by_fqcn[f'{PKG}.items.weapon.melee.Outer']
    check_eq(outer.nested[0].binary_name,
             f'{PKG}.items.weapon.melee.Outer$Inner',
             'nested binary name uses $')
    check_eq(outer.nested[0].fqcn,
             f'{PKG}.items.weapon.melee.Outer.Inner',
             'nested source name stays dotted')
    check_eq(axe.file.name, 'TestAxe.java', 'file recorded')


def test_expression_translation() -> None:
    check_eq(gen_items.translate_expr('4*(tier+1) + lvl*(tier+1)'),
             '4 * (tier + 1) + lvl * (tier + 1)', 'plain arithmetic')
    check_eq(gen_items.translate_expr(
        'Math.round(2.5f*(tier+1)) + lvl*Math.round(0.5f*(tier+1))'),
        'javaRound(2.5f * (tier + 1)) + lvl * javaRound(0.5f * (tier + 1))',
        'Math.round rewritten')
    check_eq(gen_items.cpp_number('1f'), '1.0f', 'Java 1f -> C++ 1.0f')
    check_eq(gen_items.cpp_number('1.40f'), '1.40f', 'float literal kept')
    for bad in ('augment.damageFactor(x)', 'Math.min(a, b)', 'this.tier',
                'foo(x)'):
        try:
            gen_items.translate_expr(bad)
        except gen_items.ExprError:
            check(True, f'refused {bad}')
        else:
            check(False, f'refused {bad}')


def test_planning(tmp: Path) -> None:
    java_root = make_java_tree(tmp / 'plan')
    index = gen_items.scan_java_tree(java_root)
    gen_items.resolve_supers(index, list(index.by_fqcn.values()))
    axe = index.by_fqcn[f'{PKG}.items.weapon.melee.TestAxe']
    plan = gen_items.plan_class(axe)
    check(plan.ok, f'TestAxe is mechanical ({plan.reason})')
    check_eq([a for a in plan.ctor_assigns],
             [('hitSoundPitch', '1.2f'), ('tier', '3'), ('ACC', '1.25f'),
              ('bones', 'false')], 'constructor field data in source order')
    check_eq([m.java.name for m in plan.methods], ['max', 'min',
                                                  'targetingPrompt'],
             'generated methods')
    check_eq([m.name for m in plan.todos], ['abilityInfo'],
             'inherited boilerplate is a TODO, not generated')
    check(any(a.startswith('image =') for a in plan.asset_notes),
          'image is an asset placeholder')
    check(plan.methods[0].using_parent, 'max(int) needs using MeleeWeapon::max')
    check_eq([c.name for c in plan.constants], ['BASE'], 'static constant')

    unique = index.by_fqcn[f'{PKG}.items.weapon.melee.TestUnique']
    up = gen_items.plan_class(unique)
    check(not up.ok, 'TestUnique is refused')
    check_eq(up.reason, 'unique override damageRoll()', 'refusal reason')

    bundle_cls = index.by_fqcn[f'{PKG}.items.weapon.melee.TestBundle']
    bp = gen_items.plan_class(bundle_cls)
    check(bp.ok, f'TestBundle is mechanical ({bp.reason})')
    kinds = [(m.java.name, m.kind) for m in bp.methods]
    check_eq(kinds, [('storeInBundle', 'store'),
                     ('restoreFromBundle', 'restore')],
             'mechanical Bundle overrides are generated')


def test_cli(tmp: Path) -> None:
    java_root = make_java_tree(tmp / 'cli')
    out1 = tmp / 'out1'
    out2 = tmp / 'out2'
    out1.mkdir()
    out2.mkdir()
    r = run_cli(java_root, out1 / 'gen.h', out1 / 'gen.cpp', seed='0')
    check_eq(r.returncode, 0, f'CLI generation succeeds\n{r.stderr}')
    check((out1 / 'gen.h').exists() and (out1 / 'gen.cpp').exists(),
          'CLI wrote both files')
    text = (out1 / 'gen.h').read_text(encoding='utf-8')
    check('class TestAxe : public MeleeWeapon {' in text,
          'header declares TestAxe')
    check('class TestUnique' not in text, 'unique class is not emitted')
    check('TestUnique' not in text, 'skip report stays out of the header')
    cpp = (out1 / 'gen.cpp').read_text(encoding='utf-8')
    check('SPD_REGISTER_CLASS(' in cpp, 'registration emitted')
    check(f'"{PKG}.items.weapon.melee.TestAxe"' in cpp,
          'registration uses the binary name')
    check('javaRound(' in cpp, 'Math.round helper emitted')
    check('#include <cmath>' in cpp, 'cmath included for the helper')
    check('void TestBundle::storeInBundle(spd::Bundle& bundle) const {' in cpp,
          'mechanical store override emitted const')
    check('\tbundle.putInt("tier", tier);' in cpp, 'store put emitted')
    check('\ttier = bundle.getInt("tier");' in cpp, 'restore get emitted')
    check('#include "compat/Bundle.h"' in cpp,
          'Bundle header included for the override')

    # --check: fresh output passes, one changed byte fails.
    r = run_cli(java_root, out1 / 'gen.h', out1 / 'gen.cpp', '--check',
                '--quiet')
    check_eq(r.returncode, 0, f'--check passes on fresh output\n{r.stderr}')
    mutated = (out1 / 'gen.h').read_text(encoding='utf-8') + '// drift\n'
    (out1 / 'gen.h').write_text(mutated, encoding='utf-8')
    r = run_cli(java_root, out1 / 'gen.h', out1 / 'gen.cpp', '--check',
                '--quiet')
    check_eq(r.returncode, 1, '--check detects drift')
    check('out of date' in r.stderr, '--check explains the drift')

    # Determinism: different PYTHONHASHSEED, same bytes.
    r = run_cli(java_root, out2 / 'gen.h', out2 / 'gen.cpp', '--quiet',
                seed='12345')
    check_eq(r.returncode, 0, f'second CLI run succeeds\n{r.stderr}')
    check_eq((out1 / 'gen.cpp').read_bytes(), (out2 / 'gen.cpp').read_bytes(),
             'cpp output is byte-identical across PYTHONHASHSEED')
    (out1 / 'gen.h').write_text(
        (out1 / 'gen.h').read_text(encoding='utf-8').replace('// drift\n', ''),
        encoding='utf-8', newline='\n')
    check_eq((out1 / 'gen.h').read_bytes(), (out2 / 'gen.h').read_bytes(),
             'header output is byte-identical across PYTHONHASHSEED')


def main() -> int:
    with tempfile.TemporaryDirectory(prefix='gen_items_test_') as td:
        tmp = Path(td)
        test_parsing(tmp)
        test_expression_translation()
        test_planning(tmp)
        test_cli(tmp)
    if failures:
        print(f'\ntest_gen_items: {failures} of {checks} checks FAILED')
        return 1
    print(f'test_gen_items: all {checks} checks passed')
    return 0


if __name__ == '__main__':
    sys.exit(main())
