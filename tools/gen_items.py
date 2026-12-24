#!/usr/bin/env python3
"""Generate the mechanical part of C++ item classes from the Java sources.

Why this exists
    docs/PORTING.md splits the item family into a hand-ported core and a
    generated tail: pilot by hand, extract the pattern, then convert. This is
    the converter for items. It reads the read-only Java tree and writes C++
    for the members that are pure data or a pure formula, and refuses (with a
    printed reason) every class or member it cannot translate exactly --
    generated code must never invent semantics.

What it generates, per class
    * the class identity seams the port needs without RTTI:
      javaClassName() (the JVM BINARY name, nested classes with '$'),
      messageClass() with the full Java superclass chain, isInstanceOf();
    * the C++ class declaration, its namespace from the Java package, and
      the include of its (ported or generated) base class header;
    * instance field data from Java initializer blocks and initialized
      fields (tier, ACC, DLY, RCH, hitSoundPitch, bones, ...);
    * `super(<literal>)` constructors (e.g. the armour pieces' super(tier));
    * static final primitive/String constants;
    * pure stat formulas: min/max/STRReq/value/DRMin/DRMax/energyVal (a small
      Java expression subset -- arithmetic, parentheses, Math.round, and the
      port's field accessors such as quantity());
    * the standard `targetingPrompt() { return Messages.get(this, "prompt"); }`;
    * straight-line Bundle store/restore overrides;
    * nested types that are themselves mechanical (a plant's Seed), emitted
      inside the generated outer class;
    * class literals (`X.class`) split into the JVM binary name and the
      MessageClass chain, for fields the port represents that way;
    * SPD_REGISTER_CLASS for every concrete generated class.

What it does NOT generate
    Anything with behaviour: ability/proc/execute/collect/effect bodies,
    Hero branches, asset ids, augments, message formatting. Those members are
    listed in a TODO comment and INHERITED from the C++ base class (which
    documents its own loud stubs). image/hitSound are not reproducible, so the
    fields keep their base defaults, exactly like the Dagger pilot documents.

    A member nested type that cannot be generated refuses the outer class (a
    generated outer must not silently lack a Java member); a local class
    belongs to a method body and does not. One generated file holds one Java
    package, because its namespace block is the package.

Coverage report
    --report writes (or, with --check, verifies) tools/item_conversion_report.txt:
    a deterministic TSV with one summary line per root (the whole items tree
    and the plants package), the skip reasons grouped by count, and one record
    per top-level class. It uses the same planner and selection as the CLI, so
    its "generated" set is exactly what the converter would emit.

Determinism
    Sorted class order, source order preserved inside a class, fixed
    formatting, no timestamps, no absolute paths in the output. Running twice
    is a no-op and PYTHONHASHSEED does not change a byte. `--check` regenerates
    in memory and diffs against the committed files (and the report with
    --report).

Usage
    python tools/gen_items.py [--src JAVA_TREE] [--family NAME | --all]
                              [--java-subtree RELPATH]
                              [--out-h PATH] [--out-cpp PATH] [--check]
                              [--report] [--report-path PATH] [--quiet]

    --family NAME picks one committed family from FAMILIES (its subtree and
    output paths), --all runs every family. Without either, the historical
    single-subtree invocation applies, defaulting to the melee weapons.

    JAVA_TREE defaults to ../shattered-pixel-dungeon, the sibling checkout the
    repo documents (tools/README.md). The Java tree is read only. Defaults
    target the first converted family, the melee weapons; later families pass
    their own --java-subtree/--out-* options (armour pieces, plants).
"""
from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_JAVA = ROOT.parent / 'shattered-pixel-dungeon'
JAVA_MAIN = 'core/src/main/java'
GAME_PACKAGE = 'com.shatteredpixel.shatteredpixeldungeon'

GAME_PATH = GAME_PACKAGE.replace('.', '/')
GAME_JAVA = JAVA_MAIN + '/' + GAME_PATH
ITEMS_JAVA = GAME_JAVA + '/items'
GAME_CPP = ROOT / 'src/game' / GAME_PATH
ITEMS_CPP = GAME_CPP / 'items'

MELEE_DIR = ITEMS_CPP / 'weapon/melee'
DEFAULT_SUBTREE = ITEMS_JAVA + '/weapon/melee'
DEFAULT_OUT_H = MELEE_DIR / 'generated_melee_weapons.generated.h'
DEFAULT_OUT_CPP = MELEE_DIR / 'generated_melee_weapons.generated.cpp'


@dataclass(frozen=True)
class Family:
    """One generated item family: its Java subtree and committed C++ files.

    `package_only` keeps the selection to the subtree's own Java package. A
    generated file holds exactly one package (render() enforces it), so a
    family rooted at a package with subpackages (potions/exotic, missiles/
    darts, ...) must not pull the subpackage in -- those are their own family.
    """
    name: str
    java_subtree: str
    out_h: Path
    out_cpp: Path
    package_only: bool = True


# The committed families, in regeneration order. Each entry is one
# generated_<family>.generated.{h,cpp} pair; a family whose subtree produces no
# mechanical class is skipped without writing an empty file.
FAMILIES: dict[str, Family] = {
    'melee_weapons': Family(
        'melee_weapons', ITEMS_JAVA + '/weapon/melee',
        MELEE_DIR / 'generated_melee_weapons.generated.h',
        MELEE_DIR / 'generated_melee_weapons.generated.cpp'),
    'armor': Family(
        'armor', ITEMS_JAVA + '/armor',
        ITEMS_CPP / 'armor/generated_armor_pieces.generated.h',
        ITEMS_CPP / 'armor/generated_armor_pieces.generated.cpp'),
    'potions': Family(
        'potions', ITEMS_JAVA + '/potions',
        ITEMS_CPP / 'potions/generated_potions.generated.h',
        ITEMS_CPP / 'potions/generated_potions.generated.cpp'),
    'scrolls': Family(
        'scrolls', ITEMS_JAVA + '/scrolls',
        ITEMS_CPP / 'scrolls/generated_scrolls.generated.h',
        ITEMS_CPP / 'scrolls/generated_scrolls.generated.cpp'),
    'rings': Family(
        'rings', ITEMS_JAVA + '/rings',
        ITEMS_CPP / 'rings/generated_rings.generated.h',
        ITEMS_CPP / 'rings/generated_rings.generated.cpp'),
    'wands': Family(
        'wands', ITEMS_JAVA + '/wands',
        ITEMS_CPP / 'wands/generated_wands.generated.h',
        ITEMS_CPP / 'wands/generated_wands.generated.cpp'),
    'food': Family(
        'food', ITEMS_JAVA + '/food',
        ITEMS_CPP / 'food/generated_food.generated.h',
        ITEMS_CPP / 'food/generated_food.generated.cpp'),
    'plants': Family(
        'plants', GAME_JAVA + '/plants',
        GAME_CPP / 'plants/generated_plants.generated.h',
        GAME_CPP / 'plants/generated_plants.generated.cpp'),
    'missiles': Family(
        'missiles', ITEMS_JAVA + '/weapon/missiles',
        ITEMS_CPP / 'weapon/missiles/generated_missiles.generated.h',
        ITEMS_CPP / 'weapon/missiles/generated_missiles.generated.cpp'),
    'exotic_potions': Family(
        'exotic_potions', ITEMS_JAVA + '/potions/exotic',
        ITEMS_CPP / 'potions/exotic/generated_exotic_potions.generated.h',
        ITEMS_CPP / 'potions/exotic/generated_exotic_potions.generated.cpp'),
    'exotic_scrolls': Family(
        'exotic_scrolls', ITEMS_JAVA + '/scrolls/exotic',
        ITEMS_CPP / 'scrolls/exotic/generated_exotic_scrolls.generated.h',
        ITEMS_CPP / 'scrolls/exotic/generated_exotic_scrolls.generated.cpp'),
    'stones': Family(
        'stones', ITEMS_JAVA + '/stones',
        ITEMS_CPP / 'stones/generated_stones.generated.h',
        ITEMS_CPP / 'stones/generated_stones.generated.cpp'),
}

# ---------------------------------------------------------------------------
# Java lexing helpers
# ---------------------------------------------------------------------------

PKG_RE = re.compile(r'^\s*package\s+([\w.]+)\s*;', re.M)
IMPORT_RE = re.compile(r'^\s*import\s+(?:static\s+)?([\w.]+(?:\.\*)?)\s*;', re.M)
DECL_RE = re.compile(r'\b(class|interface|enum)\s+([A-Za-z_$][\w$]*)')
ANNOTATION_RE = re.compile(r'@\s*[\w$.]+(?:\s*\([^()]*\))?')

MODIFIERS = {
    'public', 'protected', 'private', 'static', 'final', 'abstract', 'native',
    'synchronized', 'transient', 'volatile', 'default', 'strictfp', 'sealed',
}

JAVA_TO_CPP_TYPE = {
    'int': 'int32_t', 'long': 'int64_t', 'float': 'float', 'double': 'double',
    'boolean': 'bool', 'char': 'jchar', 'byte': 'int8_t', 'short': 'int16_t',
    'String': 'spd::String', 'void': 'void',
}


def blank_java(text: str) -> tuple[str, str]:
    """Blank out comments in both returns, literals only in the first.

    Returns (code, nocode) with every string/char literal and comment replaced
    by spaces of the SAME length, keeping newlines, so offsets are identical in
    all three strings (the raw source and both results). `code` is for
    structure (braces, declarations); `nocode` still has the literals, for
    reading Bundle keys and message arguments.
    """
    code: list[str] = []
    nocode: list[str] = []
    i, n = 0, len(text)
    mode = None
    while i < n:
        c = text[i]
        if mode is None:
            if c == '/' and i + 1 < n and text[i + 1] == '/':
                code.append('  ')
                nocode.append('  ')
                i += 2
                mode = 'line'
                continue
            if c == '/' and i + 1 < n and text[i + 1] == '*':
                code.append('  ')
                nocode.append('  ')
                i += 2
                mode = 'block'
                continue
            if c in '"\'':
                code.append(' ')
                nocode.append(c)
                i += 1
                mode = 'str' if c == '"' else 'chr'
                continue
            code.append(c)
            nocode.append(c)
            i += 1
            continue
        if mode == 'line':
            if c == '\n':
                mode = None
                code.append('\n')
                nocode.append('\n')
            else:
                code.append(' ')
                nocode.append(' ')
            i += 1
            continue
        if mode == 'block':
            if c == '*' and i + 1 < n and text[i + 1] == '/':
                code.append('  ')
                nocode.append('  ')
                i += 2
                mode = None
                continue
            v = '\n' if c == '\n' else ' '
            code.append(v)
            nocode.append(v)
            i += 1
            continue
        # Inside a string/char literal: blank in `code`, keep in `nocode`.
        code.append(' ')
        if c == '\\' and i + 1 < n:
            code.append(' ')
            nocode.append(text[i:i + 2])
            i += 2
            continue
        if (mode == 'str' and c == '"') or (mode == 'chr' and c == "'"):
            mode = None
        nocode.append(c)
        i += 1
    return ''.join(code), ''.join(nocode)


def match_brace(code: str, open_pos: int) -> int:
    """Index of the '}' matching code[open_pos] == '{'."""
    depth = 0
    for i in range(open_pos, len(code)):
        c = code[i]
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                return i
    raise ValueError(f'unbalanced braces from offset {open_pos}')


def line_of(code: str, pos: int) -> int:
    return code.count('\n', 0, pos) + 1


def first_code_pos(code: str, start: int, end: int) -> int:
    """First non-whitespace offset in [start, end), else end.

    Member chunks start right after the previous ';' or '}', often on an
    earlier line; the declaration's real line is where its first token is.
    """
    for i in range(start, end):
        if not code[i].isspace():
            return i
    return end


def decl_line(code: str, start: int, end: int) -> int:
    """Line of a declaration's first token, skipping leading annotations.

    Hand-ported files cite the signature line (e.g. `Java (:55-59)`), not the
    `@Override` line above it, so the converter must skip annotations too.
    """
    offset = 0
    for m in ANNOTATION_RE.finditer(code[start:end]):
        offset = m.end()
    return line_of(code, first_code_pos(code, start + offset, end))


def split_top_level(s: str, angle: bool = False) -> list[str]:
    """Split on commas outside (), [], {} (and <> when `angle`)."""
    parts: list[str] = []
    start = 0
    depth = 0
    for i, c in enumerate(s):
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth = max(0, depth - 1)
        elif angle and c == '<':
            depth += 1
        elif angle and c == '>':
            depth = max(0, depth - 1)
        elif c == ',' and depth == 0:
            parts.append(s[start:i])
            start = i + 1
    parts.append(s[start:])
    return [p.strip() for p in parts if p.strip()]


def split_modifiers(header: str) -> tuple[set[str], str]:
    """Strip annotations and leading modifiers; return (mods, rest)."""
    h = ANNOTATION_RE.sub(' ', header)
    words = h.split()
    mods: set[str] = set()
    i = 0
    while i < len(words) and words[i] in MODIFIERS:
        mods.add(words[i])
        i += 1
    return mods, ' '.join(words[i:])


def has_top_level_eq(s: str) -> bool:
    """True for a top-level '=' that is an assignment, not ==/!=/<=/>=."""
    depth = 0
    for i, c in enumerate(s):
        if c in '([{<':
            depth += 1
        elif c in ')]}>':
            depth = max(0, depth - 1)
        elif c == '=' and depth == 0:
            nxt = s[i + 1] if i + 1 < len(s) else ''
            prev = s[i - 1] if i else ''
            if nxt not in '=' and prev not in '=!<>':
                return True
    return False


# ---------------------------------------------------------------------------
# Java model
# ---------------------------------------------------------------------------

@dataclass
class Field:
    name: str
    type: str
    init: str | None
    mods: set[str]
    line: int


@dataclass
class Unsupported:
    text: str
    line: int


@dataclass
class InitBlock:
    static: bool
    body: str
    line: int
    end_line: int


@dataclass
class Method:
    name: str
    ret: str
    params: str
    body: str | None
    mods: set[str]
    line: int
    end_line: int
    is_ctor: bool = False

    @property
    def arity(self) -> int:
        if not self.params.strip():
            return 0
        return len(split_top_level(self.params, angle=True))


@dataclass
class JClass:
    name: str
    pkg: str
    file: Path
    line: int
    kind: str
    abstract: bool
    static: bool
    extends_tok: str
    depth: int = 0
    body_start: int = 0
    body_end: int = 0
    enclosing: 'JClass | None' = None
    superclass: 'JClass | None' = None
    local: bool = False
    nested: list['JClass'] = field(default_factory=list)
    members: list[object] = field(default_factory=list)
    imports_exact: dict[str, str] = field(default_factory=dict)
    imports_wild: list[str] = field(default_factory=list)

    @property
    def fqcn(self) -> str:
        if self.enclosing is None:
            return f'{self.pkg}.{self.name}' if self.pkg else self.name
        return f'{self.enclosing.fqcn}.{self.name}'

    @property
    def binary_name(self) -> str:
        if self.local:
            return f'{self.fqcn}#local{self.line}'
        if self.enclosing is None:
            return f'{self.pkg}.{self.name}' if self.pkg else self.name
        return f'{self.enclosing.binary_name}${self.name}'

    @property
    def top_level(self) -> 'JClass':
        """The outermost class; its name is also the Java file's name."""
        cls = self
        while cls.enclosing is not None:
            cls = cls.enclosing
        return cls

    @property
    def cpp_scope(self) -> list[str]:
        """C++ names from the outermost class down to this one."""
        names: list[str] = []
        cls: JClass | None = self
        while cls is not None:
            names.append(cls.name)
            cls = cls.enclosing
        return list(reversed(names))

    @property
    def methods(self) -> list[Method]:
        return [m for m in self.members if isinstance(m, Method)]

    @property
    def fields(self) -> list[Field]:
        return [m for m in self.members if isinstance(m, Field)]

    @property
    def inits(self) -> list[InitBlock]:
        return [m for m in self.members if isinstance(m, InitBlock)]


def parse_method(owner: JClass, header: str, body: str | None,
                 line: int, end_line: int) -> Method | None:
    mods, rest = split_modifiers(header)
    m = re.search(r'([A-Za-z_$][\w$]*)\s*\((.*)\)\s*$', rest, re.S)
    if not m:
        return None
    name, params = m.group(1), m.group(2)
    before = rest[:m.start(1)].strip()
    # Generic method type parameters: <T> T foo(...) -> drop the <...>.
    while before.startswith('<'):
        depth = 0
        cut = -1
        for i, c in enumerate(before):
            if c == '<':
                depth += 1
            elif c == '>':
                depth -= 1
                if depth == 0:
                    cut = i
                    break
        if cut < 0:
            return None
        before = before[cut + 1:].strip()
    return Method(name=name, ret=before, params=params, body=body, mods=mods,
                  line=line, end_line=end_line,
                  is_ctor=(not before and name == owner.name))


def parse_field_group(mods: set[str], rest: str, line: int) -> list[object]:
    parts = split_top_level(rest, angle=True)
    if not parts:
        return [Unsupported(rest, line)]
    out: list[object] = []
    first = parts[0]
    m = re.match(r'^(.*?)\b([A-Za-z_$][\w$]*)\s*(?:=\s*(.*))?$', first, re.S)
    if not m or not m.group(1).strip():
        return [Unsupported(first, line)]
    typ = m.group(1).strip()
    out.append(Field(name=m.group(2), type=typ, init=m.group(3), mods=mods,
                     line=line))
    for extra in parts[1:]:
        m2 = re.match(r'^([A-Za-z_$][\w$]*)\s*(?:=\s*(.*))?$', extra, re.S)
        if m2:
            out.append(Field(name=m2.group(1), type=typ, init=m2.group(2),
                             mods=mods, line=line))
        else:
            out.append(Unsupported(extra, line))
    return out


def parse_members(cls: JClass, code: str, nocode: str) -> None:
    start, end = cls.body_start, cls.body_end
    i = start
    seg = start
    paren = bracket = 0

    def handle(kind: str, h_start: int, h_end: int,
               b_start: int | None, b_end: int | None) -> None:
        hdr_code = code[h_start:h_end]
        hdr = nocode[h_start:h_end]
        line = decl_line(code, h_start, h_end)
        if kind == 'stmt':
            mods, rest = split_modifiers(hdr)
            if '(' in rest and not has_top_level_eq(rest):
                m = parse_method(cls, hdr, None, line, line)
                if m:
                    cls.members.append(m)
            else:
                cls.members.extend(parse_field_group(mods, rest, line))
            return
        body = nocode[b_start:b_end]
        end_line = line_of(code, b_end)
        norm = hdr.strip()
        if not norm or norm == 'static':
            cls.members.append(InitBlock(static=(norm == 'static'), body=body,
                                         line=line, end_line=end_line))
        elif re.search(r'\b(class|interface|enum)\b', hdr_code):
            return  # nested type: modelled by the declaration scanner
        elif '(' in hdr:
            m = parse_method(cls, hdr, body, line, end_line)
            if m:
                cls.members.append(m)
        else:
            cls.members.append(Unsupported(hdr, line))

    while i < end:
        c = code[i]
        if c == '(':
            paren += 1
        elif c == ')':
            paren = max(0, paren - 1)
        elif c == '[':
            bracket += 1
        elif c == ']':
            bracket = max(0, bracket - 1)
        elif c == ';' and paren == 0 and bracket == 0:
            handle('stmt', seg, i, None, None)
            seg = i + 1
        elif c == '{' and paren == 0 and bracket == 0:
            close = match_brace(code, i)
            head = code[seg:i]
            if has_top_level_eq(head):
                i = close  # array/lambda/anonymous-class initializer
            else:
                handle('block', seg, i, i + 1, close)
                seg = close + 1
                i = close
        i += 1


def parse_java_file(path: Path) -> list[JClass]:
    """Parse one .java file; returns top-level classes with nested attached."""
    raw = path.read_text(encoding='utf-8', errors='replace')
    code, nocode = blank_java(raw)

    pkg_m = PKG_RE.search(code)
    pkg = pkg_m.group(1) if pkg_m else ''
    imports_exact: dict[str, str] = {}
    imports_wild: list[str] = []
    for m in IMPORT_RE.finditer(code):
        target = m.group(1)
        if target.endswith('.*'):
            imports_wild.append(target[:-2])
        else:
            imports_exact[target.rsplit('.', 1)[-1]] = target

    matches: list[tuple[re.Match[str], int, int]] = []
    for m in DECL_RE.finditer(code):
        if code[:m.start()].rstrip().endswith('.'):
            continue  # X.class literal
        # Header terminator: the body '{', or a ';' (no body).
        pos = m.end()
        angle = paren = 0
        header_end = -1
        while pos < len(code):
            c = code[pos]
            if c == '<':
                angle += 1
            elif c == '>':
                angle = max(0, angle - 1)
            elif c == '(':
                paren += 1
            elif c == ')':
                paren = max(0, paren - 1)
            elif c == '{' and angle == 0 and paren == 0:
                header_end = pos
                break
            elif c == ';' and angle == 0 and paren == 0:
                break
            pos += 1
        if header_end < 0:
            continue
        matches.append((m, header_end, match_brace(code, header_end)))

    # Brace depth just before each declaration, for local-class detection.
    depths: list[int] = []
    d = 0
    mi = 0
    for i, c in enumerate(code):
        if mi < len(matches) and i == matches[mi][0].start():
            depths.append(d)
            mi += 1
        if c == '{':
            d += 1
        elif c == '}':
            d -= 1
    while len(depths) < len(matches):
        depths.append(0)

    top: list[JClass] = []
    stack: list[JClass] = []
    for idx, (m, header_end, close) in enumerate(matches):
        pos = m.start()
        while stack and not (stack[-1].body_start < pos < stack[-1].body_end):
            stack.pop()
        # Modifiers immediately before the keyword (since the last ; { }).
        j = pos - 1
        while j >= 0 and code[j] not in ';}{':
            j -= 1
        words = re.findall(r'[A-Za-z_$][\w$]*', code[j + 1:pos])
        mods = {w for w in words if w in MODIFIERS}
        cls = JClass(name=m.group(2), pkg=pkg, file=path,
                     line=line_of(code, pos), kind=m.group(1),
                     abstract='abstract' in mods, static='static' in mods,
                     extends_tok='', depth=depths[idx],
                     body_start=header_end + 1, body_end=close,
                     imports_exact=imports_exact,
                     imports_wild=imports_wild)
        if stack:
            cls.enclosing = stack[-1]
            cls.local = stack[-1].depth + 1 != cls.depth
            stack[-1].nested.append(cls)
        else:
            top.append(cls)
        stack.append(cls)

    everything = list(top)
    i = 0
    while i < len(everything):
        everything.extend(everything[i].nested)
        i += 1
    for cls in everything:
        parse_members(cls, code, nocode)
        parse_extends(cls, code)

    return top


def parse_extends(cls: JClass, code: str) -> None:
    """Fill extends_tok from the header of a declaration (best effort)."""
    decl = None
    pattern = re.compile(r'\b(class|interface|enum)\s+'
                         + re.escape(cls.name) + r'\b')
    for m in pattern.finditer(code, 0, cls.body_start):
        decl = m
    if decl is None:
        return
    header = code[decl.end():cls.body_start - 1]
    m = re.search(r'\bextends\b(.*?)(?:\bimplements\b|$)', header, re.S)
    if m:
        toks = split_top_level(m.group(1), angle=True)
        cls.extends_tok = toks[0].strip() if toks else ''


class JavaIndex:
    def __init__(self) -> None:
        self.by_fqcn: dict[str, JClass] = {}
        self.by_pkg_simple: dict[tuple[str, str], list[JClass]] = {}

    def add(self, cls: JClass) -> None:
        def visit(c: JClass) -> None:
            self.by_fqcn.setdefault(c.fqcn, c)
            self.by_pkg_simple.setdefault((c.pkg, c.name), []).append(c)
            for nested in c.nested:
                visit(nested)

        visit(cls)

    def resolve(self, token: str, ctx: JClass) -> JClass | None:
        token = token.strip()
        if not token:
            return None
        if '<' in token:
            token = token[:token.find('<')].strip()
        if token in ('Object', 'java.lang.Object'):
            return None
        if '.' in token:
            if token in self.by_fqcn:
                return self.by_fqcn[token]
            first, _, rest = token.partition('.')
            head = self._resolve_simple(first, ctx)
            if head is not None:
                cand = self.by_fqcn.get(head.fqcn + '.' + rest)
                if cand is not None:
                    return cand
            return None
        return self._resolve_simple(token, ctx)

    def _resolve_simple(self, name: str, ctx: JClass) -> JClass | None:
        walk: JClass | None = ctx
        while walk is not None:
            if walk.name == name:
                return walk
            # Java's scoping: a nested type of an enclosing class is visible
            # by its simple name (e.g. `Seed` inside Firebloom.Seed).
            for nested in walk.nested:
                if nested.name == name:
                    return nested
            walk = walk.enclosing
        hits = self.by_pkg_simple.get((ctx.pkg, name), [])
        if hits:
            return sorted(hits, key=lambda c: c.fqcn)[0]
        hit = ctx.imports_exact.get(name)
        if hit and hit in self.by_fqcn:
            return self.by_fqcn[hit]
        for wild in ctx.imports_wild:
            hits = self.by_pkg_simple.get((wild, name), [])
            if hits:
                return sorted(hits, key=lambda c: c.fqcn)[0]
        return None


def scan_java_tree(java_root: Path) -> JavaIndex:
    index = JavaIndex()
    core = java_root / JAVA_MAIN
    if not core.exists():
        raise SystemExit(f'error: {core} does not exist (is --src correct?)')
    for path in sorted(core.rglob('*.java')):
        for cls in parse_java_file(path):
            index.add(cls)
    return index


def subtree_classes(index: JavaIndex, subtree: Path,
                    package: str | None = None) -> list[JClass]:
    """Top-level classes under `subtree`; `package` keeps only that package.

    A family is one Java package because its generated file is one namespace
    block, so family jobs pass the subtree's package and a subpackage
    (potions/exotic under potions, darts under missiles) stays a separate
    family. The coverage report keeps the recursive form.
    """
    out: list[JClass] = []
    for cls in index.by_fqcn.values():
        if cls.enclosing is None and subtree in cls.file.parents:
            if package is not None and cls.pkg != package:
                continue
            out.append(cls)
    return sorted(out, key=lambda c: c.binary_name)


def subtree_package(java_root: Path, subtree: Path) -> str | None:
    """Java package of `subtree` when it lives under --src's main source root."""
    try:
        rel = subtree.relative_to(java_root / JAVA_MAIN)
    except ValueError:
        return None
    return '.'.join(rel.parts)


def resolve_supers(index: JavaIndex, classes: list[JClass]) -> None:
    def visit(cls: JClass) -> None:
        if cls.extends_tok:
            cls.superclass = index.resolve(cls.extends_tok, cls)
        for nested in cls.nested:
            visit(nested)

    for cls in classes:
        visit(cls)


# ---------------------------------------------------------------------------
# Java expression -> C++ expression (a deliberately small subset)
# ---------------------------------------------------------------------------

TOKEN_RE = re.compile(
    r'(?P<num>\d+\.\d+[fFdD]?|\d+[fFdD]?|\.\d+[fFdD]?)'
    r'|(?P<id>[A-Za-z_$][\w$]*)'
    r'|(?P<op>==|!=|<=|>=|&&|\|\||[-+*/%()<>.,?:!\[\]|])')


class ExprError(Exception):
    pass


def tokenize_expr(text: str) -> list[tuple[str, str]]:
    toks: list[tuple[str, str]] = []
    i = 0
    while i < len(text):
        if text[i].isspace():
            i += 1
            continue
        m = TOKEN_RE.match(text, i)
        if not m:
            raise ExprError(f'unsupported character {text[i]!r}')
        kind = 'num' if m.group('num') else ('id' if m.group('id') else 'op')
        toks.append((kind, m.group(kind)))
        i = m.end()
    return toks


def rewrite_math(tokens: list[tuple[str, str]]) -> list[tuple[str, str]]:
    out: list[tuple[str, str]] = []
    i = 0
    while i < len(tokens):
        if (tokens[i] == ('id', 'Math') and i + 3 < len(tokens)
                and tokens[i + 1] == ('op', '.')
                and tokens[i + 2][0] == 'id'
                and tokens[i + 3] == ('op', '(')):
            fn = tokens[i + 2][1]
            if fn != 'round':
                raise ExprError(f'Math.{fn} is not supported')
            out.append(('id', 'javaRound'))
            i += 3
            continue
        out.append(tokens[i])
        i += 1
    return out


def cpp_number(text: str) -> str:
    """Java numeric literal -> C++: `1f` is invalid C++, write `1.0f`."""
    if text[-1] in 'fF':
        base = text[:-1]
        if '.' not in base:
            base += '.0'
        return base + 'f'
    if text[-1] in 'dD':
        base = text[:-1]
        return base + '.0' if '.' not in base else base
    return text


def format_tokens(tokens: list[tuple[str, str]]) -> str:
    def operand_end(tok: tuple[str, str] | None) -> bool:
        return tok is not None and (tok[0] in ('num', 'id') or tok[1] == ')')

    pieces: list[str] = []
    for idx, tok in enumerate(tokens):
        kind, text = tok
        prev = tokens[idx - 1] if idx else None
        if kind != 'op':
            pieces.append(cpp_number(text) if kind == 'num' else text)
            continue
        if text == '(':
            pieces.append('(')
        elif text == ')':
            pieces.append(')')
        elif text == ',':
            pieces.append(', ')
        elif text == '.':
            pieces.append('.')
        elif text in ('?', ':'):
            pieces.append(f' {text} ')
        elif text in ('+', '-') and not operand_end(prev):
            pieces.append(text)  # unary
        else:
            pieces.append(f' {text} ')
    expr = ''.join(pieces)
    expr = re.sub(r'\s+', ' ', expr).strip()
    expr = expr.replace('( ', '(').replace(' )', ')').replace(' ,', ',')
    return expr


JAVA_KEYWORDS = {'this', 'super', 'new', 'null', 'instanceof', 'class',
                 'static', 'final', 'void'}

# Qualified Java constants (unported classes' static data) and the C++
# expression they become. A field initializer or formula may name them; they
# are substituted through placeholders so the C++ spelling can be a scoped
# name. General feature: add an entry when a family reads another class's
# constant. The values are the Java sources':
#   * Hunger.HUNGRY/STARVING (Hunger.java:40-41) are carried by Food;
#   * Ballistica's collision flags are the ported mechanics/Ballistica.h.
CONSTANT_EXPRESSIONS: dict[str, str] = {
    'Hunger.HUNGRY': 'Food::HUNGRY',
    'Hunger.STARVING': 'Food::STARVING',
    'Ballistica.STOP_TARGET': 'mechanics::Ballistica::STOP_TARGET',
    'Ballistica.STOP_CHARS': 'mechanics::Ballistica::STOP_CHARS',
    'Ballistica.STOP_SOLID': 'mechanics::Ballistica::STOP_SOLID',
    'Ballistica.IGNORE_SOFT_SOLID': 'mechanics::Ballistica::IGNORE_SOFT_SOLID',
    'Ballistica.PROJECTILE': 'mechanics::Ballistica::PROJECTILE',
    'Ballistica.MAGIC_BOLT': 'mechanics::Ballistica::MAGIC_BOLT',
    'Ballistica.WONT_STOP': 'mechanics::Ballistica::WONT_STOP',
}


SUPER_CALL_RE = re.compile(r'super\s*\.\s*([A-Za-z_$][\w$]*)\s*\(\s*\)')


def translate_expr(text: str, parent_cpp: str | None = None,
                   strict_constants: bool = False) -> str:
    """Translate a pure Java arithmetic expression, or raise ExprError.

    `parent_cpp` is the C++ spelling of the class's superclass; it is needed
    only for `super.<method>()` calls (Java's non-virtual parent call, which
    C++ spells `Parent::method()`).

    `strict_constants` accepts only numeric literals plus the qualified
    constants in CONSTANT_EXPRESSIONS (a field initializer is data, not a
    formula over runtime state). CONSTANT_EXPRESSIONS are substituted through
    placeholder identifiers, so the C++ spelling can be a scoped name.
    """
    placeholders: dict[str, str] = {}
    if CONSTANT_EXPRESSIONS:
        for i, (java_name, cpp_expr) in enumerate(sorted(
                CONSTANT_EXPRESSIONS.items(),
                key=lambda kv: (-len(kv[0]), kv[0]))):
            pattern = re.compile(r'(?<![\w$.])' + re.escape(java_name) +
                                 r'(?![\w$])')
            if pattern.search(text):
                ph = f'__const_{i}__'
                placeholders[ph] = cpp_expr
                text = pattern.sub(ph, text)
    if 'super' in text:
        if parent_cpp is None:
            raise ExprError('super is not supported here')

        def super_call(m: re.Match[str]) -> str:
            return f'__super_{m.group(1)}()'

        rewritten = SUPER_CALL_RE.sub(super_call, text)
        if rewritten == text:
            raise ExprError('super is only supported as super.method()')
        text = rewritten
    tokens = rewrite_math(tokenize_expr(text))
    # Validate: only arithmetic, parentheses and plain names survive.
    for idx, (kind, tok) in enumerate(tokens):
        if kind == 'op':
            if tok not in ('+', '-', '*', '/', '%', '(', ')', '?', ':', '|'):
                raise ExprError(f'operator {tok!r} is not supported')
        elif kind == 'id':
            if tok in JAVA_KEYWORDS:
                raise ExprError(f'Java keyword {tok!r} is not supported')
            if strict_constants and tok not in placeholders \
                    and tok != 'javaRound':
                raise ExprError(f'{tok} is not a known constant')
            if idx + 1 < len(tokens) and tokens[idx + 1] == ('op', '(') \
                    and tok != 'javaRound' and tok not in EXPR_CALL_WHITELIST \
                    and not tok.startswith('__super_'):
                raise ExprError(f'call to {tok}() is not supported')
            if idx > 0 and tokens[idx - 1] == ('op', '.'):
                raise ExprError('member access is not supported')
    # The port sometimes keeps a Java field private behind an accessor
    # (Item::quantity); rewrite only bare identifiers, never a call.
    mapped: list[tuple[str, str]] = []
    for idx, (kind, tok) in enumerate(tokens):
        if kind == 'id' and tok in EXPR_IDENT_MAP and not (
                idx + 1 < len(tokens) and tokens[idx + 1] == ('op', '(')):
            tok = EXPR_IDENT_MAP[tok]
        if kind == 'id' and tok.startswith('__super_'):
            tok = f'{parent_cpp}::{tok[len("__super_"):]}'
        mapped.append((kind, tok))
    result = format_tokens(mapped)
    for ph, cpp_expr in placeholders.items():
        result = result.replace(ph, cpp_expr)
    return result


# ---------------------------------------------------------------------------
# Planning: what is mechanical, what is skipped
# ---------------------------------------------------------------------------

MECHANICAL_STATS = {'min', 'max', 'STRReq', 'value', 'DRMin', 'DRMax',
                    'energyVal'}

# Overrides whose whole body is `return <numeric literal>;`: pure data, emitted
# like a stat formula. name -> C++ return type. `pickupDelay` is Item's fully
# ported virtual (Item.h); ThrowingClub/ThrowingHammer only shorten it to 0.
LITERAL_METHODS: dict[str, str] = {
    'pickupDelay': 'float',
}

FIELD_MAP = {
    'tier': 'tier', 'ACC': 'ACC', 'DLY': 'DLY', 'RCH': 'RCH',
    'hitSoundPitch': 'hitSoundPitch', 'bones': 'bones',
    'stackable': 'stackable', 'unique': 'unique', 'dropsDownHeap': 'dropsDownHeap',
    'keptThoughLostInvent': 'keptThoughLostInvent', 'cursed': 'cursed',
    'cursedKnown': 'cursedKnown', 'levelKnown': 'levelKnown',
    'masteryPotionBonus': 'masteryPotionBonus',
    'curseInfusionBonus': 'curseInfusionBonus',
    'enchantHardened': 'enchantHardened',
    'talentFactor': 'talentFactor',
    'talentChance': 'talentChance',
    # Food's food value (float) and Wand's collision bitmask (int).
    'energy': 'energy',
    'collisionProperties': 'collisionProperties_',
    # MissileWeapon's protected state (MissileWeapon.h): the throw count and
    # whether the weapon sticks after a hit.
    'baseUses': 'baseUses',
    'sticky': 'sticky',
}

# Asset ids: real Java data, but the asset layer is not ported. The pilot
# policy (Dagger) is to omit the assignment and document it; the field keeps
# its base default. `image` is special-cased in plan_assign: when the class is
# a Plant and the value is a plain int, Plant has its own int image field and
# the assignment is real data (the Sungrass pilot sets it).
ASSET_FIELDS = {'hitSound'}

# Java fields holding a Class object, and the C++ fields that replace it.
# -fno-rtti: a Class is split into the JVM binary name (registry) and the
# MessageClass chain (Messages); the port uses this split everywhere.
CLASS_HANDLE_FIELDS: dict[str, list[tuple[str, str]]] = {
    'seedClass': [('seedClassName', 'binary')],
    'plantClass': [('plantClassName', 'binary'),
                   ('plantMessageClass', 'message')],
    # Ring.buffClass: a Class<? extends RingBuff>; the port keeps its JVM
    # binary name (the registry's identity, no RTTI).
    'buffClass': [('buffClassName', 'binary')],
    # InventoryStone.preferredBag: a Class<? extends Bag>. The port's field is
    # the registry entry itself (const spd::Class*), so the initializer becomes
    # a lookup of the exact JVM binary name -- the identity a future selector
    # compares, exactly like Java's Class object.
    'preferredBag': [('preferredBag', 'class')],
}

# Identifiers that a Java formula reads as a base field but the C++ port
# exposes through an accessor (Item's fields are private, see Item.h).
EXPR_IDENT_MAP = {'quantity': 'quantity()'}

# Methods a stat formula may call on the item itself. `isKnown()` is the
# family bases' identification predicate (Potion/Scroll value formulas are
# `isKnown() ? <price> : super.value()`); anything else is unique behaviour.
EXPR_CALL_WHITELIST = {'isKnown'}

# Families whose static helpers are documented instead of refusing the class.
# A static helper is not an instance member, so omitting it changes no virtual
# behaviour -- but enabling that for a family changes its committed output and
# golden, so it is opt-in per family base, exactly like INHERITED_OVERRIDES.
# The families converted so far are listed; extending the list to an older
# family is a separate batch decision (its golden must grow too).
STATIC_HELPER_FAMILIES: tuple[str, ...] = (
    'com.shatteredpixel.shatteredpixeldungeon.items.food.Food',
    'com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion',
    'com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring',
    'com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand',
)

# Non-mechanical overrides that are safe to leave out because the port's C++
# base class already provides a loud stub (or a documented seam) for them:
# method -> Java binary names, at least one of which must be on the
# superclass chain. The generated class inherits the stub and documents the
# omission, exactly like the melee weapons inherit duelistAbility(). Listed
# per family, never per one-off class.
INHERITED_OVERRIDES: dict[str, tuple[str, ...]] = {
    'activate': (
        'com.shatteredpixel.shatteredpixeldungeon.plants.Plant',
    ),
    # The consumable families: their base classes keep loud stubs for the
    # effect seam, so a subclass whose only behaviour is a bare effect body is
    # still mechanical data (colour/price/name/registry) with the effect
    # documented as inherited.
    'apply': (
        'com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion',
    ),
    'shatter': (
        'com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion',
    ),
    # The missile family: MissileWeapon's proc() is a loud stub (the
    # enchant-sharing / ShardOfOblivion / ID-progress handoff).
    'proc': (
        'com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.'
        'MissileWeapon',
    ),
    'doRead': (
        'com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll',
    ),
    # The wand family: Wand keeps the effect seams (onZap/onHit/fx/staffFx),
    # the targeting stub and the upgrade-description hooks.
    'onZap': (
        'com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand',
    ),
    'onHit': (
        'com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand',
    ),
    'fx': (
        'com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand',
    ),
    'staffFx': (
        'com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand',
    ),
    'targetingPos': (
        'com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand',
    ),
    'statsDesc': (
        'com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand',
    ),
    # The ring family: Ring keeps the glyph seam and the description hooks.
    'buff': (
        'com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring',
    ),
    'statsInfo': (
        'com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring',
    ),
    'upgradeStat1': (
        'com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand',
        'com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring',
    ),
    'upgradeStat2': (
        'com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand',
        'com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring',
    ),
    'upgradeStat3': (
        'com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand',
        'com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring',
    ),
    # Food keeps a loud stub for its eating effect.
    'satisfy': (
        'com.shatteredpixel.shatteredpixeldungeon.items.food.Food',
    ),
    'eatSFX': (
        'com.shatteredpixel.shatteredpixeldungeon.items.food.Food',
    ),
}


@dataclass(frozen=True)
class GuardSpec:
    """C++ signature and reason for a loud generated override.

    A guard is emitted when a Java override cannot be translated but the C++
    base method it overrides must still be implemented: either the base method
    is pure virtual (Runestone::activate, InventoryStone::onItemSelected) or
    inheriting the base's real behaviour would silently change the stone's
    effect (StoneOfBlink's onThrow). The generated body calls
    items::unportedMethod(), the port's loud abort, so the missing dependency is
    named at runtime instead of being dropped.
    """
    ret: str
    params: str
    args: tuple[str, ...]
    dependency: str
    const: bool = False


# Method overrides generated as a loud guard, keyed by (family base binary
# name, Java method name). Only a family whose C++ base cannot own the method
# as a stub needs this; the plant family keeps INHERITED_OVERRIDES instead.
GUARDED_OVERRIDES: dict[tuple[str, str], GuardSpec] = {
    ('com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone',
     'activate'): GuardSpec(
         'void', 'int32_t cell', ('cell',),
         'the Runestone effect (bombs, actors, buffs and effects helpers)'),
    ('com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone',
     'onThrow'): GuardSpec(
         'void', 'int32_t cell', ('cell',),
         'the throw-position adjustment (Ballistica and Actor helpers)'),
    ('com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone',
     'throwPos'): GuardSpec(
         'int32_t', 'actors::hero::Hero* user, int32_t dst', ('user', 'dst'),
         'the projectile path (Ballistica)'),
    ('com.shatteredpixel.shatteredpixeldungeon.items.stones.InventoryStone',
     'onItemSelected'): GuardSpec(
         'void', 'Item& item', ('item',),
         'the item-selection effect (weapons, armor, wands and Hero helpers)'),
    ('com.shatteredpixel.shatteredpixeldungeon.items.stones.InventoryStone',
     'usableOnItem'): GuardSpec(
         'bool', 'Item& item', ('item',),
         'the item usability predicate (EquipableItem, Wand, Weapon, Armor)',
         const=True),
}


@dataclass
class GenMethod:
    java: Method
    kind: str               # stat | prompt | store | restore | guard
    ret: str
    params: str
    body: list[str]
    using_parent: bool = False
    # const on the generated definition (Java's Bundle overrides and the
    # InventoryStone::usableOnItem guard, whose C++ base is const).
    const: bool = False
    # GUARDED_OVERRIDES reason, for the header's loud-guard note.
    dependency: str = ''


@dataclass
class ClassPlan:
    cls: JClass
    index: 'JavaIndex | None' = None
    reason: str = ''
    constants: list[Field] = field(default_factory=list)
    ctor_assigns: list[tuple[str, str]] = field(default_factory=list)
    ctor_line: tuple[int, int] | None = None
    base_args: str | None = None
    asset_notes: list[str] = field(default_factory=list)
    methods: list[GenMethod] = field(default_factory=list)
    todos: list[Method] = field(default_factory=list)
    # Static helpers and private helpers: not part of the instance contract,
    # so their absence from the generated class changes no virtual behaviour
    # and they are documented instead of refusing the class.
    static_skips: list[Method] = field(default_factory=list)
    private_skips: list[Method] = field(default_factory=list)
    nested: list['ClassPlan'] = field(default_factory=list)
    nested_skips: list[tuple[str, str]] = field(default_factory=list)

    @property
    def ok(self) -> bool:
        return not self.reason


def all_plans(plan: ClassPlan):
    """This plan and every nested plan, emission order."""
    yield plan
    for nested in plan.nested:
        yield from all_plans(nested)


def cpp_type(java: str) -> str:
    java = java.strip()
    if java in JAVA_TO_CPP_TYPE:
        return JAVA_TO_CPP_TYPE[java]
    return java


def literal_ok(expr: str) -> bool:
    e = expr.strip()
    if re.fullmatch(r'-?\d+(\.\d+)?[fF]?', e):
        return True
    if e in ('true', 'false'):
        return True
    if re.fullmatch(r'"(?:[^"\\]|\\.)*"', e):
        return True
    return False


def extract_return(body: str) -> str | None:
    b = body.strip()
    m = re.fullmatch(r'return\s+(.*?)\s*;', b, re.S)
    return m.group(1) if m else None


def chain_method_arities(cls: JClass) -> dict[str, set[int]]:
    out: dict[str, set[int]] = {}
    walk: JClass | None = cls
    while walk is not None:
        for m in walk.methods:
            if not m.is_ctor:
                out.setdefault(m.name, set()).add(m.arity)
        walk = walk.superclass
    return out


def needs_using(cls: JClass, name: str) -> bool:
    """C++ hides every base overload with the same name; Java does not."""
    arities = chain_method_arities(cls)
    return len(arities.get(name, ())) > 1


def parse_simple_assignments(body: str) -> list[tuple[str, str]] | None:
    """Split an initializer body into `field = expr;` statements, or None."""
    stmts = split_statements(body)
    if stmts is None:
        return None
    out: list[tuple[str, str]] = []
    for stmt in stmts:
        m = re.fullmatch(r'([A-Za-z_$][\w$]*)\s*=\s*(.+)', stmt, re.S)
        if not m:
            return None
        out.append((m.group(1), m.group(2).strip()))
    return out


def split_statements(body: str) -> list[str] | None:
    """Top-level `;`-separated statements, or None on an unbalanced tail."""
    out: list[str] = []
    start = 0
    depth = 0
    for i, c in enumerate(body):
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth = max(0, depth - 1)
        elif c == ';' and depth == 0:
            stmt = body[start:i].strip()
            if stmt:
                out.append(stmt)
            start = i + 1
    if body[start:].strip():
        return None
    return out


# Bundle fields a generated subclass may touch mechanically, with their C++
# spelling and type. Only fields reachable from a subclass are listed (Item's
# private level_ is not), and the type is what decides putInt vs putBoolean.
BUNDLE_FIELDS: dict[str, tuple[str, str]] = {
    'tier': ('tier', 'int'),
    'ACC': ('ACC', 'float'),
    'DLY': ('DLY', 'float'),
    'RCH': ('RCH', 'int'),
    'hitSoundPitch': ('hitSoundPitch', 'float'),
    'bones': ('bones', 'bool'),
    'stackable': ('stackable', 'bool'),
    'unique': ('unique', 'bool'),
    'dropsDownHeap': ('dropsDownHeap', 'bool'),
    'keptThoughLostInvent': ('keptThoughLostInvent', 'bool'),
    'cursed': ('cursed', 'bool'),
    'cursedKnown': ('cursedKnown', 'bool'),
    'levelKnown': ('levelKnown', 'bool'),
    'masteryPotionBonus': ('masteryPotionBonus', 'bool'),
    'curseInfusionBonus': ('curseInfusionBonus', 'bool'),
    'enchantHardened': ('enchantHardened', 'bool'),
    'usesLeftToID': ('usesLeftToID', 'int'),
    'availableUsesToID': ('availableUsesToID', 'int'),
}

BUNDLE_PUT = {'putInt': 'int', 'putFloat': 'float', 'putBoolean': 'bool',
              'putString': 'String'}
BUNDLE_GET = {'getInt': 'int', 'getFloat': 'float', 'getBoolean': 'bool',
              'getString': 'String'}


def plan_bundle_method(plan: ClassPlan, m: Method) -> None:
    """Emit a straight-line super.store/restore + Bundle put/get sequence."""
    stmts = split_statements(m.body or '')
    if stmts is None or not stmts:
        plan.reason = f'{m.name}() body is not straight-line'
        return
    store = m.name == 'storeInBundle'
    super_re = (r'super\s*\.\s*storeInBundle\s*\(\s*bundle\s*\)' if store
                else r'super\s*\.\s*restoreFromBundle\s*\(\s*bundle\s*\)')
    if not re.fullmatch(super_re, stmts[0]):
        plan.reason = f'{m.name}() does not start with super.{m.name}'
        return
    body: list[str] = []
    if store:
        for stmt in stmts[1:]:
            mm = re.fullmatch(
                r'bundle\s*\.\s*(put\w+)\s*\(\s*"([^"]*)"\s*,\s*'
                r'([A-Za-z_$][\w$]*)\s*\)', stmt, re.S)
            if not mm or mm.group(1) not in BUNDLE_PUT:
                plan.reason = f'{m.name}() has a non-mechanical put'
                return
            kind = BUNDLE_PUT[mm.group(1)]
            field_info = BUNDLE_FIELDS.get(mm.group(3))
            if field_info is None or field_info[1] != kind:
                plan.reason = f'{m.name}() touches unknown field {mm.group(3)}'
                return
            body.append(f'bundle.{mm.group(1)}("{mm.group(2)}", '
                        f'{field_info[0]});')
    else:
        for stmt in stmts[1:]:
            mm = re.fullmatch(
                r'([A-Za-z_$][\w$]*)\s*=\s*bundle\s*\.\s*(get\w+)\s*\(\s*'
                r'"([^"]*)"\s*\)', stmt, re.S)
            if not mm or mm.group(2) not in BUNDLE_GET:
                plan.reason = f'{m.name}() has a non-mechanical get'
                return
            kind = BUNDLE_GET[mm.group(2)]
            field_info = BUNDLE_FIELDS.get(mm.group(1))
            if field_info is None or field_info[1] != kind:
                plan.reason = f'{m.name}() touches unknown field {mm.group(1)}'
                return
            value = f'bundle.{mm.group(2)}("{mm.group(3)}")'
            if kind == 'String':
                value = f'spd::String({value})'
            body.append(f'{field_info[0]} = {value};')
    plan.methods.append(GenMethod(
        java=m, kind='store' if store else 'restore', ret='void',
        params='spd::Bundle& bundle', body=body, const=store))


def is_plant(cls: JClass) -> bool:
    walk: JClass | None = cls
    while walk is not None:
        if walk.name == 'Plant' and walk.pkg.endswith('.plants'):
            return True
        walk = walk.superclass
    return False


def plan_assign(plan: ClassPlan, java_name: str, expr: str) -> bool:
    if java_name == 'image':
        # Plant declares its own int image field, so a plain int is real
        # data there; item sprite ids map directly to ItemSpriteSheet.
        val = expr.strip()
        if is_plant(plan.cls) and re.fullmatch(r'-?\d+', val):
            plan.ctor_assigns.append(('image', val))
        else:
            m = re.fullmatch(r'ItemSpriteSheet\.([A-Z0-9_]+)', val)
            if m:
                plan.ctor_assigns.append(
                    ('image_', f'sprites::ItemSpriteSheet::{m.group(1)}'))
            else:
                plan.asset_notes.append(f'{java_name} = {val}')
        return True
    if java_name == 'icon':
        val = expr.strip()
        m = re.fullmatch(r'ItemSpriteSheet\.Icons\.([A-Z0-9_]+)', val)
        if m:
            plan.ctor_assigns.append(
                ('icon', f'sprites::ItemSpriteSheet::Icons::{m.group(1)}'))
        else:
            plan.asset_notes.append(f'{java_name} = {val}')
        return True
    if java_name in CLASS_HANDLE_FIELDS:
        m = re.fullmatch(r'([A-Za-z_$][\w$.]*)\.class', expr.strip())
        if not m:
            plan.reason = f'field {java_name} is not a class literal'
            return False
        target = plan.index.resolve(m.group(1), plan.cls) \
            if plan.index is not None else None
        if target is None:
            plan.reason = f'class literal {m.group(1)}.class does not resolve'
            return False
        for cpp_field, kind in CLASS_HANDLE_FIELDS[java_name]:
            if kind == 'binary':
                plan.ctor_assigns.append((cpp_field, f'"{target.binary_name}"'))
            elif kind == 'class':
                plan.ctor_assigns.append(
                    (cpp_field, f'spd::findClass("{target.binary_name}")'))
            else:
                plan.ctor_assigns.append(
                    (cpp_field,
                     f'{cpp_ref(target, plan.cls)}::staticMessageClass()'))
        return True
    if java_name in FIELD_MAP:
        cpp = FIELD_MAP[java_name]
        value = expr.strip()
        if not literal_ok(value):
            # Not a literal: a constant expression over CONSTANT_EXPRESSIONS
            # (e.g. Hunger.HUNGRY/2f). Only known constants are allowed --
            # a field initializer is data, not a formula over runtime state.
            try:
                value = translate_expr(value, cpp_ref(plan.cls.superclass,
                                                     plan.cls),
                                       strict_constants=True)
            except ExprError as exc:
                plan.reason = (f'field {java_name} initializer not translated: '
                               f'{exc}')
                return False
        else:
            value = cpp_number(value)
        plan.ctor_assigns.append((cpp, value))
        return True
    if java_name in ASSET_FIELDS:
        plan.asset_notes.append(f'{java_name} = {expr.strip()}')
        return True
    plan.reason = f'field {java_name} has no known C++ counterpart'
    return False


def superclass_chain(cls: JClass):
    walk = cls.superclass
    while walk is not None:
        yield walk
        walk = walk.superclass


def is_standard_ability_body(body: str | None) -> bool:
    """True for the shared `dmgBoost = ...; SomeClass.ability(..., this);`
    shape every ordinary weapon ability uses.

    Anything with control flow, an anonymous class, or a call on an instance
    (hero.…, this.…) is unique behaviour and makes the class non-mechanical.
    """
    if body is None:
        return False
    if re.search(r'[{}\[\]]', body):
        return False
    stmts = [s.strip() for s in body.split(';') if s.strip()]
    if not stmts:
        return False
    last = stmts[-1]
    if not re.fullmatch(r'[A-Z][\w$]*\s*\.\s*\w+\s*\(.*\)', last, re.S):
        return False
    for stmt in stmts[:-1]:
        if not re.fullmatch(r'(?:int|float|boolean|double)\s+\w+\s*=\s*.+',
                            stmt, re.S):
            return False
    return True


def plan_method(plan: ClassPlan, m: Method) -> None:
    # A static helper is not an instance member: omitting it changes no
    # virtual behaviour. A private helper is not visible outside its class
    # either. Both are documented in the generated header, never emitted as
    # an `override` (they do not override anything). Static helpers are
    # documented only for the families that opted in (see
    # STATIC_HELPER_FAMILIES).
    if 'static' in m.mods:
        if any(c.binary_name in STATIC_HELPER_FAMILIES
               for c in superclass_chain(plan.cls)):
            plan.static_skips.append(m)
        else:
            plan.reason = f'unique override {m.name}()'
        return
    if 'private' in m.mods:
        plan.private_skips.append(m)
        return
    # A loud guard: the Java override cannot be translated, but the C++ base
    # method must still be implemented (pure virtual) or its real behaviour
    # must not be silently dropped. GUARDED_OVERRIDES is keyed by family base.
    for ancestor in superclass_chain(plan.cls):
        spec = GUARDED_OVERRIDES.get((ancestor.binary_name, m.name))
        if spec is not None:
            body = [f'(void){arg};' for arg in spec.args]
            body.append(f'unportedMethod("{plan.cls.name}::{m.name}", '
                        f'"{spec.dependency}");')
            plan.methods.append(GenMethod(
                java=m, kind='guard', ret=spec.ret, params=spec.params,
                body=body, const=spec.const, dependency=spec.dependency))
            return
    if m.name in MECHANICAL_STATS:
        if m.body is None or m.ret != 'int':
            plan.reason = f'{m.name}() is not an int method with a body'
            return
        expr = extract_return(m.body)
        if expr is None:
            plan.reason = f'{m.name}() body is not a single return'
            return
        try:
            cpp = translate_expr(expr, cpp_ref(plan.cls.superclass, plan.cls))
        except ExprError as exc:
            plan.reason = f'{m.name}() formula not translated: {exc}'
            return
        params = m.params.strip()
        if not params:
            cpp_params = ''
        elif re.fullmatch(r'int\s+[A-Za-z_$][\w$]*', params):
            cpp_params = 'int32_t lvl'
        else:
            plan.reason = f'{m.name}() parameters are not a single int'
            return
        plan.methods.append(GenMethod(
            java=m, kind='stat', ret='int', params=cpp_params,
            body=[f'return {cpp};'],
            using_parent=needs_using(plan.cls, m.name)))
        return
    if m.name in LITERAL_METHODS:
        ret = LITERAL_METHODS[m.name]
        if m.body is None or m.ret not in ('int', 'float') or m.params.strip():
            plan.reason = f'{m.name}() is not a no-arg numeric method with a body'
            return
        expr = extract_return(m.body)
        if expr is None or not re.fullmatch(r'-?\d+(?:\.\d+)?[fF]?', expr.strip()):
            plan.reason = f'{m.name}() body is not a numeric literal'
            return
        plan.methods.append(GenMethod(
            java=m, kind='stat', ret=ret, params='',
            body=[f'return {cpp_number(expr.strip())};'],
            using_parent=needs_using(plan.cls, m.name)))
        return
    if m.name == 'targetingPrompt':
        expr = extract_return(m.body or '')
        if expr is None or re.sub(r'\s+', '', expr) != \
                'Messages.get(this,"prompt")':
            plan.reason = 'targetingPrompt() is not the standard prompt'
            return
        plan.methods.append(GenMethod(
            java=m, kind='prompt', ret='spd::String', params='',
            body=['return messages::Messages::get(messageClass(), "prompt");']))
        return
    if m.name == 'duelistAbility':
        if not is_standard_ability_body(m.body):
            plan.reason = 'duelistAbility() has unique behaviour'
            return
        plan.todos.append(m)
        return
    if m.name in ('abilityInfo', 'upgradeAbilityStat'):
        plan.todos.append(m)
        return
    if m.name in ('storeInBundle', 'restoreFromBundle'):
        plan_bundle_method(plan, m)
        return
    if m.name in INHERITED_OVERRIDES and m.body is not None:
        bases = INHERITED_OVERRIDES[m.name]
        if any(any(c.binary_name == base for c in superclass_chain(plan.cls))
               for base in bases):
            # The C++ base class owns a loud stub for this family method; the
            # generated class inherits it and says so in its TODO list.
            plan.todos.append(m)
            return
    plan.reason = f'unique override {m.name}()'


def plan_class(cls: JClass, index: 'JavaIndex | None' = None) -> ClassPlan:
    plan = ClassPlan(cls, index=index)
    if cls.kind != 'class':
        plan.reason = f'not a class ({cls.kind})'
        return plan
    if cls.abstract:
        plan.reason = 'abstract base class'
        return plan
    if cls.local:
        plan.reason = 'local class'
        return plan
    if cls.superclass is None:
        plan.reason = (f'superclass {cls.extends_tok or "Object"} is not in '
                       f'the scanned Java tree')
        return plan

    # Nested types are planned too: a mechanical nested class is emitted
    # inside its outer class. A member type that cannot be generated blocks
    # the outer class -- emitting the outer without it would silently drop a
    # Java member (local classes belong to method bodies and do not block).
    for nested in cls.nested:
        nested_plan = plan_class(nested, index)
        if nested_plan.ok:
            plan.nested.append(nested_plan)
        elif not nested.local:
            plan.reason = (f'nested type {nested.name} is not mechanical: '
                           f'{nested_plan.reason}')
            return plan
        else:
            plan.nested_skips.append((nested.binary_name, nested_plan.reason))

    ctor_lines: list[int] = []
    seen_ctor = False
    for member in cls.members:
        if isinstance(member, Field):
            if 'static' in member.mods:
                if 'final' in member.mods and member.init and \
                        literal_ok(member.init):
                    plan.constants.append(member)
                elif member.init:
                    plan.reason = f'static field {member.name} is not a constant'
                    return plan
                continue
            if member.init is None:
                # Java would declare a NEW field shadowing the base's; the
                # port shares one field, so this is not mechanical.
                plan.reason = f'field {member.name} has no initializer'
                return plan
            if not plan_assign(plan, member.name, member.init):
                return plan
            ctor_lines.append(member.line)
        elif isinstance(member, InitBlock):
            if member.static:
                if member.body.strip():
                    plan.reason = 'non-empty static initializer'
                    return plan
                continue
            assigns = parse_simple_assignments(member.body)
            if assigns is None:
                plan.reason = 'instance initializer is not plain assignments'
                return plan
            for java_name, expr in assigns:
                if not plan_assign(plan, java_name, expr):
                    return plan
            ctor_lines.extend([member.line, member.end_line])
        elif isinstance(member, Method):
            if member.is_ctor:
                if seen_ctor:
                    plan.reason = 'multiple constructors'
                    return plan
                seen_ctor = True
                if member.body is None:
                    plan.reason = 'constructor without a body'
                    return plan
                stmts = split_statements(member.body)
                if stmts is None:
                    plan.reason = 'constructor body is not straight-line'
                    return plan
                for stmt in stmts:
                    mm = re.fullmatch(r'super\s*\((.*)\)', stmt, re.S)
                    if not mm:
                        plan.reason = 'explicit constructor'
                        return plan
                    args = mm.group(1).strip()
                    if args and not all(literal_ok(a)
                                        for a in split_top_level(args)):
                        plan.reason = ('constructor super() arguments are not '
                                       'literals')
                        return plan
                    plan.base_args = args
                ctor_lines.append(member.line)
            else:
                plan_method(plan, member)
                if not plan.ok:
                    return plan
        else:
            plan.reason = 'unsupported member'
            return plan
    if ctor_lines:
        plan.ctor_line = (min(ctor_lines), max(ctor_lines))
    return plan


def select_plans(plans: dict[str, ClassPlan], hand: set[str],
                 ported: set[str]) -> set[str]:
    selected: set[str] = set()
    changed = True
    while changed:
        changed = False
        for name in sorted(plans):
            if name in selected or name in hand:
                continue
            plan = plans[name]
            if not plan.ok:
                continue
            parent = plan.cls.superclass
            if parent is not None and parent.binary_name not in ported \
                    and parent.binary_name not in selected:
                continue
            enclosing = plan.cls.enclosing
            if enclosing is not None and enclosing.binary_name not in selected:
                continue
            selected.add(name)
            changed = True
    return selected


def prune_unported_nested(plan: ClassPlan, ported: set[str]) -> None:
    """Drop nested plans whose own superclass has no C++ port.

    select_plans enforces this for top-level candidates; nested plans are
    carried inside their outer, so the same rule is applied here before
    emission (a generated nested type may not hang off an unported base).
    """
    kept: list[ClassPlan] = []
    for nested in plan.nested:
        parent = nested.cls.superclass
        if parent is not None and parent.binary_name not in ported:
            continue
        prune_unported_nested(nested, ported)
        kept.append(nested)
    plan.nested = kept


def expand_ported(hand: set[str], index: 'JavaIndex') -> set[str]:
    """Hand-registered names plus their Java superclass chain.

    A registered class cannot exist without its base classes in C++, so an
    abstract base that is never itself registered (Armor, Plant, ...) is still
    ported. Registration alone would make every family hang off a base the
    converter believes is missing.
    """
    by_binary = {c.binary_name: c for c in index.by_fqcn.values()}
    ported = set(hand)
    stack = [by_binary[n] for n in hand if n in by_binary]
    while stack:
        cls = stack.pop()
        parent = cls.superclass
        if parent is not None and parent.binary_name not in ported:
            ported.add(parent.binary_name)
            stack.append(parent)
    return ported


# ---------------------------------------------------------------------------
# Hand-registered class scan (same registrations gen_class_registry reads)
# ---------------------------------------------------------------------------

HAND_REGISTERED_RES = (
    re.compile(r'\bSPD_REGISTER_CLASS\s*\(\s*"((?:[^"\\]|\\.)*)"'),
    re.compile(r'\bregisterClassWithFactory\s*\(\s*"((?:[^"\\]|\\.)*)"'),
    re.compile(r'\bregisterClassOf\s*<[^>]*>\s*\(\s*"((?:[^"\\]|\\.)*)"'),
    re.compile(r'\bregisterClass\s*\(\s*\{\s*"((?:[^"\\]|\\.)*)"'),
)

# A long Java name may be emitted as adjacent C++ string literals (wrap at
# '.' boundaries); Java concatenates them, so the scanner must too.
ADJACENT_LITERAL_RE = re.compile(r'\s*"((?:[^"\\]|\\.)*)"')


def join_adjacent_literals(text: str, end: int) -> str:
    """The literal pieces directly following text[end], whitespace-separated."""
    out = ''
    while True:
        m = ADJACENT_LITERAL_RE.match(text, end)
        if not m:
            return out
        out += m.group(1)
        end = m.end()


def strip_cxx_comments_keep_strings(text: str) -> str:
    out: list[str] = []
    i, n = 0, len(text)
    mode = None
    while i < n:
        c = text[i]
        if mode is None:
            if c == '/' and i + 1 < n and text[i + 1] == '/':
                mode = 'line'
                out.append('  ')
                i += 2
                continue
            if c == '/' and i + 1 < n and text[i + 1] == '*':
                mode = 'block'
                out.append('  ')
                i += 2
                continue
            if c == '"':
                mode = 'str'
            out.append(c)
            i += 1
            continue
        if mode == 'line':
            if c == '\n':
                mode = None
                out.append('\n')
            else:
                out.append(' ')
            i += 1
            continue
        if mode == 'block':
            if c == '*' and i + 1 < n and text[i + 1] == '/':
                mode = None
                out.append('  ')
                i += 2
                continue
            out.append('\n' if c == '\n' else ' ')
            i += 1
            continue
        if c == '\\' and i + 1 < n:
            out.append(text[i:i + 2])
            i += 2
            continue
        if c == '"':
            mode = None
        out.append(c)
        i += 1
    return ''.join(out)


def collect_hand_registered() -> set[str]:
    """Java names already registered by hand in the C++ tree.

    `.generated.` files are excluded: they are converter output, and counting
    them would make the second run see its own classes as hand-ported and emit
    nothing. This is the same self-exclusion gen_class_registry.py does for its
    own output file.
    """
    names: set[str] = set()
    base = ROOT / 'src'
    if not base.exists():
        return names
    for path in sorted(base.rglob('*')):
        if path.suffix not in ('.cpp', '.cc', '.h', '.hpp'):
            continue
        if 'third_party' in path.parts or 'build' in path.parts:
            continue
        if '.generated.' in path.name:
            continue
        try:
            text = strip_cxx_comments_keep_strings(
                path.read_text(encoding='utf-8', errors='replace'))
        except OSError:
            continue
        for rx in HAND_REGISTERED_RES:
            for m in rx.finditer(text):
                name = m.group(1) + join_adjacent_literals(text, m.end())
                if name:
                    names.add(name)
    return names


def collect_hand_ported_headers(index: JavaIndex) -> set[str]:
    """Java names with a hand-written C++ declaration at the mirror path.

    A registration is not the only proof a class is ported: abstract bases
    cannot be registered (the registry constructs its entries), yet generated
    subclasses must be able to inherit from them (DamageWand is the wand
    family's example). The convention this repo already follows is one header
    per hand-ported Java class at src/game/<package path>/<TopLevel>.h; a
    nested class counts when its enclosing top-level header declares it.
    Generated family files do not match the class name, so they never count.
    """
    names: set[str] = set()
    for cls in index.by_fqcn.values():
        top = cls.top_level
        path = ROOT / 'src/game' / top.pkg.replace('.', '/') / f'{top.name}.h'
        if not path.exists():
            continue
        if cls is top:
            names.add(cls.binary_name)
            continue
        try:
            text = strip_cxx_comments_keep_strings(
                path.read_text(encoding='utf-8', errors='replace'))
        except OSError:
            continue
        if re.search(r'\bclass\s+' + re.escape(cls.name) + r'\b', text):
            names.add(cls.binary_name)
    return names


# ---------------------------------------------------------------------------
# Emission
# ---------------------------------------------------------------------------

GENERATED_PARAGRAPHS = (
    'WHAT IS GENERATED: the class identity seams (javaClassName, '
    'messageClass with the full Java superclass chain, isInstanceOf), '
    'instance field data from Java initializer blocks, static constants, '
    'pure stat formulas (min/max/STRReq/value/DRMin/DRMax), the standard '
    'targetingPrompt(), and SPD_REGISTER_CLASS. NAMES ARE JVM BINARY NAMES: '
    "nested classes use '$', exactly the spelling a save file stores.",
    'WHAT IS NOT GENERATED: anything with behaviour (ability/proc/execute/'
    'collect/effect bodies, Hero branches, asset ids). Each class lists what '
    'was left out; those members are INHERITED from the C++ base class. '
    'image and hitSound are not reproducible, so the fields keep their base '
    'defaults, exactly like the Dagger pilot.',
    'This file is converter output: regenerate it with tools/gen_items.py '
    'and the same options that produced it. `--check` regenerates in memory '
    'and fails on any drift.',
)


def generated_banner(subtree: str) -> str:
    lines = ['// GENERATED by tools/gen_items.py -- DO NOT EDIT BY HAND.', '//']
    lines.extend(comment_block('The mechanical part of the Java item classes '
                               'under', ''))
    lines.extend(comment_block('  ' + subtree, ''))
    for para in GENERATED_PARAGRAPHS:
        lines.append('//')
        lines.extend(comment_block(para, ''))
    return '\n'.join(lines) + '\n'


def comment_block(text: str, indent: str = '', width: int = 78) -> list[str]:
    """Wrap prose into `// ` lines, breaking a long path/name token if needed.

    Leading whitespace in `text` is kept on every produced line, so a caller
    can hang an explanation under the item it belongs to.
    """
    lead = text[:len(text) - len(text.lstrip())]
    prefix = indent + '// ' + lead
    words = text.split()
    lines: list[str] = []
    cur = ''

    def flush() -> None:
        nonlocal cur
        if cur:
            lines.append(prefix + cur)
            cur = ''

    for word in words:
        while len(prefix) + len(word) > width:
            room = width - len(prefix) - (len(cur) + 1 if cur else 0)
            cut = max(word.rfind('.', 0, room), word.rfind('/', 0, room))
            cut = cut + 1 if cut > 0 else room
            if cur:
                flush()
            lines.append(prefix + word[:cut])
            word = word[cut:]
        if not cur:
            cur = word
        elif len(prefix) + len(cur) + 1 + len(word) <= width:
            cur += ' ' + word
        else:
            flush()
            cur = word
    flush()
    return lines


def namespace_parts(pkg: str) -> list[str]:
    return ['spd', 'game'] + [p for p in pkg.split('.') if p]


def wrap_literal(text: str, indent: str, width: int = 78) -> list[str]:
    """Split a long C++ string literal at '.' boundaries, one literal per line."""
    room = max(16, width - len(indent) - 2)
    chunks: list[str] = []
    rest = text
    while len(rest) > room:
        cut = rest.rfind('.', 0, room)
        if cut <= 0:
            cut = room
        else:
            cut += 1  # keep the dot on the left chunk
        chunks.append(rest[:cut])
        rest = rest[cut:]
    chunks.append(rest)
    return [f'{indent}"{c}"' for c in chunks]


def var_suffix(cls: JClass) -> str:
    return cls.binary_name.rsplit('.', 1)[-1].replace('$', '_')


def message_chain(cls: JClass) -> list[JClass]:
    chain: list[JClass] = [cls]
    walk = cls.superclass
    while walk is not None:
        chain.append(walk)
        walk = walk.superclass
    return chain


def cpp_ref(target: JClass, context: JClass) -> str:
    """Shortest C++ qualified name of `target` usable from `context`."""
    ctx = context.pkg.split('.') if context.pkg else []
    tgt = target.pkg.split('.') if target.pkg else []
    common = 0
    while common < len(ctx) and common < len(tgt) and ctx[common] == tgt[common]:
        common += 1
    rel = tgt[common:]
    return '::'.join(rel + target.cpp_scope)


def cpp_local_ref(cls: JClass) -> str:
    """Name of `cls` inside its own namespace block: Outer::Nested."""
    return '::'.join(cls.cpp_scope)


def include_path(cls: JClass) -> str:
    pkg = cls.top_level.pkg.replace('.', '/')
    return f'game/{pkg}/{cls.top_level.name}.h'


def class_header_lines(plan: ClassPlan, indent: str) -> list[str]:
    cls = plan.cls
    parent = cpp_ref(cls.superclass, cls)
    out = [f'{indent}// ' + '-' * max(10, 75 - len(indent))]
    out.extend(comment_block(f'{cls.name} -- Java {cls.fqcn}', indent))
    out.extend(comment_block(f'  extends {cls.extends_tok or "Object"} '
                             f'({cls.file.name}:{cls.line})', indent))
    out.append(f'{indent}//')
    generated = []
    if plan.base_args:
        generated.append(f'the super({plan.base_args}) constructor')
    if plan.ctor_assigns:
        generated.append('the instance field data')
    for m in plan.methods:
        generated.append(f'{m.java.name}()')
    if plan.constants:
        generated.append('static constants')
    for nested in plan.nested:
        generated.append(f'nested {nested.cls.name}')
    out.extend(comment_block(
        'GENERATED: ' + (', '.join(generated) if generated
                         else 'only the class identity seams'), indent))
    if plan.asset_notes:
        out.extend(comment_block('ASSETS (not reproducible; the field keeps '
                                 'its base default):', indent))
        for note in plan.asset_notes:
            out.extend(comment_block('  ' + note, indent))
    if plan.todos:
        out.extend(comment_block(
            f'NOT GENERATED -- inherited from {parent} (which documents its '
            f'own stubs):', indent))
        for m in plan.todos:
            span = f'{cls.file.name}:{m.line}'
            if m.end_line and m.end_line != m.line:
                span += f'-{m.end_line}'
            out.extend(comment_block(f'  {m.name}({m.params})  ({span})',
                                     indent))
            out.extend(comment_block(
                '      non-mechanical body: needs Hero/buffs/Messages '
                'formatting or shared ability helpers.', indent))
    guards = [m for m in plan.methods if m.kind == 'guard']
    if guards:
        out.extend(comment_block(
            'GUARDED -- the Java effect is not ported, so the generated '
            'override calls unportedMethod() and aborts loudly:', indent))
        for m in guards:
            span = f'{cls.file.name}:{m.java.line}'
            if m.java.end_line and m.java.end_line != m.java.line:
                span += f'-{m.java.end_line}'
            out.extend(comment_block(
                f'  {m.java.name}({m.java.params})  ({span})', indent))
            out.extend(comment_block(f'      needs {m.dependency}.', indent))
    if plan.static_skips:
        out.extend(comment_block(
            'NOT GENERATED -- static helper(s); no C++ caller exists:', indent))
        for m in plan.static_skips:
            span = f'{cls.file.name}:{m.line}'
            if m.end_line and m.end_line != m.line:
                span += f'-{m.end_line}'
            out.extend(comment_block(f'  {m.name}({m.params})  ({span})', indent))
    if plan.private_skips:
        out.extend(comment_block(
            'NOT GENERATED -- private helper(s); not part of the instance '
            'contract:', indent))
        for m in plan.private_skips:
            span = f'{cls.file.name}:{m.line}'
            if m.end_line and m.end_line != m.line:
                span += f'-{m.end_line}'
            out.extend(comment_block(f'  {m.name}({m.params})  ({span})', indent))
    if plan.nested_skips:
        out.extend(comment_block(
            'NOT GENERATED -- nested type(s); each stays an unported class in '
            'the registry:', indent))
        for binary, reason in plan.nested_skips:
            out.extend(comment_block(f'  {binary}: {reason}', indent))
    out.append(f'{indent}//')
    return out


def cpp_literal_for_class(cls: JClass) -> list[str]:
    return wrap_literal(cls.binary_name, '\t')


def emit_message_chain(plan: ClassPlan, lines: list[str]) -> None:
    cls = plan.cls
    local = cpp_local_ref(cls)
    chain = list(reversed(message_chain(cls)))
    lines.append('')
    lines.append(f'const messages::MessageClass* '
                 f'{local}::staticMessageClass() {{')
    lines.append('\tstatic const messages::MessageClass kObjectClass{'
                 '"java.lang.Object",')
    align = '\t' + ' ' * len('static const messages::MessageClass kObjectClass{')
    lines.append(align + 'nullptr};')
    prev_var = 'kObjectClass'
    # Object is not in the chain (it is java.lang); the rest are game classes.
    chain = [c for c in chain if c.binary_name != 'java.lang.Object']
    for i, c in enumerate(chain):
        var = f'k{var_suffix(c)}Class'
        super_var = prev_var
        is_leaf = (i == len(chain) - 1)
        expr = f'k{var_suffix(c)}Name' if is_leaf else None
        if expr is not None:
            one = f'\tstatic const messages::MessageClass {var}{{{expr}, ' \
                  f'&{super_var}}};'
            if len(one) <= 79:
                lines.append(one)
            else:
                lines.append(f'\tstatic const messages::MessageClass {var}{{')
                lines.append(f'\t\t{expr}, &{super_var}}};')
        else:
            lit_lines = wrap_literal(c.binary_name, '\t\t')
            combined = f'\t\t{lit_lines[0].strip()}, &{super_var}}};'
            if len(lit_lines) == 1 and len(combined) <= 79:
                lines.append(f'\tstatic const messages::MessageClass {var}{{')
                lines.append(combined)
            else:
                lines.append(f'\tstatic const messages::MessageClass {var}{{')
                wrapped = list(lit_lines)
                wrapped[-1] += ','
                lines.extend(wrapped)
                lines.append(f'\t\t&{super_var}}};')
        prev_var = var
    lines.append(f'\treturn &{prev_var};')
    lines.append('}')


def emit_class_header(plan: ClassPlan, lines: list[str],
                      indent: str = '') -> None:
    cls = plan.cls
    lines.extend(class_header_lines(plan, indent))
    parent = cpp_ref(cls.superclass, cls)
    lines.append(f'{indent}class {cls.name} : public {parent} {{')
    inner = indent + '\t'
    lines.append(f'{indent}public:')
    lines.append(f'{inner}const char* javaClassName() const override;')
    lines.append(f'{indent}public:')
    for c in plan.constants:
        lines.append(f'{inner}// Java {cls.file.name} ({c.line}).')
        if c.type == 'String':
            lines.append(f'{inner}static constexpr const char* {c.name} = '
                         f'{c.init};')
        else:
            lines.append(f'{inner}static constexpr {cpp_type(c.type)} '
                         f'{c.name} = {cpp_number(c.init)};')
        lines.append('')
    if plan.ctor_assigns or plan.base_args:
        span = plan.ctor_line
        where = f'{cls.file.name} (:{span[0]}-{span[1]})' if span and \
            span[0] != span[1] else f'{cls.file.name} (:{span[0]})' if span \
            else cls.file.name
        what = 'the initializer and constructor' if plan.base_args \
            else 'the instance initializer'
        lines.append(f'{inner}// Java {where}: {what}.')
        lines.append(f'{inner}{cls.name}();')
        lines.append('')
    for m in plan.methods:
        java = m.java
        lines.append(f'{inner}// Java {cls.file.name} (:{java.line}-'
                     f'{java.end_line}).')
        if m.kind == 'prompt':
            lines.append(f'{inner}// The key resolves to '
                         f'meleeweapon.prompt through the chain.')
        if m.kind == 'guard':
            lines.append(f'{inner}// GUARDED: the Java body is not ported; this '
                         f'override aborts loudly.')
        if m.using_parent:
            lines.append(f'{inner}// C++ hides base overloads by name; Java '
                         f'does not, so restore them.')
            lines.append(f'{inner}using {parent}::{java.name};')
        const = ' const' if m.const else ''
        lines.append(f'{inner}{m.ret} {java.name}({m.params}){const} override;')
        lines.append('')
    for nested in plan.nested:
        emit_class_header(nested, lines, inner)
    lines.append(f'{inner}// -fno-rtti seams (see Item.h).')
    lines.append(f'{inner}static const messages::MessageClass* '
                 f'staticMessageClass();')
    lines.append(f'{inner}const messages::MessageClass* messageClass() '
                 f'const override;')
    lines.append(f'{inner}bool isInstanceOf(const char* javaClassName) '
                 f'const override;')
    lines.append(f'{indent}}};')
    lines.append('')


def emit_class_cpp(plan: ClassPlan, lines: list[str]) -> None:
    cls = plan.cls
    local = cpp_local_ref(cls)
    sub = cls.file.name
    lines.append('// ' + '-' * 75)
    lines.append(f'// {cls.binary_name}')
    lines.append('// ' + '-' * 75)

    if plan.ctor_assigns or plan.base_args:
        span = plan.ctor_line
        where = f'{sub} (:{span[0]}-{span[1]})' if span and span[0] != span[1] \
            else f'{sub} (:{span[0]})' if span else sub
        what = 'the initializer and constructor' if plan.base_args \
            else 'the instance initializer'
        lines.append(f'// Java {where}: {what}. image/hitSound are')
        lines.append('// unported asset ids (see the header).')
        base = ''
        if plan.base_args:
            base = f' : {cpp_ref(cls.superclass, cls)}({plan.base_args})'
        lines.append(f'{local}::{cls.name}(){base} {{')
        for cpp_field, value in plan.ctor_assigns:
            lines.append(f'\t{cpp_field} = {value};')
        lines.append('}')
        lines.append('')

    for m in plan.methods:
        lines.append(f'// Java {sub} (:{m.java.line}-{m.java.end_line}).')
        const = ' const' if m.const else ''
        lines.append(f'{m.ret} {local}::{m.java.name}({m.params}){const} {{')
        for body_line in m.body:
            lines.append(f'\t{body_line}')
        lines.append('}')
        lines.append('')

    lines.append('// -fno-rtti / Messages seams.')
    lines.append('')
    lines.append(f'const char* {local}::javaClassName() const {{')
    lines.append(f'\treturn k{var_suffix(cls)}Name;')
    lines.append('}')
    emit_message_chain(plan, lines)
    lines.append('')
    lines.append(f'const messages::MessageClass* {local}::messageClass() '
                 f'const {{')
    lines.append('\treturn staticMessageClass();')
    lines.append('}')
    lines.append('')
    lines.append(f'bool {local}::isInstanceOf(const char* javaClassName) '
                 f'const {{')
    lines.append(f'\treturn std::strcmp(javaClassName, '
                 f'k{var_suffix(cls)}Name) == 0 ||')
    lines.append(f'\t       {cpp_ref(cls.superclass, cls)}::isInstanceOf('
                 f'javaClassName);')
    lines.append('}')
    lines.append('')

    for nested in plan.nested:
        emit_class_cpp(nested, lines)


def every_plan(plans: list[ClassPlan]):
    for plan in plans:
        yield from all_plans(plan)


def render(subtree_display: str, plans: list[ClassPlan],
           header_include: str) -> tuple[str, str]:
    if not plans:
        raise SystemExit('error: no class selected')
    packages = {p.cls.pkg for p in plans}
    if len(packages) != 1:
        raise SystemExit('error: all selected classes must share one Java '
                         f'package (got {sorted(packages)})')
    pkg = plans[0].cls.pkg

    # ---- header ----
    h: list[str] = [generated_banner(subtree_display)]
    h.append('#pragma once')
    h.append('')
    includes = set()
    for plan in every_plan(plans):
        includes.add(include_path(plan.cls.superclass))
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
    c.append('#include <cstring>')
    flat = list(every_plan(plans))
    if any('javaRound' in line for plan in flat for m in plan.methods
           for line in m.body):
        c.append('#include <cmath>')
    if any(m.kind in ('store', 'restore') for plan in flat
           for m in plan.methods) or any(
               'spd::findClass' in value for plan in flat
               for _, value in plan.ctor_assigns):
        c.append('')
        c.append('#include "compat/Bundle.h"')
    if any('ItemSpriteSheet::' in value for plan in flat
           for _, value in plan.ctor_assigns):
        c.append('')
        c.append('#include "game/com/shatteredpixel/shatteredpixeldungeon/'
                 'sprites/ItemSpriteSheet.h"')
    # Every generated class spells a MessageClass chain.
    c.append('')
    c.append('#include "game/com/shatteredpixel/shatteredpixeldungeon/'
             'messages/Messages.h"')
    c.append('')
    for part in namespace_parts(pkg):
        c.append(f'namespace {part} {{')
    c.append('')
    if any(m.kind == 'guard' for plan in flat for m in plan.methods):
        c.append('using items::unportedMethod;')
        c.append('')
    c.append('namespace {')
    c.append('')
    for plan in flat:
        cls = plan.cls
        first = f'const char* const k{var_suffix(cls)}Name ='
        c.append(first)
        literal = cpp_literal_for_class(cls)
        literal[-1] += ';'
        c.extend(literal)
    c.append('')
    if any('javaRound' in line for plan in flat for m in plan.methods
           for line in m.body):
        c.append('// Java Math.round(float) is (int)Math.floor(x + 0.5f): round')
        c.append('// half UP, unlike C++ std::round for negative values.')
        c.append('int32_t javaRound(float x) {')
        c.append('\treturn static_cast<int32_t>(std::floor(x + 0.5f));')
        c.append('}')
        c.append('')
    c.append('}  // namespace')
    c.append('')
    for plan in plans:
        emit_class_cpp(plan, c)
    c.append('// The registry drops its unportedClass() stub for these names')
    c.append('// (tools/gen_class_registry.py).')
    c.append('namespace {')
    c.append('')
    for plan in flat:
        cls = plan.cls
        c.append(f'const bool kRegistered{var_suffix(cls)} = SPD_REGISTER_CLASS(')
        literal = wrap_literal(cls.binary_name, '\t')
        literal[-1] += ','
        c.extend(literal)
        c.append(f'\t{cpp_local_ref(cls)});')
        c.append('')
    c.append('}  // namespace')
    c.append('')
    for part in reversed(namespace_parts(pkg)):
        c.append(f'}}  // namespace {part}')
    c.append('')
    return '\n'.join(h), '\n'.join(c)


# ---------------------------------------------------------------------------
# Coverage report
# ---------------------------------------------------------------------------

# The converter's whole domain: every item class, plus the plants package
# (plant seeds are stackable items and the second generated family).
REPORT_ROOTS = (
    JAVA_MAIN + '/' + GAME_PACKAGE.replace('.', '/') + '/items',
    JAVA_MAIN + '/' + GAME_PACKAGE.replace('.', '/') + '/plants',
)
DEFAULT_REPORT = ROOT / 'tools/item_conversion_report.txt'


def walk_classes(cls: JClass):
    """Every declaration in a file, outermost first."""
    yield cls
    for nested in cls.nested:
        yield from walk_classes(nested)


def class_status(plan: ClassPlan, selected: set[str],
                 hand: set[str], ported: set[str]) -> tuple[str, str]:
    name = plan.cls.binary_name
    if name in ported:
        if name in hand:
            return 'hand', 'already hand-ported (registered or declared in src/)'
        return 'hand', 'already hand-ported (base class)'
    if name in selected:
        return 'generated', ''
    if plan.reason:
        return 'skip', plan.reason
    parent = plan.cls.superclass
    if parent is not None and parent.binary_name not in ported \
            and parent.binary_name not in selected:
        return 'skip', f'superclass {parent.binary_name} is not ported'
    enclosing = plan.cls.enclosing
    if enclosing is not None and enclosing.binary_name not in selected:
        return 'skip', f'enclosing class {enclosing.binary_name} is not generated'
    return 'skip', 'not selected'


def build_report(index: JavaIndex, java_root: Path, hand: set[str],
                 ported: set[str]) -> str:
    """Deterministic, machine-readable coverage report (TSV records)."""
    lines = [
        '# Item conversion coverage report.',
        '# GENERATED by tools/gen_items.py --report -- DO NOT EDIT BY HAND.',
        '#',
        '# Roots, relative to the Java tree:',
    ]
    for root in REPORT_ROOTS:
        lines.append(f'#   {root}')
    lines.extend([
        '#',
        '# Schema: one TSV record per line, sorted deterministically.',
        '#   summary <root> classes=<n> generated=<n> hand=<n> skipped=<n>',
        '#           nested_generated=<n>',
        '#   reason  <root> <count> <skip reason>',
        '#   class   <root> <JVM binary name> <generated|hand|skip> <reason>',
        '#',
        '# <root> is the last path segment above. A class is "generated" when',
        '# the converter would emit it (its superclass chain is ported), "hand"',
        '# when src/ already has a C++ port (registered or a base class of one),',
        '# "skip" otherwise; the reason is the converter\'s own refusal text, so',
        '# the report and the CLI agree.',
        '# Regenerate: python tools/gen_items.py --src <java tree> --report',
    ])
    for root in REPORT_ROOTS:
        label = root.rsplit('/', 1)[-1]
        tops = subtree_classes(index, java_root / root)
        # Nested declarations are planned too (a generated outer may emit
        # them), but the record unit is the top-level Java class: nested
        # helper classes are part of their outer, exactly as in Java files.
        every = [c for top in tops for c in walk_classes(top)]
        plans = {c.binary_name: plan_class(c, index) for c in every}
        selected = select_plans(plans, hand, ported)
        records = []
        for c in tops:
            status, reason = class_status(plans[c.binary_name], selected, hand,
                                          ported)
            records.append((c.binary_name, status, reason))
        records.sort()
        counts = {'generated': 0, 'hand': 0, 'skip': 0}
        reasons: dict[str, int] = {}
        for _, status, reason in records:
            counts[status] += 1
            if status == 'skip':
                reasons[reason] = reasons.get(reason, 0) + 1
        nested_generated = sum(
            1 for name in selected
            if plans[name].cls.enclosing is not None)
        lines.append(f'summary\t{label}\tclasses={len(records)}'
                     f'\tgenerated={counts["generated"]}'
                     f'\thand={counts["hand"]}\tskipped={counts["skip"]}'
                     f'\tnested_generated={nested_generated}')
        for reason, count in sorted(reasons.items(),
                                    key=lambda kv: (-kv[1], kv[0])):
            lines.append(f'reason\t{label}\t{count}\t{reason}')
        for binary, status, reason in records:
            lines.append(f'class\t{label}\t{binary}\t{status}\t{reason}')
    return '\n'.join(lines) + '\n'


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------

def resolve_jobs(args: argparse.Namespace,
                 ap: argparse.ArgumentParser) -> list[Family]:
    """The jobs this invocation covers: one family, all, or a custom subtree."""
    overrides = (args.java_subtree is not None or args.out_h is not None
                 or args.out_cpp is not None)
    if args.all:
        if args.family or overrides:
            ap.error('--all cannot be combined with --family, --java-subtree, '
                     '--out-h or --out-cpp')
        return [FAMILIES[name] for name in FAMILIES]
    if args.family:
        job = FAMILIES[args.family]
        return [Family(job.name,
                       args.java_subtree or job.java_subtree,
                       Path(args.out_h) if args.out_h else job.out_h,
                       Path(args.out_cpp) if args.out_cpp else job.out_cpp)]
    # The historical single-subtree invocation (melee weapons by default).
    # It stays recursive, exactly as --java-subtree always has been.
    return [Family('melee_weapons',
                   args.java_subtree or DEFAULT_SUBTREE,
                   Path(args.out_h) if args.out_h else DEFAULT_OUT_H,
                   Path(args.out_cpp) if args.out_cpp else DEFAULT_OUT_CPP,
                   package_only=False)]


def print_skip_report(plans: dict[str, ClassPlan], selected: set[str],
                      hand: set[str]) -> None:
    print('skip report:')
    skipped = [(n, plans[n]) for n in sorted(plans) if n not in selected]
    if not skipped:
        print('  (none)')
    for name, plan in skipped:
        reason = plan.reason
        if name in hand:
            reason = 'already hand-ported (registered or declared in src/)'
        elif not reason:
            parent = plan.cls.superclass
            reason = (f'superclass {parent.binary_name if parent else "?"}'
                      f' is not ported')
        print(f'  {name}: {reason}')
    for name in sorted(plans):
        for binary, reason in plans[name].nested_skips:
            print(f'  {binary}: {reason}')


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(
        description='Generate the mechanical part of C++ item classes')
    ap.add_argument('--src', default=str(DEFAULT_JAVA),
                    help='shattered-pixel-dungeon checkout to scan '
                         '(default: ../shattered-pixel-dungeon)')
    ap.add_argument('--family', choices=sorted(FAMILIES),
                    help='a committed family from FAMILIES; its Java subtree '
                         'and output paths become the defaults')
    ap.add_argument('--all', action='store_true',
                    help='every committed family (regenerate or --check all)')
    ap.add_argument('--java-subtree', default=None,
                    help='Java subtree to convert, relative to --src '
                         '(default: the melee weapons)')
    ap.add_argument('--out-h', default=None,
                    help='generated header path (default: the family\'s)')
    ap.add_argument('--out-cpp', default=None,
                    help='generated implementation path (default: the '
                         'family\'s)')
    ap.add_argument('--check', action='store_true',
                    help='fail if the generated files are out of date')
    ap.add_argument('--report', action='store_true',
                    help='also write/check the item coverage report')
    ap.add_argument('--report-path', default=str(DEFAULT_REPORT),
                    help='coverage report path '
                         f'(default: {DEFAULT_REPORT.name} in tools/)')
    ap.add_argument('--quiet', action='store_true', help='less stdout')
    args = ap.parse_args(argv[1:])

    java_root = Path(args.src)
    if not java_root.exists():
        print(f'error: Java tree {java_root} does not exist. Pass --src '
              f'pointing at a shattered-pixel-dungeon checkout.',
              file=sys.stderr)
        return 2
    jobs = resolve_jobs(args, ap)
    for job in jobs:
        subtree = java_root / job.java_subtree
        if not subtree.exists():
            print(f'error: Java subtree {subtree} does not exist.',
                  file=sys.stderr)
            return 2

    index = scan_java_tree(java_root)
    # Resolve the superclass of every indexed class, not only the candidates:
    # the MessageClass chain walks through non-candidate bases (Weapon's
    # parent KindOfWeapon, ...), which must therefore be linked too.
    resolve_supers(index, list(index.by_fqcn.values()))

    hand = collect_hand_registered()
    hand |= collect_hand_ported_headers(index)
    ported = expand_ported(hand, index)

    report_path = Path(args.report_path)
    report_text = build_report(index, java_root, hand, ported) \
        if args.report else None

    failed = False
    for job in jobs:
        subtree = java_root / job.java_subtree
        package = subtree_package(java_root, subtree) \
            if job.package_only else None
        candidates = subtree_classes(index, subtree, package)
        plans = {cls.binary_name: plan_class(cls, index) for cls in candidates}
        selected = select_plans(plans, hand, ported)

        chosen = [plans[n] for n in selected]
        chosen.sort(key=lambda p: (message_depth(p.cls), p.cls.binary_name))
        for plan in chosen:
            prune_unported_nested(plan, ported)

        out_h, out_cpp = job.out_h, job.out_cpp
        if not chosen:
            # Never write an empty generated file. In --check mode an existing
            # file that can no longer be produced is drift, not a clean skip.
            if args.check and (out_h.exists() or out_cpp.exists()):
                print(f'{job.name}: no class is mechanical anymore, but '
                      f'{out_h} exists; regenerate or remove it',
                      file=sys.stderr)
                failed = True
            elif not args.quiet:
                print(f'{job.name}: no mechanical class; skipped')
            continue

        # Include-rooted header path for the .cpp. If the header is outside
        # the repo (a scratch run), keep only its name: the generated text
        # must not embed an absolute path, or two runs in different
        # directories would differ and --check could never be stable.
        try:
            header_include = out_h.resolve().relative_to(
                (ROOT / 'src').resolve()).as_posix()
        except ValueError:
            header_include = out_h.name

        text_h, text_cpp = render(job.java_subtree.replace('\\', '/'), chosen,
                                 header_include)

        if args.check:
            stale = False
            for path, text in ((out_h, text_h), (out_cpp, text_cpp)):
                if not path.exists():
                    print(f'{path} does not exist; regenerate with '
                          f'`python tools/gen_items.py`', file=sys.stderr)
                    stale = True
                elif path.read_text(encoding='utf-8') != text:
                    print(f'{path} is out of date; regenerate with '
                          f'`python tools/gen_items.py`', file=sys.stderr)
                    stale = True
            failed = failed or stale
            if not stale and not args.quiet:
                print(f'gen_items up to date [{job.name}]: '
                      f'{len(chosen)} class(es)')
            continue

        out_h.parent.mkdir(parents=True, exist_ok=True)
        out_cpp.parent.mkdir(parents=True, exist_ok=True)
        out_h.write_text(text_h, encoding='utf-8', newline='\n')
        out_cpp.write_text(text_cpp, encoding='utf-8', newline='\n')

        if not args.quiet:
            print(f'wrote {out_h}')
            print(f'wrote {out_cpp}')
            print('')
            print(f'generated {len(chosen)} class(es) [{job.name}]:')
            for plan in every_plan(chosen):
                print(f'  {plan.cls.binary_name}')
            print('')
            print_skip_report(plans, selected, hand)

    if report_text is not None:
        if args.check:
            if not report_path.exists():
                print(f'{report_path} does not exist; regenerate with '
                      f'`python tools/gen_items.py --report`', file=sys.stderr)
                failed = True
            elif report_path.read_text(encoding='utf-8') != report_text:
                print(f'{report_path} is out of date; regenerate with '
                      f'`python tools/gen_items.py --report`', file=sys.stderr)
                failed = True
        else:
            report_path.parent.mkdir(parents=True, exist_ok=True)
            report_path.write_text(report_text, encoding='utf-8', newline='\n')

    return 1 if failed else 0


def message_depth(cls: JClass) -> int:
    depth = 0
    walk = cls.superclass
    while walk is not None:
        depth += 1
        walk = walk.superclass
    return depth


if __name__ == '__main__':
    sys.exit(main(sys.argv))
