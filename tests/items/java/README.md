# Generated item families -- Java golden harness

Eight goldens, each written by the **real Java classes** compiled straight
from the read-only reference tree:

| golden | C++ test | pins |
|---|---|---|
| `tests/items/weapon_golden.txt` | `tests/items/test_generated_weapons.cpp` | tier, min/max, STRReq, value, name key/text of the 8 generated melee weapons |
| `tests/items/armor_golden.txt` | `tests/items/test_generated_armor.cpp` | tier (from `super(tier)`), DRMin/DRMax, STRReq, value, name of the 4 generated armour pieces |
| `tests/items/plant_golden.txt` | `tests/items/test_generated_plants.cpp` | outer image + seed class; seed bones/stackable/value/energyVal/name/desc of the 9 generated plants and their nested seeds |
| `tests/items/potion_golden.txt` | `tests/items/test_generated_potions.cpp` | stackable/bones/unique/talent factors, unknown + real name, value/energyVal of the 10 generated potions |
| `tests/items/scroll_golden.txt` | `tests/items/test_generated_scrolls.cpp` | stackable/bones/unique/talent factors, unknown + real name, value/energyVal of the 4 generated scrolls |
| `tests/items/wand_golden.txt` | `tests/items/test_generated_wands.cpp` | max/current charges, collision bitmask, value at +0/+3/cursed, min/max of the 4 generated wands |
| `tests/items/ring_golden.txt` | `tests/items/test_generated_rings.cpp` | nested buff class, value + solo bonus at +0/+3/cursed, name of the 8 generated rings |
| `tests/items/food_golden.txt` | `tests/items/test_generated_food.cpp` | stackable/bones/unique, energy, value, name of the 4 generated food items |

The base chain is always a stub whose formulas are copied verbatim from the
real sources (each is marked with its origin): `MeleeWeapon` for weapons,
`Armor` for armour, `Plant`/`Plant.Seed` for plants, `Potion` for potions,
`Scroll` for scrolls, `Wand`/`DamageWand` for wands, `Ring` for rings and
`Food` for food. The other stubs only satisfy imports (`Hero`, `Mob`,
`ItemSpriteSheet`, `Assets`, buffs, effects, ...). Names and descriptions come
from the real `items.properties` and `plants.properties` through a
reproduction of `Messages.get`'s key rule, so the goldens pin the message keys
as well.

For potions and scrolls the harness calls `anonymize()` before reading the real
name and price: that is the game's own path to `isKnown() == true` when no
`ItemStatusHandler` is present, so the subclass formulas are the real ones and
the unknown colour/rune name is captured first. Rings do the same (the unknown
name is the gem text); wands and food are always known.

This directory is manual machinery, like `tests/messages/java`: it needs a JDK
and the shattered-pixel-dungeon checkout, which CI does not assume.
Regeneration is rare -- only when the Java tree or the generator changes.

## What is committed here

| file | role |
|---|---|
| `com/goldenitems/GenItemGolden.java` | instantiates the 8 real weapons, writes `../weapon_golden.txt` |
| `com/goldenitems/GenArmorGolden.java` | instantiates the 4 real armour pieces, writes `../armor_golden.txt` |
| `com/goldenitems/GenPlantGolden.java` | instantiates the 9 real plants and their seeds, writes `../plant_golden.txt` |
| `com/goldenitems/GenPotionGolden.java` | instantiates the 10 real potions, writes `../potion_golden.txt` |
| `com/goldenitems/GenScrollGolden.java` | instantiates the 4 real scrolls, writes `../scroll_golden.txt` |
| `com/goldenitems/GenWandGolden.java` | instantiates the 4 real wands, writes `../wand_golden.txt` |
| `com/goldenitems/GenRingGolden.java` | instantiates the 8 real rings, writes `../ring_golden.txt` |
| `com/goldenitems/GenFoodGolden.java` | instantiates the 4 real food items, writes `../food_golden.txt` |
| `com/.../items/weapon/melee/MeleeWeapon.java` | weapon base stub; formulas copied verbatim |
| `com/.../items/armor/Armor.java` | armour base stub; formulas copied verbatim |
| `com/.../plants/Plant.java` | plant base stub, incl. the nested Seed |
| `com/.../items/potions/Potion.java` | potion base stub; formulas copied verbatim |
| `com/.../items/scrolls/Scroll.java` | scroll base stub; formulas copied verbatim |
| `com/.../items/wands/Wand.java`, `DamageWand.java` | wand base stubs; formulas copied verbatim |
| `com/.../items/rings/Ring.java` | ring base stub; formulas copied verbatim |
| `com/.../items/food/Food.java` | food base stub; formulas copied verbatim |
| `com/.../messages/Messages.java` | reproduces the real `get(Class, key)` lookup over `java.util.Properties` |
| everything else under `com/...` | minimal stubs for the imports the real classes touch |

## Regenerating the golden files

Prerequisite: a JDK 21 (`javac` on PATH). From the repo root (`JAVA_TREE` =
the shattered-pixel-dungeon checkout; in the canonical layout it is the
sibling `../shattered-pixel-dungeon`):

```sh
JAVA_TREE=../shattered-pixel-dungeon
J="$JAVA_TREE/core/src/main/java/com/shatteredpixel/shatteredpixeldungeon"
OUT=build/item-golden-classes
```

Compile the stubs, the one golden generator you need and the real classes it
instantiates (`javac` refuses the other `Gen*Golden.java` files when their real
classes are absent, so filter them out and add yours back):

```sh
javac -encoding UTF-8 -d "$OUT" \
  $(find tests/items/java -name '*.java' ! -name 'Gen*Golden.java') \
  tests/items/java/com/goldenitems/GenFoodGolden.java \
  "$J/items/food/ChargrilledMeat.java" \
  "$J/items/food/FrozenCarpaccio.java" \
  "$J/items/food/PhantomMeat.java" \
  "$J/items/food/SmallRation.java"

java -cp "$OUT" GenFoodGolden "$JAVA_TREE" tests/items/food_golden.txt
```

The real-class lists for the goldens added in this batch:

* wands: `WandOfCorrosion`, `WandOfDisintegration`, `WandOfFrost`,
  `WandOfPrismaticLight` (generator `GenWandGolden`);
* rings: `RingOfAccuracy`, `RingOfArcana`, `RingOfEnergy`, `RingOfEvasion`,
  `RingOfFuror`, `RingOfHaste`, `RingOfSharpshooting`, `RingOfTenacity`
  (generator `GenRingGolden`);
* food: `ChargrilledMeat`, `FrozenCarpaccio`, `PhantomMeat`, `SmallRation`
  (generator `GenFoodGolden`).

For the older goldens the same shape applies with their class lists; the
weapon/potion goldens were re-verified unchanged against this stub tree.

On Windows the same works in PowerShell with `;` as the classpath separator
and `(Get-ChildItem tests/items/java -Recurse -Filter *.java).FullName` instead
of `$(find ...)`.

Adding a class to a generated set means adding it to the matching array in the
golden generator as well: each C++ test fails when the generated header and the
golden disagree on the class set.

