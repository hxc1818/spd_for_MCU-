#!/usr/bin/env python3
"""Bake the game's message bundles (.properties) into committed C++ source.

Why this exists
    com.shatteredpixel.shatteredpixeldungeon.messages.Messages resolves every
    user-visible string through nine libGDX I18NBundles (Assets.Messages:
    actors, items, journal, levels, misc, plants, scenes, ui, windows). The
    C++ port cannot read .properties files off a filesystem at runtime (the
    RP2350 has no filesystem at game-text time and no Java), so the merged
    bundles are baked into one generated, committed translation unit that the
    rest of the game links against. The whole port must build from a checkout
    with no Java tree present, which is why the output is versioned source,
    same policy as the class registry (tools/README.md).

Parser fidelity
    The .properties syntax is parsed by the same state machine libGDX 1.14.2
    uses (com.badlogic.gdx.utils.PropertiesUtils.load, a port of Harmony's
    java.util.Properties): comment lines only at the start of a logical line,
    backslash line continuations that skip the continuation's leading
    whitespace, escapes \\t \\n \\f \\r \\\\ \\" \\' \\b \\uXXXX (unknown
    escapes drop the backslash), and duplicate-key LAST WINS (ObjectMap.put
    overwrites). Two documented quirks are reproduced bit for bit:
      * \\b is the backspace character (Harmony accepts it; OpenJDK's
        java.util.Properties does not -- irrelevant here, the data has none).
      * a file ending inside an escape appends "\\u0000" to the value
        (PropertiesUtils' own trailing-backslash behaviour).
    The machine runs on UTF-16 code units, exactly like the Java original, so
    \\uXXXX escapes yield the same strings Java would build; the decoded
    units are then emitted as UTF-8 (lone surrogates as WTF-8, matching
    spd::String). All 216 bundle files in the reference tree are UTF-8
    without BOM; a BOM would be parsed as U+FEFF content by Java too, so it is
    an error here rather than being silently swallowed.

Merge order (what "the same as Java" means here)
    Messages.setup() calls I18NBundle.createBundle(file, locale) for each of
    the nine bundles. createBundle walks the candidate chain
    [Locale(lang), Locale.ROOT] and puts the language file ON TOP of the root
    file, so a language table is: root .properties, overridden by
    _<code>.properties. Lookups then scan the nine merged bundles in
    Assets.Messages order (getFromBundle). Two special cases are mirrored:
      * English is requested as Locale.ROOT and reads ONLY the root
        <bundle>.properties.
      * Indonesian is requested as createBundle("<bundle>_in", "in"): the
        language-candidate file <bundle>_in_in.properties does not exist, so
        the ROOT candidate -- <bundle>_in.properties -- IS the base bundle.
        The English root file is NOT underneath it, exactly like Java.
    The runtime side of that order lives in Messages.cpp; this script bakes
    one merged, key-sorted table per (language, bundle) pair.

Determinism
    Sorted output, no timestamps, fixed formatting, PYTHONHASHSEED-proof
    (no set/dict iteration leaks into the output). Running it twice is a
    no-op. `--check` regenerates in memory and diffs against the committed
    file, for CI.

Usage
    python tools/bake_messages.py [--src JAVA_TREE] [--lang en,ru,...]
                                 [--check] [--quiet]

    --src   shattered-pixel-dungeon checkout (default: ../shattered-pixel-
            dungeon, override with the SPD_SRC environment variable).
    --lang  comma-separated language codes to bake, in Languages.java
            spelling (default: en). English is always baked first because
            non-baked languages fall back to its tables at runtime.
    --check fail if the committed generated file is out of date.

    The Java tree is read only; this script never writes outside the repo.
"""
from __future__ import annotations

import argparse
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT_REL = ('src/game/com/shatteredpixel/shatteredpixeldungeon/messages/'
           'messages_data.generated.cpp')
OUT = ROOT / OUT_REL
DEFAULT_JAVA = ROOT.parent / 'shattered-pixel-dungeon'

MAX_LIT_BYTES = 16000   # per emitted string literal piece (MSVC-safe: <64K)

# ---------------------------------------------------------------------------
# Java tree scanning: language list and bundle list, so the baked ordinals
# can never drift from the Java sources they describe.
# ---------------------------------------------------------------------------

LANG_RE = re.compile(
    r'^\s*([A-Z][A-Z0-9_]*)\s*\(\s*"((?:[^"\\]|\\.)*)"\s*,\s*'
    r'"([a-z][a-z\-]*)"\s*,\s*Status\.(\w+)\s*,')


def parse_languages(java_root: Path) -> list[dict]:
    """The Languages enum: [{name, native, code, status}] in declaration
    order. Declaration order IS the C++ enum order (Languages.h), which the
    generated tables index by."""
    path = (java_root / 'core/src/main/java/com/shatteredpixel/'
            'shatteredpixeldungeon/messages/Languages.java')
    try:
        text = path.read_text(encoding='utf-8')
    except OSError as exc:
        print(f'error: cannot read {path}: {exc}', file=sys.stderr)
        sys.exit(2)
    langs: list[dict] = []
    in_enum = False
    for line in text.split('\n'):
        stripped = line.strip()
        if stripped.startswith('public enum Languages'):
            in_enum = True
            continue
        if not in_enum:
            continue
        if stripped.startswith('//') or not stripped:
            continue  # the FINNISH/CATALAN/... entries are commented out
        if stripped.startswith('};') or stripped.startswith('public enum'):
            break
        m = LANG_RE.match(line)
        if not m:
            # The enum's helper methods and Status sub-enum live after the
            # constant list; anything unparsable there ends the scan.
            if langs:
                break
            print(f'error: unparsable Languages.java line: {line!r}',
                  file=sys.stderr)
            sys.exit(2)
        langs.append({'name': m.group(1), 'native': m.group(2),
                      'code': m.group(3), 'status': m.group(4)})
    if not langs:
        print('error: no languages parsed from Languages.java',
              file=sys.stderr)
        sys.exit(2)
    return langs


def parse_bundles(java_root: Path) -> list[tuple[str, str]]:
    """The nine bundle names in prop_files order, each mapped to its asset
    path, straight out of Messages.java + Assets.java."""
    msgs_path = (java_root / 'core/src/main/java/com/shatteredpixel/'
                 'shatteredpixeldungeon/messages/Messages.java')
    assets_path = (java_root / 'core/src/main/java/com/shatteredpixel/'
                   'shatteredpixeldungeon/Assets.java')
    try:
        msgs = msgs_path.read_text(encoding='utf-8')
        assets = assets_path.read_text(encoding='utf-8')
    except OSError as exc:
        print(f'error: cannot read Messages.java/Assets.java: {exc}',
              file=sys.stderr)
        sys.exit(2)

    m = re.search(r'prop_files\s*=\s*new String\[\]\{(.*?)\};', msgs, re.S)
    if not m:
        print('error: prop_files array not found in Messages.java',
              file=sys.stderr)
        sys.exit(2)
    order = re.findall(r'Assets\.Messages\.(\w+)', m.group(1))

    consts = dict(re.findall(
        r'public static final String (\w+)\s*=\s*"(messages/[\w/]+)"\s*;',
        assets))

    bundles = []
    for name in order:
        if name not in consts:
            print(f'error: Assets.Messages.{name} not found in Assets.java',
                  file=sys.stderr)
            sys.exit(2)
        bundles.append((name, consts[name]))
    if len(bundles) != 9:
        print(f'error: expected 9 message bundles, got {len(bundles)}',
              file=sys.stderr)
        sys.exit(2)
    return bundles


# ---------------------------------------------------------------------------
# The PropertiesUtils.load state machine (libGDX 1.14.2), operating on
# UTF-16 code units exactly like the Java original.
# ---------------------------------------------------------------------------

_NONE, _SLASH, _UNICODE, _CONTINUE, _KEY_DONE, _IGNORE = range(6)
_SPACES = (0x09, 0x0a, 0x0c, 0x0d, 0x20)   # Character.isSpace(char)


def utf16_units(text: str) -> list[int]:
    """A Java char[] view of the decoded file text."""
    raw = text.encode('utf-16-le', errors='surrogatepass')
    return [raw[i] | (raw[i + 1] << 8) for i in range(0, len(raw), 2)]


def units_to_text(units: list[int]) -> str:
    raw = b''.join(u.to_bytes(2, 'little') for u in units)
    return raw.decode('utf-16-le', errors='surrogatepass')


def hex_digit(u: int) -> int:
    """Character.digit(char, 16): -1 when the unit is not a hex digit."""
    c = chr(u)
    if c.isdigit() and u < 0x80:
        return u - 0x30
    if 'a' <= c <= 'f':
        return u - ord('a') + 10
    if 'A' <= c <= 'F':
        return u - ord('A') + 10
    return -1


def parse_properties(text: str) -> dict[str, str]:
    """Port of PropertiesUtils.load(): {key: value}, duplicate key LAST
    WINS (ObjectMap.put overwrites). Raises ValueError on a malformed
    \\uXXXX escape, exactly like the IllegalArgumentException in Java."""
    units = utf16_units(text)
    props: dict[str, str] = {}
    mode = _NONE
    unicode_val = 0
    count = 0
    buf: list[int] = []
    offset = 0
    key_length = -1
    first_char = True
    pos = 0
    n = len(units)

    def emit() -> None:
        nonlocal key_length, offset
        if offset > 0 or (offset == 0 and key_length == 0):
            if key_length == -1:
                key_length = offset
            temp = units_to_text(buf[:offset])
            props[temp[:key_length]] = temp[key_length:]
        key_length = -1
        offset = 0

    while True:
        if pos >= n:
            int_val = -1
        else:
            int_val = units[pos]
            pos += 1
        if int_val == -1:
            break
        next_char = int_val

        if offset == len(buf):
            buf.append(0)
        if mode == _UNICODE:
            digit = hex_digit(next_char)
            if digit >= 0:
                unicode_val = (unicode_val << 4) + digit
                count += 1
                if count < 4:
                    continue
            elif count <= 4:
                raise ValueError('Invalid Unicode sequence: illegal character')
            mode = _NONE
            buf[offset] = unicode_val & 0xFFFF
            offset += 1
            if next_char != 0x0a:
                continue
            next_char = 0x0a
        if mode == _SLASH:
            mode = _NONE
            if next_char == 0x0d:
                mode = _CONTINUE
                continue
            if next_char == 0x0a:
                mode = _IGNORE
                continue
            if next_char == ord('b'):
                next_char = 0x08
            elif next_char == ord('f'):
                next_char = 0x0c
            elif next_char == ord('n'):
                next_char = 0x0a
            elif next_char == ord('r'):
                next_char = 0x0d
            elif next_char == ord('t'):
                next_char = 0x09
            elif next_char == ord('u'):
                mode = _UNICODE
                unicode_val = count = 0
                continue
            # any other char: backslash dropped, char kept verbatim
        else:
            if next_char in (ord('#'), ord('!')):
                if first_char:
                    while True:
                        if pos >= n:
                            int_val = -1
                        else:
                            int_val = units[pos]
                            pos += 1
                        if int_val == -1:
                            break
                        if int_val in (0x0d, 0x0a):
                            break
                    continue
            if next_char == 0x0a:
                if mode == _CONTINUE:
                    mode = _IGNORE
                    continue
                # fall through to the \r case
                pass
            if next_char == 0x0a or next_char == 0x0d:
                mode = _NONE
                first_char = True
                emit()
                continue
            if next_char == 0x5c:   # backslash
                if mode == _KEY_DONE:
                    key_length = offset
                mode = _SLASH
                continue
            if next_char in (ord(':'), ord('=')):
                if key_length == -1:
                    mode = _NONE
                    key_length = offset
                    continue
            if next_char in _SPACES:
                if mode == _CONTINUE:
                    mode = _IGNORE
                if offset == 0 or offset == key_length or mode == _IGNORE:
                    continue
                if key_length == -1:
                    mode = _KEY_DONE
                    continue
            if mode == _IGNORE or mode == _CONTINUE:
                mode = _NONE
        first_char = False
        if mode == _KEY_DONE:
            key_length = offset
            mode = _NONE
        buf[offset] = next_char
        offset += 1

    if mode == _UNICODE and count <= 4:
        raise ValueError('Invalid Unicode sequence: expected format \\uxxxx')
    if key_length == -1 and offset > 0:
        key_length = offset
    if key_length >= 0:
        temp = units_to_text(buf[:offset])
        key = temp[:key_length]
        value = temp[key_length:]
        if mode == _SLASH:
            value += '\x00'   # PropertiesUtils' trailing-backslash quirk
        props[key] = value
    return props


def read_properties(path: Path) -> dict[str, str]:
    raw = path.read_bytes()
    if raw.startswith(b'\xef\xbb\xbf'):
        raise ValueError(f'{path.name}: UTF-8 BOM present; the Java reader '
                         f'would parse it as content. Fix the source file.')
    text = raw.decode('utf-8')   # libGDX reads bundles as UTF-8, no BOM
    return parse_properties(text)


# ---------------------------------------------------------------------------
# Bundle loading / merging
# ---------------------------------------------------------------------------

def load_language(assets: Path, bundles: list[tuple[str, str]],
                  code: str) -> list[dict[str, str]]:
    """One merged table per bundle, in bundle order (see module docstring
    for the merge semantics and the two special cases)."""
    merged: list[dict[str, str]] = []
    for _name, rel in bundles:
        base = read_properties(assets / (rel + '.properties'))
        if code == 'en':
            merged.append(base)
            continue
        lang_file = assets / f'{rel}_{code}.properties'
        if code == 'in':
            # Indonesian quirk: the ROOT bundle is the _in file; no English
            # underneath. A missing _in file would make Java fall back to
            # the English root via createBundleImpl's fallback loop.
            if lang_file.exists():
                merged.append(read_properties(lang_file))
            else:
                merged.append(base)
            continue
        if lang_file.exists():
            table = dict(base)
            table.update(read_properties(lang_file))   # language on top
            merged.append(table)
        else:
            merged.append(base)   # bundle falls back to the English root
    return merged


# ---------------------------------------------------------------------------
# C++ emission
# ---------------------------------------------------------------------------

def c_atom(b: int) -> str:
    """One blob byte as a C++ literal fragment. Non-ASCII bytes are octal
    escaped so the generated file is pure ASCII -- immune to source-encoding
    differences between clang/gcc/MSVC. Octal is fixed-width, so a following
    digit can never be absorbed into the escape."""
    if (b == 0x22):
        return '\\"'
    if b == 0x5c:
        return '\\\\'
    if b == 0x3f:
        # C++ trigraphs: "??<" etc. were removed in C++17 but clang still
        # warns on every "??" pair inside a literal. \? is a legal escape.
        return '\\?'
    if b == 0x0a:
        return '\\n'
    if b == 0x0d:
        return '\\r'
    if b == 0x09:
        return '\\t'
    if 0x20 <= b < 0x7f:
        return chr(b)
    return '\\%03o' % b


def emit_blob(blob: bytes, ident: str) -> list[str]:
    lines = [f'static const char {ident}[] =']
    chunk: list[str] = []
    size = 0
    for b in blob:
        atom = c_atom(b)
        chunk.append(atom)
        size += 1
        if size >= MAX_LIT_BYTES:
            lines.append('\t"' + ''.join(chunk) + '"')
            chunk = []
            size = 0
    if chunk or not any('\t"' in ln for ln in lines):
        lines.append('\t"' + ''.join(chunk) + '"')
    lines[-1] += ';'
    return lines


def render(order: list[dict], data: dict[int, list[dict[str, str]]],
           bundles: list[tuple[str, str]]) -> str:
    out: list[str] = []
    w = out.append

    w('// GENERATED by tools/bake_messages.py -- DO NOT EDIT BY HAND.')
    w('//')
    w('// The message bundles for the text layer (Messages.cpp): one merged,')
    w('// key-sorted table per (language, Assets.Messages bundle).')
    w('//')
    w('//   * Regenerate:  python tools/bake_messages.py')
    w('//   * CI check:    python tools/bake_messages.py --check')
    w('//   * More langs:  python tools/bake_messages.py --lang en,ru,...')
    w('//')
    w('// Source and merge order (must match Messages.java + libGDX')
    w('// I18NBundle): core/src/main/assets/messages/<b>/<b>[_<code>]')
    w('// .properties, language entries overriding the English root, then')
    w('// the nine bundles scanned in Assets.Messages order. English reads')
    w('// the root file only; Indonesian (code "in") reads the _in file as')
    w('// its root, with NO English base underneath, exactly like the Java')
    w('// createBundle("<bundle>_in", "in") hack.')
    w('//')
    w('// Values are stored as offsets into one blob per language; every byte')
    w('// outside printable ASCII is octal-escaped, so this file is pure')
    w('// ASCII regardless of the values it carries. Sorted strictly by key')
    w('// bytes; tests/messages pins that plus the contiguity of the layout.')
    w('//')
    w('// A language that was not baked resolves to the English tables at')
    w('// runtime (Messages.cpp) -- the game builds and runs')
    w('// without ever regenerating this file.')
    w('')
    w('#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/'
      'MessagesData.h"')
    w('')
    w('#include <cstdint>')
    w('#include <cstring>')
    w('')
    w('namespace spd {')
    w('namespace game {')
    w('namespace com {')
    w('namespace shatteredpixel {')
    w('namespace shatteredpixeldungeon {')
    w('namespace messages {')
    w('namespace messagesdata {')
    w('namespace {')
    w('')

    for lang in order:
        idx = lang['ordinal']
        tables = data[idx]
        # blob: every key immediately followed by its value, entries in
        # sorted order -- the contiguity the test pins.
        blob = bytearray()
        for bi, table in enumerate(tables):
            rows = []
            for key in sorted(table.keys()):
                value = table[key]
                kb = key.encode('utf-8', errors='surrogatepass')
                vb = value.encode('utf-8', errors='surrogatepass')
                koff = len(blob)
                blob += kb
                voff = len(blob)
                blob += vb
                rows.append((koff, len(kb), voff, len(vb)))
            bname = bundles[bi][0]
            w(f'// language {idx} ({lang["code"]}), bundle {bi} '
              f'({bname}): {len(rows)} entries')
            w(f'static const Entry kEntries{idx}_{bi}[] = {{')
            for row in rows:
                w('\t{%d, %d, %d, %d},' % row)
            w('};')
            w('')
        w(f'// language {idx} ({lang["code"]}): {len(blob)} bytes of text, '
          f'{sum(len(t) for t in tables)} entries')
        out.extend(emit_blob(bytes(blob), f'kBlob{idx}'))
        w('')
        w(f'static const Table kTables{idx}[] = {{')
        for bi in range(len(bundles)):
            w(f'\t{{kEntries{idx}_{bi}, {len(tables[bi])}, kBlob{idx}}},')
        w('};')
        w('')

    w('}  // namespace')
    w('')
    w('// Baked languages in Languages.java declaration order. English is')
    w('// always entry 0 (the bake tool forces it), the fallback below.')
    w('int languageCount() { return %d; }' % len(order))
    w('')
    w('const char* languageCode(int index) {')
    w('\tswitch (index) {')
    for i, lang in enumerate(order):
        w(f'\t\tcase {i}: return "{lang["code"]}";  // ordinal {lang["ordinal"]}')
    w('\t\tdefault: return nullptr;')
    w('\t}')
    w('}')
    w('')
    w('int languageIndex(const char* code) {')
    w('\tif (code == nullptr) return -1;')
    for i, lang in enumerate(order):
        w(f'\tif (std::strcmp(code, "{lang["code"]}") == 0) return {i};')
    w('\treturn -1;')
    w('}')
    w('')
    w('Table tableFor(int language, int bundle) {')
    w('\tif (bundle < 0 || bundle >= BUNDLE_COUNT) {')
    w('\t\treturn Table{nullptr, 0, nullptr};')
    w('\t}')
    w('\tswitch (language) {')
    for i, lang in enumerate(order[1:], start=1):
        w(f'\t\tcase {i}:  // {lang["code"]}')
        w(f'\t\t\treturn kTables{lang["ordinal"]}[bundle];')
    w('\t\tcase 0:  // en')
    w('\t\tdefault:  // not baked: English tables (see file header)')
    w(f'\t\t\treturn kTables{order[0]["ordinal"]}[bundle];')
    w('\t}')
    w('}')
    w('')
    w('// Referenced from Messages.cpp so this object file is always linked,')
    w('// the same trick the class registry uses (its file comment).')
    w('int linkAnchor() { return 1; }')
    w('')
    w('}  // namespace messagesdata')
    w('}  // namespace messages')
    w('}  // namespace shatteredpixeldungeon')
    w('}  // namespace shatteredpixel')
    w('}  // namespace com')
    w('}  // namespace game')
    w('}  // namespace spd')
    w('')
    return '\n'.join(out)


# ---------------------------------------------------------------------------
# entry point
# ---------------------------------------------------------------------------

def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(
        description='Bake the message bundles into committed C++ source')
    ap.add_argument('--src', default=os.environ.get(
        'SPD_SRC', str(DEFAULT_JAVA)),
        help='shattered-pixel-dungeon checkout (default: ../'
             'shattered-pixel-dungeon or $SPD_SRC)')
    ap.add_argument('--lang', default='en',
                    help='comma-separated language codes to bake '
                         '(default: en)')
    ap.add_argument('--check', action='store_true',
                    help='fail if the generated file is out of date')
    ap.add_argument('--quiet', action='store_true', help='less stdout')
    args = ap.parse_args(argv[1:])

    java_root = Path(args.src)
    if not java_root.exists():
        print(f'error: Java tree {java_root} does not exist. Pass --src '
              f'pointing at a shattered-pixel-dungeon checkout.',
              file=sys.stderr)
        return 2

    langs = parse_languages(java_root)
    by_code = {l['code']: l for l in langs}
    codes = [c.strip() for c in args.lang.split(',') if c.strip()]
    if not codes or codes[0] != 'en':
        # English is the fallback data for every non-baked language, so it
        # must always be present in the file.
        codes = ['en'] + [c for c in codes if c != 'en']
    for c in codes:
        if c not in by_code:
            known = ', '.join(l['code'] for l in langs)
            print(f'error: unknown language code {c!r} (Languages.java '
                  f'has: {known})', file=sys.stderr)
            return 2

    bundles = parse_bundles(java_root)
    assets = java_root / 'core/src/main/assets'

    order = []
    data: dict[int, list[dict[str, str]]] = {}
    in_bytes = 0
    for c in codes:
        lang = dict(by_code[c])
        lang['ordinal'] = langs.index(by_code[c])
        order.append(lang)
        data[lang['ordinal']] = load_language(assets, bundles, c)
        for _name, rel in bundles:
            p = assets / (rel + '.properties')
            in_bytes += p.stat().st_size
            pl = assets / f'{rel}_{c}.properties'
            if c != 'en' and pl.exists():
                in_bytes += pl.stat().st_size

    text = render(order, data, bundles)

    if args.check:
        if not OUT.exists():
            print(f'{OUT_REL} does not exist; regenerate with '
                  f'`python tools/bake_messages.py`', file=sys.stderr)
            return 1
        if OUT.read_text(encoding='utf-8') != text:
            print(f'{OUT_REL} is out of date; regenerate with '
                  f'`python tools/bake_messages.py`', file=sys.stderr)
            return 1
        entries = sum(len(t) for tables in data.values() for t in tables)
        print(f'messages data up to date: {len(codes)} language(s), '
              f'{entries} entries, {OUT.stat().st_size} bytes')
        return 0

    OUT.parent.mkdir(parents=True, exist_ok=True)
    tmp = OUT.with_suffix('.cpp.tmp')
    tmp.write_text(text, encoding='utf-8', newline='\n')
    os.replace(tmp, OUT)

    if not args.quiet:
        entries = sum(len(t) for tables in data.values() for t in tables)
        blob = sum(len(v.encode('utf-8', errors='surrogatepass'))
                   for tables in data.values()
                   for t in tables for v in t.values())
        print(f'wrote {OUT_REL}')
        print(f'  languages baked: {", ".join(codes)}')
        print(f'  bundles: {len(bundles)} ({", ".join(n for n, _ in bundles)})')
        print(f'  entries: {entries}')
        print(f'  input .properties: {in_bytes} bytes')
        print(f'  text stored: {blob} bytes')
        print(f'  generated source: {OUT.stat().st_size} bytes')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
