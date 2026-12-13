# Porting policy

How new Java code gets translated, and specifically how the large repetitive
content families are handled.

## Hand-port the logic, generate the content

The Java tree has ~1300 files, but it is not 1300 independent designs. A small
core (`Bundle`, `Actor`, `Char`, `Level`, `Dungeon`, ...) carries almost all of
the behaviour, and then hundreds of classes are near-identical: items (weapons,
armour, wands, seeds, potions, food, scrolls), mobs, and rooms. Hand-translating
that tail is slow, error-prone, and cannot be reviewed meaningfully: every diff
looks the same, so a real mistake hides in the noise.

The rule for the content families is therefore:

1. **Pilot by hand.** Pick a handful of representative classes (e.g. one melee
   weapon, one wand, one stackable item; one melee mob, one ranged mob; one
   standard room, one special room). Port them completely, with tests, and make
   the base classes (`Item`, `KindofMob`, `Room`) carry the shared behaviour.
2. **Extract the pattern.** Record what is mechanical (field lists, bundle
   keys, `kindof`, spawn tables, price/level formulas, registration) and what
   is not (unique behaviour overrides, one-off special cases).
3. **Write the converter.** A Python tool under `tools/` that reads the Java
   source and emits C++ for the mechanical part, following the same rules as
   `tools/gen_class_registry.py`: deterministic output, a `--check` mode, and
   no network access. The generated file is committed.
4. **Review the generated output, not just the tool.** A converter that emits
   plausible-looking wrong code is worse than no converter. Golden tests
   against the Java reference (tiny Java programs that print values, plus
   `Bundle` fixtures) are how "plausible" is checked.
5. **Hand-write only the exceptions.** Anything the converter cannot express
   stays hand-written next to the generated block, clearly marked, so
   regeneration never silently deletes it.

## Why not translate everything by hand

- Review cost is superlinear in near-duplicate diffs; genuine errors get
  rubber-stamped.
- A single missing `Bundle` key or a changed default breaks save compatibility
  and is invisible in a code read-through.
- The Java source is the oracle. Mechanical translation plus golden comparison
  is the only affordable way to keep parity across hundreds of classes.

## Why not generate everything

Generated code cannot invent semantics. The base classes, the buff/effect
interactions and the odd one-off overrides must be understood first, or the
generator just reproduces a misreading hundreds of times. Hence: pilot, then
generate.

## Applies to

| Family | Hand-port first | Then generate |
| --- | --- | --- |
| Items | `Item`, one weapon, one armour, one wand, one potion/seed | Remaining item classes and their registration |
| Mobs | `Mob`, `Char` subclass basics, one melee and one ranged mob | Remaining mob classes, spawn tables |
| Rooms | `Room`, `StandardRoom`, one special room | Remaining room layouts |

Core systems (`Level`, `Dungeon`, `PathFinder`, `Actor`, `Bundle`, UI/HAL) are
always hand-ported and never generated.
