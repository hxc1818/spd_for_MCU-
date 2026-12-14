#!/usr/bin/env python3
"""Generate the mechanical part of C++ standard room classes from Java.

Why this exists
    docs/PORTING.md splits the room family into a hand-ported core and a
    generated tail: pilot by hand, extract the pattern, then convert. This is
    the converter for rooms. It reads the read-only Java tree and writes C++
    for the members that are mechanical (size overrides, size-category
    weights, isExit/isEntrance flags and simple Painter-only paint bodies),
    and REFUSES (with a printed reason and a committed skip report) every
    class or member it cannot translate exactly -- generated code must never
    invent semantics.

What it generates, per class
    * the class declaration in its Java package namespace and the include of
      its (ported or generated) base class header;
    * size overrides:  Math.max(super.minWidth(), 7)  ->
      spd::Math::max(StandardRoom::minWidth(), 7), and the same for
      Math.min;
    * sizeCatProbs() from a `new float[]{...}` literal;
    * isExit()/isEntrance() from a plain `return true/false;`;
    * paint(Level) composed only of Painter.fill / Painter.fillEllipse and
      the door-loop statements the Java rooms share: `door.set(REGULAR)`,
      `Painter.set(level, door, Terrain.X)`,
      `Painter.drawInside(level, this, door, N, Terrain.X)` and the
      width()/height() drawInside branch;
    * the class identity seam javaClassName() (the JVM BINARY name) and
      SPD_REGISTER_CLASS, so the Bundle registry can construct the room.

    A class that overrides sizeCatProbs() gets a constructor that calls
    setSizeCat() through StandardRoom's deferred-init tag: Java's instance
    initialiser dispatches virtually, a C++ base constructor cannot, and
    re-rolling in the derived constructor without the tag would consume an
    EXTRA random draw. The tag keeps exactly one draw with the right table.

What it does NOT generate
    Anything unique: methods with real control flow beyond the door-loop
    shape, fields (the static room/chance tables included), initializer
    blocks, nested types, merge/resize overrides, Placement or mob spawning.
    Such a class is skipped WHOLE -- never half-emitted -- and named in the
    skip report with the first reason found.

Determinism
    Sorted class order (inheritance depth, then JVM binary name), source order
    preserved inside a class, fixed formatting, no timestamps, no absolute
    paths in the output. Running twice is a no-op and PYTHONHASHSEED does not
    change a byte. `--check` regenerates in memory and diffs against the
    committed files (header, implementation AND skip report).

Usage
    python tools/gen_rooms.py [--src JAVA_TREE] [--java-subtree RELPATH]
                              [--out-h PATH] [--out-cpp PATH]
                              [--skip-out PATH] [--check] [--quiet]

    JAVA_TREE defaults to ../shattered-pixel-dungeon, the sibling checkout the
    repo documents (tools/README.md). The Java tree is read only.
"""
from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

# The shared Java model and expression helpers of the items converter. The
# parser is generic (it indexes packages, classes, fields, init blocks and
# methods); only gen_items' planning half is item-specific, and none of it is
# used here.
import gen_items as gj

ROOT = gj.ROOT
DEFAULT_JAVA = ROOT.parent / 'shattered-pixel-dungeon'
JAVA_MAIN = gj.JAVA_MAIN
GAME_PACKAGE = gj.GAME_PACKAGE

STANDARD_DIR = (ROOT / 'src/game/com/shatteredpixel/shatteredpixeldungeon/'
                       'levels/rooms/standard')
DEFAULT_SUBTREE = (JAVA_MAIN + '/' + GAME_PACKAGE.replace('.', '/') +
                   '/levels/rooms/standard')
DEFAULT_OUT_H = STANDARD_DIR / 'generated_standard_rooms.generated.h'
DEFAULT_OUT_CPP = STANDARD_DIR / 'generated_standard_rooms.generated.cpp'
DEFAULT_SKIP = STANDARD_DIR / 'generated_standard_rooms.generated.skip.txt'

TERRAIN_HEADER = (ROOT / 'src/game/com/shatteredpixel/shatteredpixeldungeon/'
                          'levels/Terrain.h')

# ---------------------------------------------------------------------------
# Small text helpers
# ---------------------------------------------------------------------------


def normalize(text: str) -> str:
    """Collapse all whitespace runs, including Java's tabs/newlines."""
    return re.sub(r'\s+', ' ', text).strip()


def float_literal(text: str) -> str:
    """Java numeric literal -> C++ float literal (`0` -> `0.0f`)."""
    text = text.strip()
    if text[-1] in 'fF':
        base = text[:-1]
        return base + ('.0f' if '.' not in base else 'f')
    if text[-1] in 'dD':
        base = text[:-1]
        return base + ('.0f' if '.' not in base else 'f')
    return text + ('.0f' if '.' not in text else 'f')


def comment_block(text: str, indent: str = '', width: int = 78) -> list[str]:
    return gj.comment_block(text, indent, width)


# ---------------------------------------------------------------------------
# Java statement splitting (blocks are one statement, `else` stays attached)
# ---------------------------------------------------------------------------


def split_statements(text: str) -> list[str]:
    """Top-level Java statements of a method body.

    A simple statement ends at its `;`; a `for`/`if` block ends at its
    matching `}` (an `if`'s `else { ... }` is kept with it). Anything left
    without a terminator is returned as-is, so the caller can refuse it.
    """
    out: list[str] = []
    i, n = 0, len(text)
    while i < n:
        while i < n and text[i].isspace():
            i += 1
        if i >= n:
            break
        start = i
        depth = 0
        while i < n:
            c = text[i]
            if c in '([{':
                depth += 1
            elif c in ')]}':
                depth -= 1
                if c == '}' and depth == 0:
                    i += 1
                    j = i
                    while j < n and text[j].isspace():
                        j += 1
                    if text.startswith('else', j):
                        i = j + 4
                        while i < n and text[i].isspace():
                            i += 1
                        if i < n and text[i] == '{':
                            d = 0
                            while i < n:
                                ch = text[i]
                                if ch == '{':
                                    d += 1
                                elif ch == '}':
                                    d -= 1
                                    if d == 0:
                                        i += 1
                                        break
                                i += 1
                    out.append(text[start:i].strip())
                    break
            elif c == ';' and depth == 0:
                i += 1
                out.append(text[start:i].strip())
                break
            i += 1
        else:
            rest = text[start:].strip()
            if rest:
                out.append(rest)
    return out


# ---------------------------------------------------------------------------
# Ported-symbol knowledge (refuse names the C++ tree does not have yet)
# ---------------------------------------------------------------------------


def ported_class_names() -> set[str]:
    """Java FQCNs that already have a C++ header in src/game.

    The port keeps the Java package path, so `game/a/b/C.h` is Java class
    a.b.C. Generated headers (`...generated...h`) land in this set too and are
    harmless: a generated class is selected through its plan, not through a
    per-class header.
    """
    names: set[str] = set()
    src = ROOT / 'src'
    if not src.exists():
        return names
    for path in sorted(src.rglob('*.h')):
        rel = path.relative_to(src).as_posix()
        if not rel.startswith('game/') or not rel.endswith('.h'):
            continue
        names.add(rel[len('game/'):-len('.h')].replace('/', '.'))
    return names


def ported_terrain_names() -> set[str]:
    """Terrain constants the C++ Terrain actually declares."""
    if not TERRAIN_HEADER.exists():
        return set()
    text = TERRAIN_HEADER.read_text(encoding='utf-8')
    return set(re.findall(
        r'static\s+constexpr\s+int32_t\s+([A-Z][A-Z0-9_]*)\s*=', text))


# ---------------------------------------------------------------------------
# Planning: what is mechanical, what is skipped
# ---------------------------------------------------------------------------


@dataclass
class MethodPlan:
    java: gj.Method
    kind: str           # size | probs | flag | paint
    ret: str
    params: str
    body: list[str]
    const: bool = False
    needs_ctor: bool = False


@dataclass
class RoomPlan:
    cls: gj.JClass
    reason: str = ''
    methods: list[MethodPlan] = field(default_factory=list)
    refusals: list[str] = field(default_factory=list)

    @property
    def ok(self) -> bool:
        return not self.reason


SIZE_METHODS = ('minWidth', 'maxWidth', 'minHeight', 'maxHeight')
FLAG_METHODS = ('isExit', 'isEntrance')

CLAMP_EXPR_RE = re.compile(
    r'Math\s*\.\s*(max|min)\s*\(\s*(.*?)\s*,\s*(.*?)\s*\)\s*$', re.S)

PROBS_RE = re.compile(
    r'new\s+float\s*\[\s*\]\s*\{\s*([^}]*?)\s*\}\s*$', re.S)

FILL_RE = re.compile(
    r'Painter\s*\.\s*(fill|fillEllipse)\s*\(\s*level\s*,\s*this\s*,\s*'
    r'(?:(\d+)\s*,\s*)?Terrain\s*\.\s*([A-Z][A-Z0-9_]*)\s*\)\s*;$', re.S)

FOR_DOOR_RE = re.compile(
    r'for\s*\(\s*Door\s+door\s*:\s*connected\s*\.\s*values\s*\(\s*\)\s*\)'
    r'\s*\{(.*)\}\s*$', re.S)

DOOR_SET_RE = re.compile(r'door\s*\.\s*set\s*\(\s*Door\s*\.\s*Type\s*\.\s*'
                         r'REGULAR\s*\)\s*;$')

# Painter.set(level, door, Terrain.X) inside the door loop: the Point overload
# with the Door (a Point) as the location. Exact, same argument order.
DOOR_SET_TERRAIN_RE = re.compile(
    r'Painter\s*\.\s*set\s*\(\s*level\s*,\s*door\s*,\s*Terrain\s*\.\s*'
    r'([A-Z][A-Z0-9_]*)\s*\)\s*;$')

# Painter.drawInside(level, this, door, N, Terrain.X) inside the door loop,
# with a literal inset N (the shared branch shape uses width()/2, height()/2).
DOOR_DRAW_INSIDE_RE = re.compile(
    r'Painter\s*\.\s*drawInside\s*\(\s*level\s*,\s*this\s*,\s*door\s*,\s*'
    r'(\d+)\s*,\s*Terrain\s*\.\s*([A-Z][A-Z0-9_]*)\s*\)\s*;$')

IF_ELSE_RE = re.compile(r'if\s*\((.*?)\)\s*\{(.*?)\}\s*else\s*\{(.*?)\}\s*$',
                        re.S)

DRAW_INSIDE_RE = re.compile(
    r'Painter\s*\.\s*drawInside\s*\(\s*level\s*,\s*this\s*,\s*door\s*,\s*'
    r'(width|height)\s*\(\s*\)\s*/\s*2\s*,\s*Terrain\s*\.\s*'
    r'([A-Z][A-Z0-9_]*)\s*\)\s*;$', re.S)

DOOR_BRANCH_COND = 'door.x == left || door.x == right'


def plan_statement(stmt: str, terrain: set[str],
                   refusals: list[str]) -> tuple[str, tuple] | None:
    """Classify one paint() statement, or record a refusal and return None."""
    text = normalize(stmt)

    m = FILL_RE.match(text)
    if m:
        fn, margin, name = m.group(1), m.group(2), m.group(3)
        if name not in terrain:
            refusals.append(f'paint() uses unported Terrain.{name}')
            return None
        return ('fill', (fn, None if margin is None else int(margin), name))

    m = FOR_DOOR_RE.match(text)
    if m:
        inner = split_statements(m.group(1))
        if not inner:
            refusals.append('paint() has an empty door loop')
            return None
        has_set = False
        ops: list[tuple] = []
        for st in inner:
            n = normalize(st)
            if DOOR_SET_RE.match(n):
                has_set = True
                ops.append(('set_regular',))
                continue
            sm = DOOR_SET_TERRAIN_RE.match(n)
            if sm:
                name = sm.group(1)
                if name not in terrain:
                    refusals.append(f'paint() uses unported Terrain.{name}')
                    return None
                ops.append(('set_terrain', name))
                continue
            dm = DOOR_DRAW_INSIDE_RE.match(n)
            if dm:
                inset, name = dm.group(1), dm.group(2)
                if name not in terrain:
                    refusals.append(f'paint() uses unported Terrain.{name}')
                    return None
                ops.append(('draw_inside', inset, name))
                continue
            im = IF_ELSE_RE.match(n)
            if im:
                cond = normalize(im.group(1))
                then = normalize(im.group(2))
                other = normalize(im.group(3))
                if cond != DOOR_BRANCH_COND:
                    refusals.append(f'paint() door branch condition '
                                    f'`{cond}` is not the shared one')
                    return None
                t = DRAW_INSIDE_RE.match(then)
                e = DRAW_INSIDE_RE.match(other)
                if not t or not e or t.group(1) != 'width' or \
                        e.group(1) != 'height' or t.group(2) != e.group(2):
                    refusals.append('paint() door branch is not the '
                                    'width()/height() drawInside shape')
                    return None
                if t.group(2) not in terrain:
                    refusals.append(
                        f'paint() uses unported Terrain.{t.group(2)}')
                    return None
                ops.append(('draw_inside_branch', t.group(2)))
                continue
            refusals.append(f'paint() door loop statement not supported: '
                            f'{n[:60]}')
            return None
        if not has_set:
            refusals.append('paint() door loop does not set REGULAR')
            return None
        return ('doors', tuple(ops))

    refusals.append(f'paint() statement not supported: {text[:70]}')
    return None


def plan_paint(plan: RoomPlan, m: gj.Method, terrain: set[str]) -> None:
    cls = plan.cls
    if normalize(m.params) != 'Level level':
        plan.reason = 'paint() has a non-Level parameter'
        return
    stmts = split_statements(m.body or '')
    if not stmts:
        plan.reason = 'paint() is empty'
        return
    planned: list[tuple[str, tuple]] = []
    for stmt in stmts:
        got = plan_statement(stmt, terrain, plan.refusals)
        if got is None:
            plan.reason = plan.refusals[-1]
            return
        planned.append(got)

    body: list[str] = []
    for kind, data in planned:
        if kind == 'fill':
            fn, margin, name = data
            args = f'level, *this, {margin}, Terrain::{name}' if margin \
                is not None else f'level, *this, Terrain::{name}'
            body.append(f'Painter::{fn}({args});')
        else:
            body.extend(emit_door_loop(cls.name, data))
    plan.methods.append(MethodPlan(
        java=m, kind='paint', ret='void', params='Level& level', body=body))


def emit_door_loop(cls_name: str, ops: tuple) -> list[str]:
    lines = ['for (const auto& entry : connected.entries()) {',
             '\tif (entry.value == nullptr) {',
             '\t\tspd::throwJavaException(',
             '\t\t\t"NullPointerException",',
             f'\t\t\t"{cls_name}::paint(): connected room has no Door yet");',
             '\t}']
    for op in ops:
        if op[0] == 'set_regular':
            lines.append('\tentry.value->set(Door::Type::REGULAR);')
        elif op[0] == 'set_terrain':
            lines.append(f'\tPainter::set(level, *entry.value, '
                         f'Terrain::{op[1]});')
        elif op[0] == 'draw_inside':
            lines.append(f'\tPainter::drawInside(level, *this, *entry.value, '
                         f'{op[1]}, Terrain::{op[2]});')
        else:
            branch = op[1]
            lines += [
                '\tif (entry.value->x == left || entry.value->x == right) {',
                '\t\tPainter::drawInside(level, *this, *entry.value, '
                'width() / 2,',
                f'\t\t                    Terrain::{branch});',
                '\t} else {',
                '\t\tPainter::drawInside(level, *this, *entry.value, '
                'height() / 2,',
                f'\t\t                    Terrain::{branch});',
                '\t}',
            ]
    lines.append('}')
    return lines


def plan_method(plan: RoomPlan, m: gj.Method, terrain: set[str]) -> None:
    name = m.name
    body = (m.body or '').strip()

    if name in SIZE_METHODS:
        match = re.fullmatch(r'return\s+(.*?)\s*;', body, re.S)
        if not match:
            plan.reason = f'{name}() body is not a single return'
            return
        expr = normalize(match.group(1))
        mm = CLAMP_EXPR_RE.match(expr)
        if not mm:
            plan.reason = f'{name}() is not Math.max/Math.min(...)'
            return
        fn = mm.group(1)
        a, b = normalize(mm.group(2)), normalize(mm.group(3))
        super_tok = f'super.{name}()'
        if a == super_tok:
            other = b
        elif b == super_tok:
            other = a
        else:
            plan.reason = f'{name}() does not clamp super.{name}()'
            return
        try:
            cpp = gj.translate_expr(other)
        except gj.ExprError as exc:
            plan.reason = f'{name}() formula not translated: {exc}'
            return
        parent = gj.cpp_ref(plan.cls.superclass, plan.cls)
        plan.methods.append(MethodPlan(
            java=m, kind='size', ret='int', params='',
            body=[f'return spd::Math::{fn}({parent}::{name}(), {cpp});'],
            const=True))

    elif name == 'sizeCatProbs':
        match = re.fullmatch(r'return\s+(.*?)\s*;', body, re.S)
        if not match:
            plan.reason = 'sizeCatProbs() body is not a single return'
            return
        pm = PROBS_RE.match(normalize(match.group(1)))
        if not pm:
            plan.reason = 'sizeCatProbs() is not a float[] literal'
            return
        entries = gj.split_top_level(pm.group(1))
        if len(entries) != 3:
            plan.reason = (f'sizeCatProbs() has {len(entries)} entries; the '
                           f'ported StandardRoom expects 3')
            return
        try:
            values = [float_literal(e) for e in entries]
        except IndexError:
            plan.reason = 'sizeCatProbs() has an empty entry'
            return
        plan.methods.append(MethodPlan(
            java=m, kind='probs', ret='std::array<float, 3>', params='',
            body=['return {' + ', '.join(values) + '};'], const=True,
            needs_ctor=True))

    elif name in FLAG_METHODS:
        match = re.fullmatch(r'return\s+(true|false)\s*;', body)
        if not match:
            plan.reason = f'{name}() is not a plain boolean return'
            return
        plan.methods.append(MethodPlan(
            java=m, kind='flag', ret='bool', params='',
            body=[f'return {match.group(1)};'], const=True))

    elif name == 'paint':
        plan_paint(plan, m, terrain)

    else:
        plan.reason = f'unique override {name}()'


def plan_class(cls: gj.JClass, terrain: set[str]) -> RoomPlan:
    plan = RoomPlan(cls)
    if cls.kind != 'class':
        plan.reason = f'not a class ({cls.kind})'
        return plan
    if cls.abstract:
        plan.reason = 'abstract base class'
        return plan
    if cls.local:
        plan.reason = 'local class'
        return plan
    if cls.nested:
        plan.reason = ('has nested type(s): ' +
                       ', '.join(n.name for n in cls.nested))
        return plan
    if cls.superclass is None:
        plan.reason = (f'superclass {cls.extends_tok or "Object"} is not in '
                       f'the scanned Java tree')
        return plan

    for member in cls.members:
        if isinstance(member, gj.Field):
            if 'static' in member.mods:
                plan.reason = f'static field {member.name} (a room table)'
            else:
                plan.reason = f'field {member.name}'
            return plan
        if isinstance(member, gj.InitBlock):
            plan.reason = 'initializer block'
            return plan
        if isinstance(member, gj.Method):
            if member.is_ctor:
                plan.reason = 'explicit constructor'
                return plan
            plan_method(plan, member, terrain)
            if not plan.ok:
                return plan
        else:
            plan.reason = 'unsupported member'
            return plan
    if not plan.methods:
        plan.reason = 'no convertible members'
    return plan


def inheritance_depth(cls: gj.JClass) -> int:
    depth = 0
    walk = cls.superclass
    while walk is not None:
        depth += 1
        walk = walk.superclass
    return depth


def select_plans(plans: dict[str, RoomPlan], ported: set[str]) -> set[str]:
    """Classes whose whole surface is mechanical AND whose base is ported."""
    selected: set[str] = set()
    changed = True
    while changed:
        changed = False
        for name in sorted(plans):
            if name in selected or name in ported:
                continue
            plan = plans[name]
            if not plan.ok:
                continue
            parent = plan.cls.superclass
            if parent is not None and (parent.binary_name in ported or
                                       parent.binary_name in selected):
                selected.add(name)
                changed = True
    return selected


# ---------------------------------------------------------------------------
# Emission
# ---------------------------------------------------------------------------

GENERATED_PARAGRAPHS = (
    'WHAT IS GENERATED: the class declaration, size overrides (min/max '
    'width and height clamping super), sizeCatProbs(), isExit()/isEntrance() '
    'flags, Painter-only paint() bodies and SPD_REGISTER_CLASS. The deferred '
    'size-category constructor keeps the single RNG draw Java gets from its '
    'virtual instance initialiser.',
    'WHAT IS NOT GENERATED: anything unique -- methods with real control '
    'flow beyond the shared door-loop shape, fields (the static room/chance '
    'tables included), initializer blocks, nested types, merge/resize '
    'overrides, placement or mob spawning. Such a class is skipped WHOLE '
    'and listed in the skip report; it is never half-emitted.',
    'This file is converter output: regenerate it with tools/gen_rooms.py '
    'and the same options that produced it. `--check` regenerates in memory '
    'and fails on any drift.',
)


def generated_banner(subtree: str) -> str:
    lines = ['// GENERATED by tools/gen_rooms.py -- DO NOT EDIT BY HAND.', '//']
    lines.extend(comment_block(
        'The mechanical part of the Java standard room classes under', ''))
    lines.extend(comment_block('  ' + subtree, ''))
    for para in GENERATED_PARAGRAPHS:
        lines.append('//')
        lines.extend(comment_block(para, ''))
    return '\n'.join(lines) + '\n'


def namespace_parts(pkg: str) -> list[str]:
    return ['spd', 'game'] + [p for p in pkg.split('.') if p]


def var_suffix(cls: gj.JClass) -> str:
    return cls.binary_name.rsplit('.', 1)[-1].replace('$', '_')


def class_comment(plan: RoomPlan, indent: str = '') -> list[str]:
    cls = plan.cls
    parent = cls.superclass
    out = [f'{indent}// ' + '-' * 75]
    out.extend(comment_block(f'{cls.name} -- Java {cls.fqcn}', indent))
    out.extend(comment_block(
        f'  extends {cls.extends_tok or "Object"} ({cls.file.name}:'
        f'{cls.line})', indent))
    out.append(f'{indent}//')
    kinds = [m.java.name for m in plan.methods]
    out.extend(comment_block('GENERATED: ' + ', '.join(kinds) + '()', indent))
    if parent is not None:
        out.extend(comment_block(
            f'NOT GENERATED -- inherited from {gj.cpp_ref(parent, cls)} '
            f'(which documents its own stubs).', indent))
    out.append(f'{indent}//')
    return out


def emit_class_header(plan: RoomPlan, lines: list[str]) -> None:
    cls = plan.cls
    parent = gj.cpp_ref(cls.superclass, cls)
    lines.extend(class_comment(plan))
    lines.append(f'class {cls.name} : public {parent} {{')
    lines.append('public:')
    if any(m.needs_ctor for m in plan.methods):
        lines.append('\t// Java\'s instance initialiser `{ setSizeCat(); }` '
                     'dispatches')
        lines.append('\t// sizeCatProbs() VIRTUALLY. A C++ base constructor '
                     'cannot, so the')
        lines.append('\t// deferred tag makes the one draw happen here, with '
                     'the override')
        lines.append('\t// below -- same draw count as Java, no extra RNG.')
        lines.append(f'\t{cls.name}();')
        lines.append('')
    for m in plan.methods:
        java = m.java
        lines.append(f'\t// Java {cls.file.name} (:{java.line}-{java.end_line}).')
        qual = ('const ' if m.const else '') + 'override'
        lines.append(f'\t{m.ret} {java.name}({m.params}) {qual};')
        lines.append('')
    lines.append('\t// Registry identity (the JVM binary name).')
    lines.append('\tconst char* javaClassName() const override;')
    lines.append('};')
    lines.append('')


def emit_class_cpp(plan: RoomPlan, lines: list[str]) -> None:
    cls = plan.cls
    name = cls.name
    sub = cls.file.name
    lines.append('// ' + '-' * 75)
    lines.append(f'// {cls.binary_name}')
    lines.append('// ' + '-' * 75)
    lines.append('')

    if any(m.needs_ctor for m in plan.methods):
        parent = gj.cpp_ref(cls.superclass, cls)
        lines.append('// StandardRoom\'s instance initialiser (:54) dispatches')
        lines.append('// sizeCatProbs() virtually in Java. The deferred tag '
                     '(StandardRoom.h)')
        lines.append('// keeps the draw count at one with the override below.')
        lines.append(f'{name}::{name}()')
        lines.append(f'\t: {parent}({parent}::DeferSizeCat{{}}) {{')
        lines.append('\tsetSizeCat();')
        lines.append('}')
        lines.append('')

    for m in plan.methods:
        java = m.java
        lines.append(f'// Java {sub} (:{java.line}-{java.end_line}).')
        const = ' const' if m.const else ''
        lines.append(f'{m.ret} {name}::{java.name}({m.params}){const} {{')
        for body_line in m.body:
            lines.append('\t' + body_line)
        lines.append('}')
        lines.append('')

    lines.append('const char* ' + name + '::javaClassName() const {')
    lines.append(f'\treturn k{var_suffix(cls)}Name;')
    lines.append('}')
    lines.append('')


def render(subtree_display: str, plans: list[RoomPlan],
           header_include: str,
           skipped: list[tuple[str, str]]) -> tuple[str, str, str]:
    if not plans:
        raise SystemExit('error: no class selected')
    packages = {p.cls.pkg for p in plans}
    if len(packages) != 1:
        raise SystemExit('error: all selected classes must share one Java '
                         f'package (got {sorted(packages)})')
    pkg = plans[0].cls.pkg

    methods = [m for p in plans for m in p.methods]

    # ---- header ----
    h: list[str] = [generated_banner(subtree_display)]
    h.append('#pragma once')
    h.append('')
    if any(m.kind == 'probs' for m in methods):
        h.append('#include <array>')
        h.append('')
    includes = set()
    selected_names = {p.cls.binary_name for p in plans}
    for plan in plans:
        parent = plan.cls.superclass
        if parent is not None and parent.binary_name not in selected_names:
            includes.add(include_path(parent))
    for inc in sorted(includes):
        h.append(f'#include "{inc}"')
    h.append('')
    for part in namespace_parts(pkg):
        h.append(f'namespace {part} {{')
    h.append('')
    for plan in plans:
        emit_class_header(plan, h)
    for part in reversed(namespace_parts(pkg)):
        h.append(f'}}  // namespace {part}')
    h.append('')

    # ---- implementation ----
    c: list[str] = [generated_banner(subtree_display)]
    c.append(f'#include "{header_include}"')
    c.append('')
    c.append('#include "compat/Bundle.h"')
    if any(m.kind == 'paint' for m in methods):
        c.append('#include "compat/compat.h"')
    if any(m.kind == 'size' for m in methods):
        c.append('#include "compat/java_math.h"')
    if any(m.kind == 'paint' for m in methods):
        c.append('')
        c.append('#include "game/com/shatteredpixel/shatteredpixeldungeon/'
                 'levels/Level.h"')
        c.append('#include "game/com/shatteredpixel/shatteredpixeldungeon/'
                 'levels/Terrain.h"')
        c.append('#include "game/com/shatteredpixel/shatteredpixeldungeon/'
                 'levels/painters/Painter.h"')
    c.append('')
    for part in namespace_parts(pkg):
        c.append(f'namespace {part} {{')
    c.append('')
    if any(m.kind == 'paint' for m in methods):
        c.append('using painters::Painter;')
        c.append('')
    c.append('namespace {')
    c.append('')
    for plan in plans:
        cls = plan.cls
        first = f'const char* const k{var_suffix(cls)}Name ='
        c.append(first)
        literal = wrap_literal(cls.binary_name, '\t')
        literal[-1] += ';'
        c.extend(literal)
    c.append('')
    c.append('}  // namespace')
    c.append('')
    for plan in plans:
        emit_class_cpp(plan, c)
    c.append('// The registry drops its unportedClass() stub for these names')
    c.append('// (tools/gen_class_registry.py).')
    c.append('namespace {')
    c.append('')
    for plan in plans:
        cls = plan.cls
        c.append(f'const bool kRegistered{var_suffix(cls)} = SPD_REGISTER_CLASS(')
        # One literal, never wrapped: gen_class_registry.py matches a single
        # string literal after SPD_REGISTER_CLASS( and cannot see adjacent
        # literal concatenation.
        c.append(f'\t"{cls.binary_name}",')
        c.append(f'\t{cls.name});')
        c.append('')
    c.append('}  // namespace')
    c.append('')
    for part in reversed(namespace_parts(pkg)):
        c.append(f'}}  // namespace {part}')
    c.append('')

    # ---- skip report ----
    s = ['# GENERATED by tools/gen_rooms.py -- skip report. Do not edit.',
         '#',
         '# Every declared class in the Java subtree that was not converted,',
         '# with the first reason found. Refusal is the point: a converter',
         '# that invents semantics is worse than none.',
         f'# {len(plans)} converted, {len(skipped)} refused.']
    for name, reason in skipped:
        s.append(f'SKIP {name}: {reason}')
    s.append('')

    return '\n'.join(h), '\n'.join(c), '\n'.join(s)


def wrap_literal(text: str, indent: str, width: int = 78) -> list[str]:
    """Split a long C++ string literal at '.' boundaries, one per line."""
    room = max(16, width - len(indent) - 2)
    chunks: list[str] = []
    rest = text
    while len(rest) > room:
        cut = rest.rfind('.', 0, room)
        if cut <= 0:
            cut = room
        else:
            cut += 1
        chunks.append(rest[:cut])
        rest = rest[cut:]
    chunks.append(rest)
    return [f'{indent}"{c}"' for c in chunks]


def include_path(cls: gj.JClass) -> str:
    return f'game/{cls.pkg.replace(".", "/")}/{cls.name}.h'


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(
        description='Generate the mechanical part of C++ standard room '
                    'classes')
    ap.add_argument('--src', default=str(DEFAULT_JAVA),
                    help='shattered-pixel-dungeon checkout to scan '
                         '(default: ../shattered-pixel-dungeon)')
    ap.add_argument('--java-subtree', default=DEFAULT_SUBTREE,
                    help='Java package directory to convert, relative to '
                         '--src (direct children only)')
    ap.add_argument('--out-h', default=str(DEFAULT_OUT_H),
                    help='generated header path')
    ap.add_argument('--out-cpp', default=str(DEFAULT_OUT_CPP),
                    help='generated implementation path')
    ap.add_argument('--skip-out', default=str(DEFAULT_SKIP),
                    help='skip report path')
    ap.add_argument('--check', action='store_true',
                    help='fail if the generated files are out of date')
    ap.add_argument('--quiet', action='store_true', help='less stdout')
    args = ap.parse_args(argv[1:])

    java_root = Path(args.src)
    if not java_root.exists():
        print(f'error: Java tree {java_root} does not exist. Pass --src '
              f'pointing at a shattered-pixel-dungeon checkout.',
              file=sys.stderr)
        return 2
    subtree = java_root / args.java_subtree
    if not subtree.exists():
        print(f'error: Java subtree {subtree} does not exist.', file=sys.stderr)
        return 2

    terrain = ported_terrain_names()
    index = gj.scan_java_tree(java_root)
    gj.resolve_supers(index, list(index.by_fqcn.values()))
    candidates = [c for c in gj.subtree_classes(index, subtree)
                  if c.file.parent == subtree]

    ported = ported_class_names()
    plans = {cls.binary_name: plan_class(cls, terrain) for cls in candidates}
    selected = select_plans(plans, ported)

    chosen = [plans[n] for n in selected]
    chosen.sort(key=lambda p: (inheritance_depth(p.cls), p.cls.binary_name))

    if not chosen:
        print('error: no class is mechanical enough to generate; see the '
              'skip report', file=sys.stderr)
        for name in sorted(plans):
            print(f'  skip {name}: {plans[name].reason}', file=sys.stderr)
        return 1

    skipped: list[tuple[str, str]] = []
    for name in sorted(plans):
        if name in selected:
            continue
        plan = plans[name]
        reason = plan.reason
        if name in ported:
            reason = 'already hand-ported (a C++ header exists)'
        elif not reason:
            parent = plan.cls.superclass
            reason = (f'superclass {parent.binary_name if parent else "?"} '
                      f'is not ported')
        skipped.append((name, reason))

    out_h = Path(args.out_h)
    out_cpp = Path(args.out_cpp)
    out_skip = Path(args.skip_out)

    try:
        header_include = out_h.resolve().relative_to(
            (ROOT / 'src').resolve()).as_posix()
    except ValueError:
        header_include = out_h.name

    text_h, text_cpp, text_skip = render(
        args.java_subtree.replace('\\', '/'), chosen, header_include, skipped)

    if args.check:
        for path, text in ((out_h, text_h), (out_cpp, text_cpp),
                           (out_skip, text_skip)):
            if not path.exists():
                print(f'{path} does not exist; regenerate with '
                      f'`python tools/gen_rooms.py`', file=sys.stderr)
                return 1
            if path.read_text(encoding='utf-8') != text:
                print(f'{path} is out of date; regenerate with '
                      f'`python tools/gen_rooms.py`', file=sys.stderr)
                return 1
        if not args.quiet:
            print(f'gen_rooms up to date: {len(chosen)} class(es)')
        return 0

    for path, text in ((out_h, text_h), (out_cpp, text_cpp),
                       (out_skip, text_skip)):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding='utf-8', newline='\n')

    if not args.quiet:
        print(f'wrote {out_h}')
        print(f'wrote {out_cpp}')
        print(f'wrote {out_skip}')
        print('')
        print(f'generated {len(chosen)} class(es):')
        for plan in chosen:
            print(f'  {plan.cls.binary_name}')
        print('')
        print('skip report:')
        if not skipped:
            print('  (none)')
        for name, reason in skipped:
            print(f'  {name}: {reason}')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
