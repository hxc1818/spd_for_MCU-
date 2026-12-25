#!/usr/bin/env python3
"""Generate the Bundlable class registry for the C++ save layer.

Why this exists
    Java's Bundle restores objects with `Reflection.forName(className)` +
    `newInstance()`. C++ compiled with -fno-rtti has no class metadata, so a
    generated table of {javaName, factory} pairs stands in for it
    (see src/compat/Bundle.h, "Reflection replacement").

    The table is generated from the Java sources so it can never drift from
    them: the set of names a save file may legally contain is exactly "the
    concrete, restorable Bundlable classes of the game", and that set is a
    property of the Java tree, not of the C++ port.

What it scans
    core/src/main/java       (the game: items, mobs, levels, ...)
    SPD-classes/src/main/java (the framework: noosa, watabou utils)

What it registers
    Every class that (a) implements com.watabou.utils.Bundlable directly or
    through its superclass chain, and (b) Java itself could instantiate with
    a no-arg constructor through the registry: concrete (not abstract), not
    an interface or enum, and either top-level or a STATIC member class.
    Java's own Bundle.get() refuses non-static member classes with the same
    rule ("Skip none-static inner classes as they can't be instantiated
    through bundle restoring"), so this is parity, not a simplification.

    Every emitted name is the JVM BINARY name (Class.getName()): nested
    classes use '$' (com...plants.Sungrass$Seed). That is the spelling a save
    file stores, so the registry must be keyed by it; the parser keeps dotted
    names internally only for source-level type resolution.

    A class that has no C++ port yet gets a stub factory that aborts with a
    message naming the class. That is deliberate: a save referencing the
    class is asking for an object we cannot construct, and a silent skip is
    the undiagnosable failure mode. When a worker ports a class they register
    it in its own .cpp with SPD_REGISTER_CLASS (or registerClassWithFactory);
    this script scans src/ for those calls and OMITS the stub for every name
    already registered by hand, so each name is registered exactly once.

    Linking the registrations
        A registration TU only offers static initialisers, so a static library
        drops it unless an already-linked object references one of its
        symbols. SPD_REGISTER_CLASS (src/compat/Bundle.h) therefore also
        instantiates a weak anchor (ClassAnchor<key>::value) keyed by the TU's
        src-relative path hash, and this generator emits an `extern template`
        declaration plus an address-taken reference for every hand-registered
        name. The reference stays undefined in the generated TU, so the
        linker must pull the registration TU (and its initialiser) out of the
        archive.

What it mirrors
    Bundle.addAlias(...) calls found in the Java sources. The one that exists
    (ShatteredPixelDungeon.java: SkeletonKey -> WornKey) maps pre-3.3.0 saves
    onto the renamed class.

Determinism
    Sorted output, no timestamps, fixed formatting. Running it twice is a
    no-op. `--check` regenerates in memory and diffs against the file, for
    CI.

Usage
    python tools/gen_class_registry.py [--src JAVA_TREE] [--check] [--quiet]

    JAVA_TREE defaults to ../shattered-pixel-dungeon, the sibling checkout
    this repo documents (tools/README.md). The tree is read-only: this script
    never writes outside the repo.
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'src' / 'compat' / 'bundle_class_registry.generated.cpp'
DEFAULT_JAVA = ROOT.parent / 'shattered-pixel-dungeon'
SCAN_SUBTREES = ('core/src/main/java', 'SPD-classes/src/main/java')
# Only src/: the hand-registered scan answers "is this name already registered
# by the game's own code", and its Java-tree cross-check is only meaningful
# there. Test binaries register throwaway fixtures (com.testbundle.*) on
# purpose and clear the registry before use; scanning tests/ would treat those
# fixtures as game classes and fail the Bundlable cross-check.
CXX_SCAN_DIRS = (ROOT / 'src',)

MODIFIER_STOP = set(';{}@()=,')
DECL_RE = re.compile(r'\b(class|interface|enum)\s+([A-Za-z_$][\w$]*)')
IDENT_RE = re.compile(r'[A-Za-z_$][\w$]*')
PKG_RE = re.compile(r'^\s*package\s+([\w.]+)\s*;', re.M)
IMPORT_RE = re.compile(r'^\s*import\s+(?:static\s+)?([\w.]+(?:\.\*)?)\s*;', re.M)
ALIAS_CALL_RE = re.compile(r'\bBundle\s*\.\s*addAlias\s*\(')

# Registration calls that prove a name is already registered by hand in C++.
# The name argument is either the Java class name string literal (group 1) or
# a file-local constant (group 2) such as `SPD_REGISTER_CLASS(kName, Foo)`;
# collect_hand_registered() resolves the latter against CONST_NAME_RE.
HAND_REGISTERED_RES = (
    re.compile(r'\bSPD_REGISTER_CLASS\s*\(\s*(?:"((?:[^"\\]|\\.)*)"|([A-Za-z_]\w*))'),
    re.compile(r'\bregisterClassWithFactory\s*\(\s*(?:"((?:[^"\\]|\\.)*)"|([A-Za-z_]\w*))'),
    re.compile(r'\bregisterClassOf\s*<[^>]*>\s*\(\s*(?:"((?:[^"\\]|\\.)*)"|([A-Za-z_]\w*))'),
    re.compile(r'\bregisterClass\s*\(\s*\{\s*(?:"((?:[^"\\]|\\.)*)"|([A-Za-z_]\w*))'),
)

# A file-local `const char* const kName = "com.foo.Bar";` (also constexpr or
# `static const char kName[] = ...`). Registrations written with such a
# constant are still hand registrations; without resolving them the generator
# emits a stub too and the class is registered twice.
CONST_NAME_RE = re.compile(
    r'\b(?:static\s+|inline\s+)?(?:constexpr\s+|const\s+)*char\s*'
    r'(?:\*\s*(?:const\s*)?|(?:const\s*)?\[[^\]]*\]\s*)'
    r'([A-Za-z_]\w*)\s*=\s*"((?:[^"\\]|\\.)*)"')

# A long Java name may be emitted as adjacent C++ string literals (the item
# converter wraps at '.' boundaries). Java concatenates them; the scanners
# must too, or a wrapped registration reads as a truncated class name.
ADJACENT_LITERAL_RE = re.compile(r'\s*"((?:[^"\\]|\\.)*)"')

# FNV-1a 64 constants -- must match spd::anchorHash() in src/compat/Bundle.h.
ANCHOR_OFFSET = 1469598103934665603
ANCHOR_PRIME = 1099511628211
ANCHOR_MASK = (1 << 64) - 1


def anchor_key(src_relative_path: str) -> int:
    """The static-archive anchor key of one registration TU.

    FNV-1a 64 over the src-relative POSIX path, byte for byte the C++ loop in
    spd::anchorHash() (src/compat/Bundle.h). Only the part below src/ is
    hashed, so the compiler's absolute/relative path spelling is irrelevant;
    such paths are ASCII, so UTF-8 encoding agrees with the C++ bytes.
    """
    h = ANCHOR_OFFSET
    for byte in src_relative_path.encode('utf-8'):
        h = ((h ^ byte) * ANCHOR_PRIME) & ANCHOR_MASK
    return h


def join_adjacent_literals(text: str, end: int) -> str:
    """The literal pieces directly following text[end], whitespace-separated."""
    out = ''
    while True:
        m = ADJACENT_LITERAL_RE.match(text, end)
        if not m:
            return out
        out += m.group(1)
        end = m.end()


# ---------------------------------------------------------------------------
# Lexical helpers
# ---------------------------------------------------------------------------

def strip_java(text: str) -> str:
    """Blank out comments and string/char literals, keeping every newline.

    Offsets change only where it is safe: identifiers and braces survive, so
    declaration scanning and brace-depth arithmetic see real code only.
    """
    out: list[str] = []
    i, n = 0, len(text)
    mode = None
    while i < n:
        c = text[i]
        if mode is None:
            if c == '/' and i + 1 < n and text[i + 1] == '/':
                out.append('  ')
                i += 2
                mode = 'line'
                continue
            if c == '/' and i + 1 < n and text[i + 1] == '*':
                out.append('  ')
                i += 2
                mode = 'block'
                continue
            if c == '"':
                out.append(' ')
                i += 1
                mode = 'str'
                continue
            if c == "'":
                out.append(' ')
                i += 1
                mode = 'chr'
                continue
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
                out.append('  ')
                i += 2
                mode = None
                continue
            out.append('\n' if c == '\n' else ' ')
            i += 1
            continue
        # 'str' or 'chr': honour escapes, keep the closing quote blanked too.
        if c == '\\' and i + 1 < n:
            out.append('  ')
            i += 2
            continue
        if (mode == 'str' and c == '"') or (mode == 'chr' and c == "'"):
            mode = None
        out.append(' ')
        i += 1
    return ''.join(out)


def strip_cxx_comments_keep_strings(text: str) -> str:
    """Blank out // and /* */ comments, keep string literals intact.

    The hand-registered scan needs the string literals (they hold the class
    names) but must not be fooled by registrations mentioned in prose.
    """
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
        # inside a string literal: copy verbatim, honour escapes
        if c == '\\' and i + 1 < n:
            out.append(text[i:i + 2])
            i += 2
            continue
        if c == '"':
            mode = None
        out.append(c)
        i += 1
    return ''.join(out)


def split_top_level(s: str) -> list[str]:
    """Split on commas that are not inside <...> or (...)."""
    parts, depth, start = [], 0, 0
    i, n = 0, len(s)
    while i < n:
        c = s[i]
        if c in '<([':
            depth += 1
        elif c in '>)]':
            depth -= 1
        elif c == ',' and depth == 0:
            parts.append(s[start:i])
            start = i + 1
        i += 1
    parts.append(s[start:])
    return [p.strip() for p in parts if p.strip()]


def base_name(token: str) -> str:
    """`Graph.Node<T>` -> `Graph.Node`; `Bundlable` -> `Bundlable`."""
    lt = token.find('<')
    return token[:lt].strip() if lt >= 0 else token.strip()


# ---------------------------------------------------------------------------
# Java model
# ---------------------------------------------------------------------------

class Decl:
    __slots__ = ('fqcn', 'package', 'name', 'kind', 'abstract', 'static',
                 'depth', 'parent', 'local', 'extends', 'implements',
                 'file', 'line', 'open_pos')

    def __init__(self) -> None:
        self.fqcn = ''
        self.package = ''
        self.name = ''
        self.kind = ''
        self.abstract = False
        self.static = False
        self.depth = 0
        self.parent: 'Decl | None' = None
        self.local = False
        self.extends: list[str] = []
        self.implements: list[str] = []
        self.file: Path | None = None
        self.line = 0
        self.open_pos = 0

    @property
    def member(self) -> bool:
        return self.parent is not None and not self.local

    @property
    def binary_name(self) -> str:
        """The JVM binary name: nested classes joined with '$'.

        This is what Class.getName() returns, and therefore exactly the
        string Java writes as __className in every save file. `fqcn` stays
        dotted on purpose -- it is the key the source parser and type
        resolution work with -- so the registry converts at emission time.
        Local/anonymous classes are never registered, and their synthetic
        binary names are not modelled.
        """
        if self.local:
            return self.fqcn
        if self.parent is None:
            return f'{self.package}.{self.name}' if self.package else self.name
        return f'{self.parent.binary_name}${self.name}'

    def __repr__(self) -> str:  # pragma: no cover - debugging aid
        return f'<{self.kind} {self.fqcn}>'


class JavaIndex:
    def __init__(self) -> None:
        self.decls: dict[str, Decl] = {}
        self.by_pkg_simple: dict[tuple[str, str], list[str]] = {}
        self.by_file: dict[Path, list[Decl]] = {}
        # per-file import tables; resolution carries the file context instead
        self.file_imports: dict[Path, tuple[dict[str, str], list[str]]] = {}

    def add(self, d: Decl) -> None:
        self.decls[d.fqcn] = d
        self.by_pkg_simple.setdefault((d.package, d.name), []).append(d.fqcn)
        self.by_file.setdefault(d.file, []).append(d)

    def resolve(self, token: str, ctx: Decl,
                _seen: set[tuple[str, str]] | None = None) -> str | None:
        """Resolve a type reference as written in ctx's file.

        Scoping order mirrors Java: enclosing classes (innermost first), the
        same file, the same package, single-type imports, then wildcard
        imports. Dotted references resolve as (resolved first segment) +
        rest, or as fully qualified, or as package-relative.

        `_seen` is the cycle guard threaded through inherited-member lookup
        (see _member_in_hierarchy); callers outside this module never pass it.
        """
        token = base_name(token)
        if not token:
            return None
        imports_exact, imports_wild = self.file_imports.get(
            ctx.file, ({}, []))

        if '.' not in token:
            return self._resolve_simple(token, ctx, imports_exact,
                                        imports_wild, _seen)

        # Dotted: fully qualified, then first-segment-relative, then
        # package-relative.
        if token in self.decls:
            return token
        first, _, rest = token.partition('.')
        head = self._resolve_simple(first, ctx, imports_exact, imports_wild,
                                    _seen)
        if head:
            cand = head + '.' + rest
            if cand in self.decls:
                return cand
        if ctx.package:
            cand = ctx.package + '.' + token
            if cand in self.decls:
                return cand
        return None

    def _member_in_hierarchy(self, owner: Decl, name: str,
                             seen: set[tuple[str, str]]) -> str | None:
        """Member type `name` in owner or its supertypes (JLS 8.5 / 6.5.5.1).

        A nested type is inherited by every subclass, so `Fire extends
        FireElemental` inside `VaultElemental extends Elemental` resolves
        FireElemental as a member of Elemental even though it is written
        without qualification. Direct and transitive supertypes are walked
        through the already-parsed extends/implements lists; `seen` holds
        the (class, name) pairs currently being searched, which guards
        against cyclic inheritance (which javac would reject, but a broken
        tree must not hang the generator) without pruning a different
        lookup or a legitimate re-entry.
        """
        cand = f'{owner.fqcn}.{name}'
        if cand in self.decls:
            return cand
        key = (owner.fqcn, name)
        if key in seen:
            return None
        seen.add(key)
        for token in owner.extends + owner.implements:
            sup_fq = self.resolve(token, owner, seen)
            if not sup_fq:
                continue
            sup = self.decls.get(sup_fq)
            if sup is None:
                continue
            hit = self._member_in_hierarchy(sup, name, seen)
            if hit:
                return hit
        return None

    def _resolve_simple(self, name: str, ctx: Decl,
                        imports_exact: dict[str, str],
                        imports_wild: list[str],
                        seen: set[tuple[str, str]] | None = None
                        ) -> str | None:
        if seen is None:
            seen = set()
        # 1. Enclosing classes, innermost first. A declaration's own name is
        #    in scope for its body, so include ctx itself first. For each
        #    enclosing declaration, its inherited member types are in scope
        #    too (JLS 6.5.5.1), which is what makes a nested class of a
        #    superclass -- VaultElemental.Fire extending Elemental's
        #    FireElemental -- resolve unqualified.
        walk: Decl | None = ctx
        while walk is not None:
            if walk.name == name:
                return walk.fqcn
            hit = self._member_in_hierarchy(walk, name, seen)
            if hit:
                return hit
            walk = walk.parent
        # 2. Same file: other declarations could be enclosing classes of a
        #    sibling context; match by simple name at any nesting.
        for d in self.by_file.get(ctx.file, ()):
            if d.name == name:
                return d.fqcn
        # 3. Same package.
        pkg_hits = self.by_pkg_simple.get((ctx.package, name), [])
        if len(pkg_hits) == 1:
            return pkg_hits[0]
        if len(pkg_hits) > 1:
            # Prefer the top-level one; that is what an unqualified reference
            # in a file with no nesting conflict means.
            for fq in sorted(pkg_hits):
                if '.' not in fq[len(ctx.package) + 1:]:
                    return fq
        # 4. Single-type imports.
        hit = imports_exact.get(name)
        if hit and hit in self.decls:
            return hit
        # 5. Wildcard imports, checked against every scanned package.
        for wild in imports_wild:
            hits = self.by_pkg_simple.get((wild, name), [])
            if hits:
                for fq in sorted(hits):
                    if fq in self.decls:
                        return fq
        return None


def parse_declaration(stripped: str, m: 're.Match[str]',
                      depth_before: int) -> tuple[Decl, int] | None:
    """Parse one type declaration starting at DECL_RE match `m`.

    Returns (decl, header_end_pos) where header_end_pos is the index of the
    '{' that opens the body, or -1 for a ';' (no body: nothing to walk into).
    """
    kind, name = m.group(1), m.group(2)
    pos = m.end()
    n = len(stripped)

    # Modifiers: the identifier run immediately before the keyword.
    abstract = static = False
    back = m.start() - 1
    while back >= 0 and stripped[back] in ' \t\n\r':
        back -= 1
    run_start = back
    while run_start >= 0:
        c = stripped[run_start]
        if c.isalnum() or c in '_$':
            run_start -= 1
        else:
            break
    mods = stripped[run_start + 1:back + 1].split()
    if not all(IDENT_RE.fullmatch(t) for t in mods):
        mods = []  # ran into something that is not a modifier list
    abstract = 'abstract' in mods
    static = 'static' in mods

    # Optional type parameters: skip a balanced <...>.
    while pos < n and stripped[pos] in ' \t\n\r':
        pos += 1
    if pos < n and stripped[pos] == '<':
        depth = 0
        while pos < n:
            c = stripped[pos]
            if c == '<':
                depth += 1
            elif c == '>':
                depth -= 1
                if depth == 0:
                    pos += 1
                    break
            pos += 1

    # Find the header terminator ('{' or ';'). The clause lists are read by
    # kw_pass() in one keyword pass; here only the '{' / ';' position and the
    # angle-bracket nesting that shields it matter.
    header_end = -1
    angle = 0
    while pos < n:
        c = stripped[pos]
        if c == '<':
            angle += 1
        elif c == '>':
            angle = max(0, angle - 1)
        elif c == '{' and angle == 0:
            header_end = pos
            break
        elif c == ';' and angle == 0:
            break
        pos += 1

    d = Decl()
    d.kind = kind
    d.name = name
    d.abstract = abstract
    d.static = static
    d.depth = depth_before
    d.open_pos = header_end
    d.line = stripped.count('\n', 0, m.start()) + 1
    return d, header_end


def kw_pass(stripped: str, start: int, end: int,
            extends: list[str], implements: list[str]) -> None:
    """Re-read the header and fill extends/implements by keyword.

    parse_declaration's token walk collects raw chunks; this pass assigns
    them so the two lists cannot be confused by ordering subtleties.
    """
    extends.clear()
    implements.clear()
    header = stripped[start:end]
    m_ext = re.search(r'\bextends\b', header)
    m_imp = re.search(r'\bimplements\b', header)
    if m_ext:
        seg_end = m_imp.start() if m_imp else len(header)
        extends.extend(split_top_level(header[m_ext.end():seg_end]))
    if m_imp:
        implements.extend(split_top_level(header[m_imp.end():]))


# ---------------------------------------------------------------------------
# Scanning
# ---------------------------------------------------------------------------

def scan_java_tree(java_root: Path, verbose: bool
                   ) -> tuple[JavaIndex, list[Decl], list[str]]:
    """Returns (index, all decls in file order per file, unresolved refs)."""
    index = JavaIndex()
    all_decls: list[Decl] = []
    unresolved: list[str] = []

    files: list[Path] = []
    for sub in SCAN_SUBTREES:
        base = java_root / sub
        if not base.exists():
            print(f"error: {base} does not exist (is --src correct?)",
                  file=sys.stderr)
            sys.exit(2)
        files.extend(sorted(base.rglob('*.java')))

    for path in files:
        try:
            raw = path.read_text(encoding='utf-8', errors='replace')
        except OSError as exc:
            print(f"error: cannot read {path}: {exc}", file=sys.stderr)
            sys.exit(2)
        stripped = strip_java(raw)

        pkg_m = PKG_RE.search(stripped)
        package = pkg_m.group(1) if pkg_m else ''

        imports_exact: dict[str, str] = {}
        imports_wild: list[str] = []
        for im in IMPORT_RE.finditer(stripped):
            target = im.group(1)
            if target.endswith('.*'):
                imports_wild.append(target[:-2])
            else:
                imports_exact[target.rsplit('.', 1)[-1]] = target

        # Brace events for depth arithmetic.
        events: list[tuple[int, int]] = []
        for i, c in enumerate(stripped):
            if c == '{':
                events.append((i, 1))
            elif c == '}':
                events.append((i, -1))

        def depth_before(pos: int) -> int:
            d = 0
            for p, delta in events:
                if p >= pos:
                    break
                d += delta
            return d

        decls: list[Decl] = []
        for m in DECL_RE.finditer(stripped):
            parsed = parse_declaration(stripped, m, 0)
            if parsed is None:
                continue
            d, header_end = parsed
            if header_end < 0:
                continue  # no body: nothing to walk into
            kw_pass(stripped, m.end(), header_end, d.extends, d.implements)
            d.depth = depth_before(header_end)
            d.package = package
            d.file = path
            decls.append(d)

        # Nesting: parent = nearest preceding declaration opened at a
        # smaller depth. Member iff parent.depth == d.depth - 1.
        for i, d in enumerate(decls):
            parent = None
            for prev in reversed(decls[:i]):
                if prev.depth < d.depth:
                    parent = prev
                    break
            d.parent = parent
            d.local = parent is not None and parent.depth != d.depth - 1
            if parent is None:
                d.fqcn = f'{package}.{d.name}' if package else d.name
            elif d.local:
                # Local classes keep a synthetic name; they are excluded from
                # output anyway, but the FQCN must stay unique in the index.
                d.fqcn = f'{parent.fqcn}.{d.name}#local{d.line}'
            else:
                d.fqcn = f'{parent.fqcn}.{d.name}'
            index.add(d)

        index.file_imports[path] = (imports_exact, imports_wild)
        all_decls.extend(decls)

    # Resolve superreferences and collect the unresolved ones for the
    # report. Bundlability only needs edges inside the scanned trees.
    for d in all_decls:
        for token in d.extends + d.implements:
            fq = index.resolve(token, d)
            if fq is None and verbose:
                unresolved.append(f'{d.fqcn} -> {token}')

    return index, all_decls, unresolved


def bundlable_closure(index: JavaIndex, decls: list[Decl]) -> tuple[set[str], int, int]:
    """All FQCNs whose type hierarchy reaches Bundlable.

    Returns (bundlable fqcn set, #direct roots, #reached via inheritance).
    """
    # Edge child -> super for every declaration; direct roots are the ones
    # naming Bundlable in their implements list.
    edges: dict[str, list[str]] = {}
    roots: set[str] = set()
    for d in decls:
        supers: list[str] = []
        for token in d.extends:
            fq = index.resolve(token, d)
            if fq:
                supers.append(fq)
        for token in d.implements:
            fq = index.resolve(token, d)
            if fq:
                supers.append(fq)
                if fq.endswith('.Bundlable') or fq == 'Bundlable':
                    roots.add(d.fqcn)
        for s in supers:
            edges.setdefault(s, []).append(d.fqcn)

    # Propagate: any subtype of a bundlable type is bundlable.
    bundlable: set[str] = set()
    frontier = list(roots)
    while frontier:
        current = frontier.pop()
        if current in bundlable:
            continue
        bundlable.add(current)
        frontier.extend(edges.get(current, ()))

    return bundlable, len(roots), len(bundlable) - len(roots)


def restorable_classes(index: JavaIndex, decls: list[Decl],
                       bundlable: set[str]) -> list[Decl]:
    """The registry set: bundlable, concrete, instantiable-by-name."""
    out: list[Decl] = []
    for d in decls:
        if d.fqcn not in bundlable:
            continue
        if d.kind != 'class':
            continue  # interfaces/enums cannot be newInstance'd
        if d.abstract:
            continue
        if d.local:
            continue
        if d.member and not d.static:
            continue  # Java's own rule: non-static member classes are skipped
        out.append(d)
    out.sort(key=lambda d: d.fqcn)
    return out


def collect_hand_registered() -> dict[str, set[str]]:
    """Java names already registered by hand in the C++ tree.

    Maps each name to the src-relative POSIX path of every file that registers
    it, so the emitter can anchor those TUs (see anchor_key()).

    The generated table itself calls registerClassWithFactory for every stub,
    so it MUST be excluded here -- otherwise the second run sees its own
    output as "hand registered" and emits an empty table.
    """
    names: dict[str, set[str]] = {}
    for base in CXX_SCAN_DIRS:
        if not base.exists():
            continue
        for p in sorted(base.rglob('*')):
            if p.suffix not in ('.cpp', '.cc', '.h', '.hpp'):
                continue
            if 'third_party' in p.parts or 'build' in p.parts:
                continue
            if p.resolve() == OUT.resolve():
                continue
            try:
                text = strip_cxx_comments_keep_strings(
                    p.read_text(encoding='utf-8', errors='replace'))
            except OSError:
                continue
            consts: dict[str, str] = {}
            for cm in CONST_NAME_RE.finditer(text):
                consts[cm.group(1)] = cm.group(2) + join_adjacent_literals(
                    text, cm.end())
            for rx in HAND_REGISTERED_RES:
                for m in rx.finditer(text):
                    if m.group(1) is not None:
                        name = m.group(1) + join_adjacent_literals(
                            text, m.end())
                    else:
                        name = consts.get(m.group(2), '')
                    if name:  # a negative-test registration of "" is noise
                        names.setdefault(name, set()).add(
                            p.relative_to(base).as_posix())
    return names


def collect_aliases(java_root: Path, index: JavaIndex,
                    decls: list[Decl]) -> list[tuple[str, str]]:
    """Mirror Bundle.addAlias calls: [(live name, alias)], sorted."""
    found: list[tuple[str, str]] = []
    files: list[Path] = []
    for sub in SCAN_SUBTREES:
        files.extend(sorted((java_root / sub).rglob('*.java')))

    # A context decl per file for resolution: the first declaration.
    first_decl: dict[Path, Decl] = {}
    for d in decls:
        first_decl.setdefault(d.file, d)

    for path in files:
        ctx = first_decl.get(path)
        if ctx is None:
            continue
        raw = path.read_text(encoding='utf-8', errors='replace')
        for m in ALIAS_CALL_RE.finditer(raw):
            # Find the matching close paren (no nested parens in the one call
            # shape this tree uses; the alias literal contains none).
            depth = 1
            i = m.end()
            while i < len(raw) and depth:
                if raw[i] == '(':
                    depth += 1
                elif raw[i] == ')':
                    depth -= 1
                i += 1
            if depth:
                print(f"error: unterminated addAlias( in {path}",
                      file=sys.stderr)
                sys.exit(2)
            body = raw[m.end():i - 1]
            args = split_top_level(body)
            if len(args) != 2:
                print(f"error: addAlias with {len(args)} args in {path} "
                      f"(expected 2)", file=sys.stderr)
                sys.exit(2)
            ref, alias_arg = args[0].strip(), args[1].strip()
            if not ref.endswith('.class'):
                print(f"error: addAlias first argument is not a Class "
                      f"reference: {ref!r} in {path}", file=sys.stderr)
                sys.exit(2)
            live = index.resolve(ref[:-len('.class')], ctx)
            if live is None:
                print(f"error: addAlias class {ref!r} in {path} does not "
                      f"resolve in the scanned tree", file=sys.stderr)
                sys.exit(2)
            if len(alias_arg) < 2 or alias_arg[0] != '"' or alias_arg[-1] != '"':
                print(f"error: addAlias alias is not a string literal in "
                      f"{path}", file=sys.stderr)
                sys.exit(2)
            alias = alias_arg[1:-1]
            # The live name is emitted as the JVM binary name, like every
            # other name in the registry; the alias is an old save spelling
            # and is kept verbatim.
            found.append((index.decls[live].binary_name, alias))
    return sorted(set(found))


# ---------------------------------------------------------------------------
# Emission
# ---------------------------------------------------------------------------

HEADER = '''\
// GENERATED by tools/gen_class_registry.py -- DO NOT EDIT BY HAND.
//
// The Bundlable class registry for the save layer: every concrete Java class
// whose instances may appear in a save file, as {name, factory} pairs, plus
// the class-name aliases the game registers for older saves.
//
// NAMES ARE JVM BINARY NAMES: Class.getName(), i.e. nested classes joined
// with '$' (e.g. com...plants.Sungrass$Seed), because that is exactly the
// string Java writes as __className in every save file. Dotted source
// spellings are NOT registry keys.
//
//   * Regenerate:  python tools/gen_class_registry.py
//   * CI check:    python tools/gen_class_registry.py --check
//
// A class with no C++ port yet gets a stub factory that aborts naming the
// class, so a save cannot load with silently-missing objects. When you port
// a class, register it in its own .cpp (SPD_REGISTER_CLASS or
// registerClassWithFactory) and re-run the generator: the stub is dropped
// because the name is then registered by hand.
//
// This file is in src/compat (4-space indent) and is picked up by the
// spd_core source glob; gen::bundleRegistryLinkAnchor() below is referenced
// from Bundle.cpp so this object file is always linked (a static library
// would otherwise drop it and no class would be registered).

#include "compat/Bundle.h"
#include "compat/compat.h"  // throwJavaException, used by the stub factory
'''

# The class-name stubs live in an anonymous namespace that stays open for the
# rest of the file. Kept apart from HEADER so render() can emit the anchor
# declarations at global scope (an explicit instantiation must be in a
# namespace enclosing its template).
FACTORY = '''\
namespace {

// Fatal factory for a class whose C++ port does not exist yet. Fatal on
// purpose: Java would have constructed the object, so "skip and continue"
// would load a save with objects missing -- exactly the bug this registry
// exists to make loud.
[[noreturn]] spd::Bundlable* unportedClass(const char* javaName) {
    spd::throwJavaException("UnsupportedOperationException",
                            "Bundlable class %s is in the Java save registry "
                            "but has no C++ port yet", javaName);
}
'''


def anchor_paths(hand_registered: dict[str, set[str]]) -> list[tuple[str, int]]:
    """[(src-relative path, anchor key)] for the hand-registration TUs.

    One anchor per TU: a TU may register several names, and they all
    instantiate the same classAnchor. Raises ValueError on a hash collision --
    two TUs would share one weak anchor and one of them would silently stay
    unlinked.
    """
    by_key: dict[int, str] = {}
    for name in sorted(hand_registered):
        for rel in sorted(hand_registered[name]):
            key = anchor_key(rel)
            other = by_key.setdefault(key, rel)
            if other != rel:
                raise ValueError(
                    f'anchor hash collision between {other} and {rel}')
    return sorted((rel, key) for key, rel in by_key.items())


def render(classes: list[Decl], hand_registered: dict[str, set[str]],
           aliases: list[tuple[str, str]]) -> str:
    lines: list[str] = [HEADER]
    anchors = anchor_paths(hand_registered)

    if anchors:
        lines.append('')
        lines.append('// Static-archive anchors (HANDOVER known risk 1): every')
        lines.append('// SPD_REGISTER_CLASS instantiates ClassAnchor<key>::value in')
        lines.append('// its TU. The extern template keeps the references below')
        lines.append('// undefined here, so the linker must pull those TUs out of')
        lines.append('// the archive to resolve them (otherwise their registrations')
        lines.append('// are lost).')
        lines.append('namespace spd {')
        for rel, key in anchors:
            lines.append(f'extern template struct ClassAnchor<{key}ULL>;'
                         f'  // {rel}')
        lines.append('}  // namespace spd')

    lines.append('')
    lines.append(FACTORY)

    for live, alias in aliases:
        lines.append('')
        lines.append('// Class alias, mirrored from Bundle.addAlias(...) in '
                      'the Java sources.')
        lines.append('const bool kAliasRegistered = []() {')
        lines.append('    spd::Bundle::addAlias(')
        lines.append(f'        "{live}",')
        lines.append(f'        "{alias}");')
        lines.append('    return true;')
        lines.append('}();')

    skipped = sorted(hand_registered)
    if skipped:
        lines.append('')
        lines.append('// Registered by hand in C++ (SPD_REGISTER_CLASS /')
        lines.append('// registerClassWithFactory), so no stub is emitted '
                      'here:')
        for name in skipped:
            lines.append(f'//     {name}')

    for i, d in enumerate(classes):
        if d.binary_name in hand_registered:
            continue
        lines.append('')
        lines.append(f'// {d.kind}: {d.binary_name} ({d.file.name}:{d.line})')
        lines.append(f'const bool kRegistered_{i:04d} = '
                     'spd::registerClassWithFactory(')
        lines.append(f'    "{d.binary_name}",')
        lines.append(f'    []() -> spd::Bundlable* '
                     f'{{ return unportedClass("{d.binary_name}"); }});')

    lines.append('')
    lines.append('}  // namespace')
    lines.append('')
    lines.append('namespace spd {')
    lines.append('namespace gen {')
    lines.append('')
    lines.append('// Referenced by registeredClassCount() -- see the file comment above.')
    if anchors:
        lines.append('// Keeping the anchor pointers in a volatile-observed table inside this')
        lines.append('// externally linked function stops Clang/GCC from dead-stripping them')
        lines.append('// as unused internal-linkage variables.')
        lines.append('int bundleRegistryLinkAnchor() {')
        lines.append('    static char* const kAnchors[] = {')
        for rel, key in anchors:
            lines.append(f'        &::spd::ClassAnchor<{key}ULL>::value,  // {rel}')
        lines.append('    };')
        lines.append('    static char* const* volatile sink = kAnchors;')
        lines.append('    return sink != nullptr')
        lines.append('               ? static_cast<int>(sizeof(kAnchors) / sizeof(kAnchors[0]))')
        lines.append('               : 0;')
        lines.append('}')
    else:
        lines.append('int bundleRegistryLinkAnchor() { return 1; }')
    lines.append('')
    lines.append('}  // namespace gen')
    lines.append('}  // namespace spd')
    lines.append('')
    return '\n'.join(lines)


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(
        description='Generate the Bundlable class registry')
    ap.add_argument('--src', default=str(DEFAULT_JAVA),
                    help='shattered-pixel-dungeon checkout to scan '
                         '(default: ../shattered-pixel-dungeon)')
    ap.add_argument('--check', action='store_true',
                    help='fail if the generated file is out of date')
    ap.add_argument('--quiet', action='store_true', help='less stdout')
    args = ap.parse_args(argv[1:])

    java_root = Path(args.src)
    if not java_root.exists():
        print(f"error: Java tree {java_root} does not exist. Pass --src "
              f"pointing at a shattered-pixel-dungeon checkout.",
              file=sys.stderr)
        return 2

    index, decls, unresolved = scan_java_tree(java_root, not args.quiet)
    bundlable, n_roots, n_inherited = bundlable_closure(index, decls)
    classes = restorable_classes(index, decls, bundlable)
    hand = collect_hand_registered()
    aliases = collect_aliases(java_root, index, decls)

    # Hand-registered C++ names are JVM binary names ('$' for nested classes),
    # exactly what the registry now emits; compare them against the binary
    # spelling of the Java Bundlable set.
    bundlable_binary = {index.decls[fq].binary_name for fq in bundlable}
    missing_hand = sorted(n for n in hand if n not in bundlable_binary)
    if missing_hand:
        print(f"error: hand-registered C++ class(es) do not implement "
              f"Bundlable in the Java tree: {', '.join(missing_hand)}",
              file=sys.stderr)
        return 1

    try:
        text = render(classes, hand, aliases)
    except ValueError as exc:
        print(f'error: {exc}', file=sys.stderr)
        return 1

    if args.check:
        if not OUT.exists():
            print(f"{OUT.relative_to(ROOT)} does not exist; regenerate with "
                  f"`python tools/gen_class_registry.py`", file=sys.stderr)
            return 1
        if OUT.read_text(encoding='utf-8') != text:
            print(f"{OUT.relative_to(ROOT)} is out of date; regenerate with "
                  f"`python tools/gen_class_registry.py`", file=sys.stderr)
            return 1
        n_stub = sum(1 for d in classes if d.binary_name not in hand)
        print(f"class registry up to date: {len(classes)} restorable "
              f"({n_stub} stubs, {len(hand)} hand-registered), "
              f"{len(aliases)} alias(es)")
        return 0

    OUT.parent.mkdir(parents=True, exist_ok=True)
    with OUT.open('w', encoding='utf-8', newline='\n') as f:
        f.write(text)

    if not args.quiet:
        n_abstract = sum(1 for d in decls
                         if d.fqcn in bundlable and d.kind == 'class'
                         and d.abstract)
        print(f'wrote {OUT.relative_to(ROOT)}')
        print(f'  bundlable roots: {n_roots}')
        print(f'  reached via inheritance: {n_inherited}')
        print(f'  restorable (registered): {len(classes)} '
              f'({sum(1 for d in classes if d.binary_name in hand)} by hand, '
              f'{len(hand)} hand names seen)')
        print(f'  abstract bundlable (skipped): {n_abstract}')
        print(f'  aliases: {len(aliases)}')
        if unresolved:
            print(f'  note: {len(unresolved)} super references outside the '
                  f'scanned trees (JDK/libGDX types; not Bundlable)')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
