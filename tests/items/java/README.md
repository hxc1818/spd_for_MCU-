# Generated item families -- Java golden harness

Five goldens, each written by the **real Java classes** compiled straight from
the read-only reference tree:

| golden | C++ test | pins |
|---|---|---|
| `tests/items/weapon_golden.txt` | `tests/items/test_generated_weapons.cpp` | tier, min/max, STRReq, value, name key/text of the 8 generated melee weapons |
| `tests/items/armor_golden.txt` | `tests/items/test_generated_armor.cpp` | tier (from `super(tier)`), DRMin/DRMax, STRReq, value, name of the 4 generated armour pieces |
| `tests/items/plant_golden.txt` | `tests/items/test_generated_plants.cpp` | outer image + seed class; seed bones/stackable/value/energyVal/name/desc of the 9 generated plants and their nested seeds |
| `tests/items/potion_golden.txt` | `tests/items/test_generated_potions.cpp` | stackable/bones/unique/talent factors, unknown + real name, value/energyVal of the 10 generated potions |
| `tests/items/scroll_golden.txt` | `tests/items/test_generated_scrolls.cpp` | stackable/bones/unique/talent factors, unknown + real name, value/energyVal of the 4 generated scrolls |

The base chain is always a stub whose formulas are copied verbatim from the
real sources (each is marked with its origin): `MeleeWeapon` for weapons,
`Armor` for armour, `Plant`/`Plant.Seed` for plants, `Potion` for potions and
`Scroll` for scrolls. The other stubs only satisfy imports (`Hero`, `Mob`,
`ItemSpriteSheet`, `Assets`, buffs, effects, ...). Names and descriptions come
from the real `items.properties` and `plants.properties` through a
reproduction of `Messages.get`'s key rule, so the goldens pin the message keys
as well.

For potions and scrolls the harness calls `anonymize()` before reading the real
name and price: that is the game's own path to `isKnown() == true` when no
`ItemStatusHandler` is present, so the subclass formulas are the real ones and
the unknown colour/rune name is captured first.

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
| `com/.../items/weapon/melee/MeleeWeapon.java` | weapon base stub; formulas copied verbatim |
| `com/.../items/armor/Armor.java` | armour base stub; formulas copied verbatim |
| `com/.../plants/Plant.java` | plant base stub, incl. the nested Seed |
| `com/.../items/potions/Potion.java` | potion base stub; formulas copied verbatim |
| `com/.../items/scrolls/Scroll.java` | scroll base stub; formulas copied verbatim |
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

javac -encoding UTF-8 -d "$OUT" \
  $(find tests/items/java -name '*.java') \
  "$J/items/weapon/melee/BattleAxe.java" \
  "$J/items/weapon/melee/Cudgel.java" \
  "$J/items/weapon/melee/Gauntlet.java" \
  "$J/items/weapon/melee/Glaive.java" \
  "$J/items/weapon/melee/Gloves.java" \
  "$J/items/weapon/melee/HandAxe.java" \
  "$J/items/weapon/melee/WarHammer.java" \
  "$J/items/weapon/melee/WarScythe.java" \
  "$J/items/armor/LeatherArmor.java" \
  "$J/items/armor/MailArmor.java" \
  "$J/items/armor/PlateArmor.java" \
  "$J/items/armor/ScaleArmor.java" \
  "$J/plants/BlandfruitBush.java" \
  "$J/plants/Blindweed.java" \
  "$J/plants/Fadeleaf.java" \
  "$J/plants/Firebloom.java" \
  "$J/plants/Icecap.java" \
  "$J/plants/Mageroyal.java" \
  "$J/plants/Sorrowmoss.java" \
  "$J/plants/Starflower.java" \
  "$J/plants/Stormvine.java" \
  "$J/items/potions/PotionOfExperience.java" \
  "$J/items/potions/PotionOfFrost.java" \
  "$J/items/potions/PotionOfHaste.java" \
  "$J/items/potions/PotionOfInvisibility.java" \
  "$J/items/potions/PotionOfLevitation.java" \
  "$J/items/potions/PotionOfLiquidFlame.java" \
  "$J/items/potions/PotionOfMindVision.java" \
  "$J/items/potions/PotionOfParalyticGas.java" \
  "$J/items/potions/PotionOfStrength.java" \
  "$J/items/potions/PotionOfToxicGas.java" \
  "$J/items/scrolls/ScrollOfLullaby.java" \
  "$J/items/scrolls/ScrollOfRage.java" \
  "$J/items/scrolls/ScrollOfRetribution.java" \
  "$J/items/scrolls/ScrollOfTerror.java"

java -cp "$OUT" GenItemGolden  "$JAVA_TREE" tests/items/weapon_golden.txt
java -cp "$OUT" GenArmorGolden "$JAVA_TREE" tests/items/armor_golden.txt
java -cp "$OUT" GenPlantGolden "$JAVA_TREE" tests/items/plant_golden.txt
java -cp "$OUT" GenPotionGolden "$JAVA_TREE" tests/items/potion_golden.txt
java -cp "$OUT" GenScrollGolden "$JAVA_TREE" tests/items/scroll_golden.txt
```

On Windows the same works in PowerShell with `;` as the classpath separator
and `(Get-ChildItem tests/items/java -Recurse -Filter *.java).FullName` instead
of `$(find ...)`.

Adding a class to a generated set means adding it to the matching array in the
golden generator as well: each C++ test fails when the generated header and the
golden disagree on the class set.
