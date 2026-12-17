"""Prove tools/check_rng_order.py catches the RNG-order bugs we actually had.

Every BUG fixture below is a shape that exists in the tree (or existed before
wave45 sequenced it): two draws in one C++ expression, where Java's left-to-
right order is the contract and C++ leaves the order unspecified. The clean
fixtures are the exclusions that keep the checker quiet: short-circuit &&/||,
ternary branches (only one runs), braced initializer lists, a draw nested as
another draw's argument, and the statement boundaries (if header vs body,
for header) that are separate full-expressions.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHECKER = ROOT / "tools" / "check_rng_order.py"

REAL_HIT = ("src/game/com/watabou/utils/Random.cpp",
            "const float v = (Float() + Float()) * span / 2.0f;\n")

# (name, relative path, file contents, expected exit, substring in output)
CASES = [
    # --- hazards ---------------------------------------------------------
    ("BUG: arithmetic operands",
     "src/a.cpp",
     "int x = Random::Int(3) + Random::Int(4) * w;\n", 1, "Int then Int"),
    ("BUG: sibling call arguments",
     "src/b.cpp",
     "speed.polar(Random::Float(pi), Random::Float(128));\n", 1,
     "Float then Float"),
    ("BUG: pre-wave45 Patch::generate",
     "src/c.cpp",
     "cell = wrapAdd(Random::Int(1, w - 1), wrapMul(Random::Int(1, h - 1), w));\n",
     1, "Int then Int"),
    ("BUG: assignment LHS vs RHS",
     "src/d.cpp",
     "arr[Random::Int(3)] = Random::Int(4);\n", 1, "Int then Int"),
    ("BUG: nested draw call arguments",
     "src/e.cpp",
     "int v = Random::Int(Random::Int(3), Random::Int(4));\n", 1,
     "Int then Int"),
    ("BUG: multi-line expression",
     "src/f.cpp",
     "float angle = -PointF::PI * Random::Float(0.3f, 0.7f)\n"
     "              + Random::Float(48, 96);\n", 1, "Float then Float"),
    ("BUG: unqualified draws inside Random's own impl",
     REAL_HIT[0], REAL_HIT[1], 1, "Float then Float"),
    ("BUG: header files are scanned too",
     "src/g.h",
     "inline int f() { return Random::Int(2) * Random::Int(5); }\n", 1,
     "Int then Int"),

    # --- clean shapes ----------------------------------------------------
    ("clean: draws hoisted into locals",
     "src/h.cpp",
     "const int a = Random::Int(3);\nconst int b = Random::Int(4);\n"
     "int x = a + b * w;\n", 0, None),
    ("clean: && short-circuits left to right",
     "src/i.cpp",
     "if (Random::Int(3) == 0 && Random::Int(8) > n) { }\n", 0, None),
    ("clean: || short-circuits left to right",
     "src/j.cpp",
     "while (x || (solid && Random::Int(2) == 0) || Random::Int(2) == 0) { }\n",
     0, None),
    ("clean: ternary branches are exclusive",
     "src/k.cpp",
     "acc.set(index % 2 == 0 ? Random::Float(-512, -256)\n"
     "                      : Random::Float(+256, +512), 0);\n", 0, None),
    ("clean: braced initializer list is ordered",
     "src/l.cpp",
     "int v[] = {Random::Int(3), Random::Int(4)};\n", 0, None),
    ("clean: inner draw is an argument of the outer draw",
     "src/m.cpp",
     "int v = Random::Int(Random::Int(5));\n", 0, None),
    ("clean: single draw plus arithmetic",
     "src/n.cpp",
     "abilityToUse = Random::Int(2) * 2;\n", 0, None),
    ("clean: if header and body are separate full-expressions",
     "src/o.cpp",
     "if (Random::Int(2) == 0) {\n    x = Random::Int(5);\n}\n", 0, None),
    ("clean: for header parts are separate full-expressions",
     "src/p.cpp",
     "for (int i = Random::Int(3); i < Random::Int(4); i++) { }\n", 0, None),
    ("clean: draws in comments and strings are ignored",
     "src/q.cpp",
     "// Random::Int(3) + Random::Int(4)\n"
     'const char* s = "Random::Int(3) + Random::Int(4)";\n', 0, None),
    ("clean: suppression marker",
     "src/r.cpp",
     "int x = Random::Int(3) + Random::Int(4);  // rng-order: ok\n", 0, None),
    ("clean: draws in different statements",
     "src/s.cpp",
     "x = Random::Int(3);\ny = Random::Int(4);\n", 0, None),
]


def main() -> int:
    failures = 0
    for name, rel, content, want_exit, want_text in CASES:
        with tempfile.TemporaryDirectory() as t:
            tmp = Path(t) / "repo"
            target = tmp / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(content, encoding="utf-8")
            r = subprocess.run([sys.executable, str(CHECKER), str(tmp)],
                               capture_output=True, text=True)
            out = r.stdout + r.stderr
            ok = r.returncode == want_exit and (
                want_text is None or want_text in out)
            print(f"{'PASS' if ok else 'FAIL'}  {name}")
            if not ok:
                failures += 1
                print(f"      exit={r.returncode} want={want_exit}")
                print("      " + out.strip().replace("\n", "\n      ")[:400])

    print()
    if failures:
        print(f"{failures} case(s) failed")
        return 1
    print(f"all {len(CASES)} RNG-order cases behaved as expected")
    return 0


if __name__ == "__main__":
    sys.exit(main())
