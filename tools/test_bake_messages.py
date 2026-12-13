"""Fixtures for tools/bake_messages.py.

These pin the parts that decide what ends up in messages_data.generated.cpp:
the libGDX PropertiesUtils state machine (escapes, continuations, duplicate
keys), and the I18NBundle merge order (language on top of the English root,
Indonesian's root-is-_in quirk). Run: python tools/test_bake_messages.py
"""
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))

import bake_messages as bm  # noqa: E402

failures = 0
checks = 0


def check(ok, what):
    global failures, checks
    checks += 1
    if not ok:
        failures += 1
        print(f'FAIL: {what}')


def check_eq(got, want, what):
    check(got == want, f'{what}: got {got!r}, want {want!r}')


def parses(text):
    return bm.parse_properties(text)


def test_basic():
    check_eq(parses('a=1\nb: 2\n'), {'a': '1', 'b': '2'}, 'two separators')
    check_eq(parses('key value\n'), {'key': 'value'}, 'space separator')
    check_eq(parses('  key   value  \n'), {'key': 'value  '},
             'leading space skipped, trailing kept')
    check_eq(parses('k=\n'), {'k': ''}, 'empty value')
    check_eq(parses('k\n'), {'k': ''}, 'bare key')
    check_eq(parses('a=1\r\nb=2\r\n'), {'a': '1', 'b': '2'}, 'CRLF')
    check_eq(parses('a=1\rb=2\r'), {'a': '1', 'b': '2'}, 'CR')


def test_comments():
    check_eq(parses('# comment\n! also\na=1\n'), {'a': '1'}, 'comment lines')
    check_eq(parses('a=1#not a comment\n'), {'a': '1#not a comment'},
             'inline # is not a comment')
    check_eq(parses('a=1\n  # indented comment\nb=2\n'),
             {'a': '1', 'b': '2'}, 'leading whitespace before comment')


def test_continuation():
    check_eq(parses('a=one\\\n    two\n'), {'a': 'onetwo'},
             'backslash-newline continues and skips leading space')
    check_eq(parses('a=one\\\n\\\n  two\n'), {'a': 'onetwo'},
             'several continuations')
    check_eq(parses('a=one\\\r\n  two\n'), {'a': 'onetwo'}, 'CRLF continuation')


def test_escapes():
    check_eq(parses('a=1\\t2\\n3\\r4\\f5\\\\6\\"7\\\'8\n')['a'],
             '1\t2\n3\r4\x0c5\\6"7\'8', 'simple escapes')
    check_eq(parses('a=x\\:y\\=z\n')['a'], 'x:y=z', 'escaped separators')
    check_eq(parses('a\\ b=1\n'), {'a b': '1'}, 'escaped space in key')
    check_eq(parses('a=\\q\n')['a'], 'q', 'unknown escape drops backslash')
    check_eq(parses('a=\\u4e2d\\u6587\n')['a'], '\u4e2d\u6587', 'unicode escapes')
    check_eq(parses('a=\\b\n')['a'], '\x08', 'backspace is accepted (Harmony)')
    check_eq(parses('a=tail' + '\\'), {'a': 'tail\x00'},
             'trailing backslash appends NUL (PropertiesUtils quirk)')
    try:
        parses('a=\\u12\n')
        check(False, 'short unicode escape must raise')
    except ValueError:
        check(True, 'short unicode escape raises')


def test_duplicates():
    check_eq(parses('a=1\na=2\n'), {'a': '2'}, 'duplicate key last wins')
    check_eq(parses('a=1\nb=2\na=3\n'), {'a': '3', 'b': '2'},
             'duplicate key last wins, others kept')


def _write(path: Path, text: str):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding='utf-8')


def test_merge_order():
    bundles = [('ACTORS', 'messages/actors/actors')]
    with tempfile.TemporaryDirectory() as t:
        assets = Path(t)
        _write(assets / 'messages/actors/actors.properties',
               'root.only=root\nshared=root\n')
        _write(assets / 'messages/actors/actors_ru.properties',
               'shared=russian\nru.only=russian\n')
        en = bm.load_language(assets, bundles, 'en')
        check_eq(en[0]['shared'], 'root', 'English reads the root only')
        check('ru.only' not in en[0], 'English does not read _ru')
        ru = bm.load_language(assets, bundles, 'ru')
        check_eq(ru[0]['shared'], 'russian', 'language overrides the root')
        check_eq(ru[0]['root.only'], 'root', 'root keys remain underneath')
        check_eq(ru[0]['ru.only'], 'russian', 'language-only keys are present')

        # Missing language file: the bundle falls back to the English root.
        de = bm.load_language(assets, bundles, 'de')
        check_eq(de[0], en[0], 'missing language file falls back to root')

        # Indonesian hack: <bundle>_in is the ROOT, no English underneath.
        _write(assets / 'messages/actors/actors_in.properties',
               'shared=indonesian\n')
        ind = bm.load_language(assets, bundles, 'in')
        check_eq(ind[0], {'shared': 'indonesian'},
                 'Indonesian reads _in as root, without the English base')


def test_emission_atoms():
    check_eq(bm.c_atom(0x22), '\\"', 'quote escaped')
    check_eq(bm.c_atom(0x5c), '\\\\', 'backslash escaped')
    check_eq(bm.c_atom(0x3f), '\\?', 'question mark escaped (trigraphs)')
    check_eq(bm.c_atom(0x0a), '\\n', 'newline escaped')
    check_eq(bm.c_atom(0xe4), '\\344', 'non-ASCII is fixed-width octal')
    check_eq(bm.c_atom(ord('A')), 'A', 'ASCII passthrough')


def main():
    for name, fn in sorted(globals().items()):
        if name.startswith('test_') and callable(fn):
            fn()
    if failures:
        print(f'{failures} of {checks} checks FAILED')
        return 1
    print(f'bake_messages: all {checks} checks passed')
    return 0


if __name__ == '__main__':
    sys.exit(main())
