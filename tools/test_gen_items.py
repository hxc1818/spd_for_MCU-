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

import argparse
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
	public MeleeWeapon() { }
	public MeleeWeapon(int tier) { }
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

TEST_CTOR = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee;

public class TestCtor extends MeleeWeapon {

	{
		tier = 2;
	}

	public TestCtor() {
		super( 3 );
	}
}
'''

TEST_NESTED = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee;

public class TestOuter extends MeleeWeapon {

	public static class Inner extends MeleeWeapon {

		{
			tier = 1;
		}
	}
}
'''

TEST_CLASS_LITERAL = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee;

public class TestClassLiteral extends MeleeWeapon {

	{
		plantClass = TestAxe.class;
	}
}
'''

TEST_BAD_NESTED = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee;

public class TestBadNested extends MeleeWeapon {

	static class Helper {
		void helper() { }
	}
}
'''

POTION_BASE = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.potions;

public class Potion extends com.shatteredpixel.shatteredpixeldungeon.items.Item {
	protected String color;
	protected float talentFactor = 1f;
	protected float talentChance = 1f;

	public void apply(com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero hero) { }
	public void shatter(int cell) { }
	public int value() { return 30 * quantity; }
	public int energyVal() { return 6 * quantity; }
	public boolean isKnown() { return false; }
}
'''


TEST_POTION = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.potions;

public class TestPotion extends Potion {

	{
		icon = ItemSpriteSheet.TEST_POTION;
		bones = true;
		talentFactor = 2f;
	}

	@Override
	public void apply(com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero hero) {
		hero.heal(1);
	}

	public static void heal(com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero hero) {
		hero.heal(1);
	}

	@Override
	public int value() {
		return isKnown() ? 50 * quantity : super.value();
	}
}
'''


HUNGER_CONSTANTS = '''\
package com.shatteredpixel.shatteredpixeldungeon.actors.buffs;

public class Hunger {
	public static final float HUNGRY = 300f;
	public static final float STARVING = 450f;
}
'''

FOOD_BASE = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.food;

public class Food extends com.shatteredpixel.shatteredpixeldungeon.items.Item {
	public static final float HUNGRY = 300f;
	public static final float STARVING = 450f;
	public float energy = HUNGRY;
}
'''

TEST_SNACK = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.food;

import com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger;

public class TestSnack extends Food {

	{
		energy = Hunger.HUNGRY/2f;
	}

	@Override
	public int value() {
		return 8 * quantity;
	}

	public static Food cook( int quantity ) {
		return null;
	}

	private int helper() {
		return 0;
	}
}
'''

BALLISTICA_CONSTANTS = '''\
package com.shatteredpixel.shatteredpixeldungeon.mechanics;

public class Ballistica {
	public static final int STOP_TARGET = 1;
	public static final int STOP_SOLID = 4;
	public static final int MAGIC_BOLT = 6;
}
'''

WAND_BASE = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.wands;

public class Wand extends com.shatteredpixel.shatteredpixeldungeon.items.Item {
	protected int collisionProperties =
			com.shatteredpixel.shatteredpixeldungeon.mechanics.Ballistica.MAGIC_BOLT;
}
'''

TEST_WAND = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.wands;

import com.shatteredpixel.shatteredpixeldungeon.mechanics.Ballistica;

public class TestWand extends Wand {

	{
		collisionProperties = Ballistica.STOP_TARGET | Ballistica.STOP_SOLID;
	}
}
'''

RING_BASE = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.rings;

public class Ring extends com.shatteredpixel.shatteredpixeldungeon.items.Item {
	protected Class<? extends RingBuff> buffClass;

	public class RingBuff {
	}
}
'''

# The missile family base lives in its real package: INHERITED_OVERRIDES keys
# on the Java binary name of the family base.
MISSILE_BASE = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles;

public class MissileWeapon extends com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Weapon {
	public int tier = 0;
	public float baseUses = 8f;
	public boolean sticky = true;
	public float hitSoundPitch = 1f;

	public int proc(com.shatteredpixel.shatteredpixeldungeon.actors.Char attacker,
	                com.shatteredpixel.shatteredpixeldungeon.actors.Char defender,
	                int damage) {
		return damage;
	}
}
'''

TEST_MISSILE = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles;

public class TestMissile extends MissileWeapon {

	{
		hitSoundPitch = 1.2f;
		baseUses = 12;
		sticky = false;
		tier = 2;
	}

	@Override
	public float pickupDelay() {
		return 0;
	}

	@Override
	public int max(int lvl) {
		return 4 * tier + tier * lvl;
	}

	@Override
	public int proc(com.shatteredpixel.shatteredpixeldungeon.actors.Char attacker,
	                com.shatteredpixel.shatteredpixeldungeon.actors.Char defender,
	                int damage) {
		return super.proc(attacker, defender, damage);
	}
}
'''

TEST_RING = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.rings;

public class TestRing extends Ring {

	{
		buffClass = TestBuff.class;
	}

	public class TestBuff extends RingBuff {
	}
}
'''

STONE_BASE = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.stones;

public abstract class Runestone
		extends com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Item {
	protected boolean anonymous = false;
	protected abstract void activate(int cell);
}
'''

INVENTORY_STONE_BASE = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.stones;

public abstract class InventoryStone extends Runestone {
	protected Class<?> preferredBag = null;

	protected boolean usableOnItem(
			com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Item item) {
		return true;
	}

	protected abstract void onItemSelected(
			com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Item item);
}
'''

TEST_STONE = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.stones;

public class TestStone extends Runestone {

	{
		image = ItemSpriteSheet.TEST_STONE;
	}

	@Override
	protected void activate(int cell) {
		// effect
	}
}
'''

TEST_BAG = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.stones;

public class TestBag {
}
'''

TEST_INVENTORY_STONE = '''\
package com.shatteredpixel.shatteredpixeldungeon.items.stones;

public class TestInventoryStone extends InventoryStone {

	{
		preferredBag = TestBag.class;
		unique = true;
	}

	@Override
	protected boolean usableOnItem(
			com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Item item) {
		return item != null;
	}

	@Override
	protected void onItemSelected(
			com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Item item) {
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
    (base / 'TestCtor.java').write_text(TEST_CTOR, encoding='utf-8')
    (base / 'TestOuter.java').write_text(TEST_NESTED, encoding='utf-8')
    (base / 'TestClassLiteral.java').write_text(TEST_CLASS_LITERAL,
                                               encoding='utf-8')
    (base / 'TestBadNested.java').write_text(TEST_BAD_NESTED, encoding='utf-8')
    potions = tmp / f'core/src/main/java/{PKG_PATH}/items/potions'
    potions.mkdir(parents=True)
    (potions / 'Potion.java').write_text(POTION_BASE, encoding='utf-8')
    (potions / 'TestPotion.java').write_text(TEST_POTION, encoding='utf-8')
    base = tmp / f'core/src/main/java/{PKG_PATH}'
    (base / 'actors/buffs').mkdir(parents=True)
    (base / 'actors/buffs/Hunger.java').write_text(HUNGER_CONSTANTS,
                                                 encoding='utf-8')
    (base / 'mechanics').mkdir(parents=True)
    (base / 'mechanics/Ballistica.java').write_text(BALLISTICA_CONSTANTS,
                                                   encoding='utf-8')
    food = base / 'items/food'
    food.mkdir(parents=True)
    (food / 'Food.java').write_text(FOOD_BASE, encoding='utf-8')
    (food / 'TestSnack.java').write_text(TEST_SNACK, encoding='utf-8')
    ring = base / 'items/rings'
    ring.mkdir(parents=True)
    (ring / 'Ring.java').write_text(RING_BASE, encoding='utf-8')
    (ring / 'TestRing.java').write_text(TEST_RING, encoding='utf-8')
    wand = base / 'items/wands'
    wand.mkdir(parents=True)
    (wand / 'Wand.java').write_text(WAND_BASE, encoding='utf-8')
    (wand / 'TestWand.java').write_text(TEST_WAND, encoding='utf-8')
    missiles = base / 'items/weapon/missiles'
    missiles.mkdir(parents=True)
    (missiles / 'MissileWeapon.java').write_text(MISSILE_BASE, encoding='utf-8')
    (missiles / 'TestMissile.java').write_text(TEST_MISSILE, encoding='utf-8')
    stone = base / 'items/stones'
    stone.mkdir(parents=True)
    (stone / 'Runestone.java').write_text(STONE_BASE, encoding='utf-8')
    (stone / 'InventoryStone.java').write_text(INVENTORY_STONE_BASE,
                                               encoding='utf-8')
    (stone / 'TestStone.java').write_text(TEST_STONE, encoding='utf-8')
    (stone / 'TestBag.java').write_text(TEST_BAG, encoding='utf-8')
    (stone / 'TestInventoryStone.java').write_text(TEST_INVENTORY_STONE,
                                                  encoding='utf-8')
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
    check_eq(gen_items.translate_expr(
        'isKnown() ? 30 * quantity : super.value()', 'Potion'),
        'isKnown() ? 30 * quantity() : Potion::value()',
        'ternary with a whitelisted call and a super call')
    check_eq(gen_items.translate_expr('1 | 4'), '1 | 4',
             'bitwise or is kept for constant bitmasks')
    check_eq(gen_items.translate_expr(
        'Ballistica.STOP_TARGET | Ballistica.STOP_SOLID'),
        'mechanics::Ballistica::STOP_TARGET | '
        'mechanics::Ballistica::STOP_SOLID',
        'qualified constants map to their C++ spelling')
    check_eq(gen_items.translate_expr('Hunger.HUNGRY/2f', strict_constants=True),
             'Food::HUNGRY / 2.0f',
             'strict constant mode accepts a known constant')
    try:
        gen_items.translate_expr('runtimeField/2f', strict_constants=True)
    except gen_items.ExprError:
        check(True, 'strict constant mode refuses a runtime identifier')
    else:
        check(False, 'strict constant mode refuses a runtime identifier')
    for bad in ('augment.damageFactor(x)', 'Math.min(a, b)', 'this.tier',
                'foo(x)', 'super.value()'):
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
             [('image_', 'sprites::ItemSpriteSheet::TEST_AXE'),
              ('hitSoundPitch', '1.2f'), ('tier', '3'), ('ACC', '1.25f'),
              ('bones', 'false')], 'constructor field data in source order')
    check_eq([m.java.name for m in plan.methods], ['max', 'min',
                                                  'targetingPrompt'],
             'generated methods')
    check_eq([m.name for m in plan.todos], ['abilityInfo'],
             'inherited boilerplate is a TODO, not generated')
    check(any(a.startswith('hitSound =') for a in plan.asset_notes),
          'hitSound is an asset placeholder')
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

    # ---- constructor support: super(<literal>) ----
    ctor = index.by_fqcn[f'{PKG}.items.weapon.melee.TestCtor']
    cp = gen_items.plan_class(ctor, index)
    check(cp.ok, f'TestCtor is mechanical ({cp.reason})')
    check_eq(cp.base_args, '3', 'constructor super() arguments are kept')
    check_eq(cp.ctor_assigns, [('tier', '2')], 'initializer data with a ctor')

    # ---- nested C++ types ----
    outer = index.by_fqcn[f'{PKG}.items.weapon.melee.TestOuter']
    op = gen_items.plan_class(outer, index)
    check(op.ok, f'TestOuter is mechanical ({op.reason})')
    check_eq([n.cls.name for n in op.nested], ['Inner'], 'nested class planned')

    bad = index.by_fqcn[f'{PKG}.items.weapon.melee.TestBadNested']
    bp2 = gen_items.plan_class(bad, index)
    check(not bp2.ok, 'a non-mechanical member type refuses the outer')
    check(bp2.reason.startswith('nested type Helper is not mechanical:'),
          f'member-type refusal names the nested type ({bp2.reason})')

    # ---- class literals split into binary name + message chain ----
    lit = index.by_fqcn[f'{PKG}.items.weapon.melee.TestClassLiteral']
    lp = gen_items.plan_class(lit, index)
    check(lp.ok, f'TestClassLiteral is mechanical ({lp.reason})')
    check_eq(lp.ctor_assigns,
             [('plantClassName', f'"{PKG}.items.weapon.melee.TestAxe"'),
              ('plantMessageClass', 'TestAxe::staticMessageClass()')],
             'class literal split into binary name + message chain')

    # ---- potion family: inherited effect seam + isKnown ternary ----------
    potion = index.by_fqcn[f'{PKG}.items.potions.TestPotion']
    pp = gen_items.plan_class(potion, index)
    check(pp.ok, f'TestPotion is mechanical ({pp.reason})')
    check_eq(pp.ctor_assigns,
             [('bones', 'true'), ('talentFactor', '2.0f')],
             'potion field data maps onto the base fields')
    check_eq([m.java.name for m in pp.methods], ['value'],
             'potion stat formula generated')
    check_eq(pp.methods[0].body,
             ['return isKnown() ? 50 * quantity() : Potion::value();'],
             'potion value() keeps the ternary and the parent call')
    check_eq([m.name for m in pp.todos], ['apply'],
             'the effect override is an inherited stub, not a refusal')
    check_eq([m.name for m in pp.static_skips], ['heal'],
             'a potion static helper is documented, not a refusal')

    # ---- food family: constant-table field, static/private helper skips ----
    snack = index.by_fqcn[f'{PKG}.items.food.TestSnack']
    sp = gen_items.plan_class(snack, index)
    check(sp.ok, f'TestSnack is mechanical ({sp.reason})')
    check_eq(sp.ctor_assigns, [('energy', 'Food::HUNGRY / 2.0f')],
             'a constant expression maps onto the C++ constant table')
    check_eq([m.java.name for m in sp.methods], ['value'],
             'food value formula generated')
    check_eq([m.name for m in sp.static_skips], ['cook'],
             'a static helper is documented, not a refusal')
    check_eq([m.name for m in sp.private_skips], ['helper'],
             'a private helper is documented, not a refusal')

    # ---- wand family: enum-valued (bitmask) field ------------------------
    wand = index.by_fqcn[f'{PKG}.items.wands.TestWand']
    wp = gen_items.plan_class(wand, index)
    check(wp.ok, f'TestWand is mechanical ({wp.reason})')
    check_eq(wp.ctor_assigns,
             [('collisionProperties_',
               'mechanics::Ballistica::STOP_TARGET | '
               'mechanics::Ballistica::STOP_SOLID')],
             'a bitmask of enum constants maps to scoped C++ constants')

    # ---- ring family: Class-valued field + nested buff class ------------
    ring = index.by_fqcn[f'{PKG}.items.rings.TestRing']
    rp = gen_items.plan_class(ring, index)
    check(rp.ok, f'TestRing is mechanical ({rp.reason})')
    check_eq(rp.ctor_assigns,
             [('buffClassName',
               f'"{PKG}.items.rings.TestRing$TestBuff"')],
             'a Class field becomes the JVM binary name')
    check_eq([n.cls.name for n in rp.nested], ['TestBuff'],
             'the empty nested buff is planned')

    # ---- missile family: protected base fields, literal method, proc ------
    missile = index.by_fqcn[f'{PKG}.items.weapon.missiles.TestMissile']
    mp = gen_items.plan_class(missile, index)
    check(mp.ok, f'TestMissile is mechanical ({mp.reason})')
    check_eq(mp.ctor_assigns,
             [('hitSoundPitch', '1.2f'), ('baseUses', '12'),
              ('sticky', 'false'), ('tier', '2')],
             'missile field data maps onto MissileWeapon fields')
    check_eq([m.java.name for m in mp.methods], ['pickupDelay', 'max'],
             'the literal method and the stat formula are generated')
    check_eq(mp.methods[0].body, ['return 0;'],
             'pickupDelay keeps the Java numeric literal')
    check_eq([m.name for m in mp.todos], ['proc'],
             'the missile proc override is an inherited stub, not a refusal')

    # ---- stones family: guarded overrides + Class-valued preferredBag ------
    stone = index.by_fqcn[f'{PKG}.items.stones.TestStone']
    stp = gen_items.plan_class(stone, index)
    check(stp.ok, f'TestStone is mechanical ({stp.reason})')
    check_eq([(m.java.name, m.kind) for m in stp.methods],
             [('activate', 'guard')], 'activate becomes a loud guard')
    check_eq(stp.methods[0].params, 'int32_t cell',
             'the guard keeps the C++ base signature')

    inv = index.by_fqcn[f'{PKG}.items.stones.TestInventoryStone']
    ip = gen_items.plan_class(inv, index)
    check(ip.ok, f'TestInventoryStone is mechanical ({ip.reason})')
    check_eq(ip.ctor_assigns,
             [('preferredBag',
               f'spd::findClass("{PKG}.items.stones.TestBag")'),
              ('unique', 'true')],
             'preferredBag becomes a registry lookup')
    check_eq([(m.java.name, m.kind, m.const) for m in ip.methods],
             [('usableOnItem', 'guard', True),
              ('onItemSelected', 'guard', False)],
             'the selector seams are guarded; usableOnItem is const')

    text_h, text_cpp = gen_items.render('probe', [stp, ip], 'gen.h')
    check('void activate(int32_t cell) override;' in text_h,
          'a guard is declared as an override')
    check('bool usableOnItem(Item& item) const override;' in text_h,
          'const comes before override in the guard declaration')
    check('using items::unportedMethod;' in text_cpp,
          'guard emission imports unportedMethod')
    check('preferredBag = spd::findClass(' in text_cpp,
          'preferredBag assignment is emitted')
    check('#include "compat/Bundle.h"' in text_cpp,
          'Bundle.h is included for findClass')


def test_family_selection(tmp: Path) -> None:
    java_root = make_java_tree(tmp / 'family')
    base = java_root / SUBTREE
    sub = base / 'sub'
    sub.mkdir()
    (sub / 'SubAxe.java').write_text(
        f'package {PKG}.items.weapon.melee.sub;\n\n'
        'public class SubAxe extends '
        f'{PKG}.items.weapon.melee.MeleeWeapon {{\n}}\n', encoding='utf-8')
    index = gen_items.scan_java_tree(java_root)

    recursive = {c.name for c in gen_items.subtree_classes(index, base)}
    one_package = {c.name for c in gen_items.subtree_classes(
        index, base, f'{PKG}.items.weapon.melee')}
    check('SubAxe' in recursive, 'recursive selection keeps subpackages')
    check('SubAxe' not in one_package,
          'package-only selection drops subpackages')
    check('TestAxe' in one_package,
          'package-only selection keeps the subtree package')

    check_eq(gen_items.subtree_package(java_root, base),
             f'{PKG}.items.weapon.melee', 'the subtree package is derived')
    check_eq(gen_items.subtree_package(java_root, tmp), None,
             'a subtree outside the Java main root has no package')


def test_families() -> None:
    expected = {'melee_weapons', 'armor', 'potions', 'scrolls', 'rings',
                'wands', 'food', 'plants', 'missiles', 'exotic_potions',
                'exotic_scrolls', 'stones'}
    check_eq(set(gen_items.FAMILIES), expected, 'the family table entries')
    for fam in gen_items.FAMILIES.values():
        check(fam.java_subtree.startswith(gen_items.JAVA_MAIN + '/'),
              f'{fam.name}: subtree is under the Java main root')
        check(fam.out_h.parent == fam.out_cpp.parent,
              f'{fam.name}: header and source share a directory')
        check(fam.out_h.name.endswith('.generated.h'),
              f'{fam.name}: header is a generated file')
        check(fam.out_cpp.name.endswith('.generated.cpp'),
              f'{fam.name}: source is a generated file')
        check((ROOT / 'src') in fam.out_h.parents,
              f'{fam.name}: output lives under src/')

    # --family resolves to the table; the legacy invocation keeps its defaults.
    args = argparse.Namespace(family='missiles', all=False, java_subtree=None,
                             out_h=None, out_cpp=None)
    jobs = gen_items.resolve_jobs(args, None)
    check_eq(jobs[0], gen_items.FAMILIES['missiles'],
             '--family selects the table entry')
    args = argparse.Namespace(family=None, all=False, java_subtree=None,
                             out_h=None, out_cpp=None)
    jobs = gen_items.resolve_jobs(args, None)
    check_eq(jobs[0].java_subtree, gen_items.DEFAULT_SUBTREE,
             'the legacy invocation defaults to the melee weapons')
    check(not jobs[0].package_only, 'the legacy invocation stays recursive')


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

    # ---- new emission features ----
    check('class TestOuter : public MeleeWeapon {' in text,
          'nested outer class declared')
    check('\tclass Inner : public MeleeWeapon {' in text,
          'nested class declared inside the outer')
    check('TestOuter::Inner::Inner()' in cpp,
          'nested constructor defined with the outer scope')
    check(f'"{PKG}.items.weapon.melee.TestOuter$Inner"' in cpp,
          'nested registration uses the $ binary name')
    check('\tTestOuter::Inner);' in cpp,
          'nested registration names Outer::Inner')
    check('TestCtor::TestCtor() : MeleeWeapon(3) {' in cpp,
          'super(literal) becomes a base initializer')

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


def test_report(tmp: Path) -> None:
    java_root = make_java_tree(tmp / 'report')
    out = tmp / 'report-out'
    out.mkdir()
    h, cpp = out / 'gen.h', out / 'gen.cpp'
    report = tmp / 'report.txt'
    report2 = tmp / 'report2.txt'

    r = run_cli(java_root, h, cpp, '--report', '--report-path', str(report),
                '--quiet', seed='0')
    check_eq(r.returncode, 0, f'--report generation succeeds\n{r.stderr}')
    text = report.read_text(encoding='utf-8')
    check('summary\titems\tclasses=' in text, 'report has the items summary')
    check('reason\titems\t' in text, 'report groups skip reasons')
    check(f'class\titems\t{PKG}.items.weapon.melee.TestAxe\tgenerated\t' in text,
          'report records a generated class')
    check(f'class\titems\t{PKG}.items.weapon.melee.TestUnique\tskip\t'
          'unique override damageRoll()' in text,
          'report records the refusal reason')

    # Determinism: different PYTHONHASHSEED, same report bytes.
    r = run_cli(java_root, h, cpp, '--report', '--report-path', str(report2),
                '--quiet', seed='987654')
    check_eq(r.returncode, 0, f'second --report run succeeds\n{r.stderr}')
    check_eq(report.read_bytes(), report2.read_bytes(),
             'report is byte-identical across PYTHONHASHSEED')

    # --check covers the report.
    r = run_cli(java_root, h, cpp, '--report', '--report-path', str(report),
                '--check', '--quiet')
    check_eq(r.returncode, 0, f'--check passes on a fresh report\n{r.stderr}')
    report.write_text(text + 'drift\n', encoding='utf-8', newline='\n')
    r = run_cli(java_root, h, cpp, '--report', '--report-path', str(report),
                '--check', '--quiet')
    check_eq(r.returncode, 1, '--check detects report drift')
    check('out of date' in r.stderr, '--check explains report drift')


def main() -> int:
    with tempfile.TemporaryDirectory(prefix='gen_items_test_') as td:
        tmp = Path(td)
        test_parsing(tmp)
        test_expression_translation()
        test_planning(tmp)
        test_family_selection(tmp)
        test_families()
        test_cli(tmp)
        test_report(tmp)
    if failures:
        print(f'\ntest_gen_items: {failures} of {checks} checks FAILED')
        return 1
    print(f'test_gen_items: all {checks} checks passed')
    return 0


if __name__ == '__main__':
    sys.exit(main())
