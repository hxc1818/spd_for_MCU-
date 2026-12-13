# Generated melee weapons -- Java golden harness

`tests/items/weapon_golden.txt` holds the stats of every weapon emitted by
`tools/gen_items.py` into
`src/game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/generated_melee_weapons.generated.h`.
`tests/items/test_generated_weapons.cpp` replays it through the C++ classes and
also checks registry resolution by binary name and a `Bundle` round trip.

The golden is written by the **real Java weapon classes** compiled straight
from the read-only reference tree. The base chain is a stub
(`com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.java`)
whose `min`/`max`/`STRReq`/`value` are copied verbatim from the real sources
(each is marked with its origin); the other stubs only satisfy imports
(`Hero`, `ItemSpriteSheet`, `Assets`, the ability helpers). The weapon names
come from the real `items.properties` through a reproduction of
`Messages.get`'s key rule, so the golden pins the message key as well.

This directory is manual machinery, like `tests/messages/java`: it needs a JDK
and the shattered-pixel-dungeon checkout, which CI does not assume.
Regeneration is rare -- only when the Java tree or the generator changes.

## What is committed here

| file | role |
|---|---|
| `com/goldenitems/GenItemGolden.java` | instantiates the 8 real weapons, prints tier/min/max/STRReq/value/name-key/name, writes `../weapon_golden.txt` |
| `com/.../items/weapon/melee/MeleeWeapon.java` | stub base; the stat formulas are copied verbatim from the real `MeleeWeapon`/`Weapon`/`KindOfWeapon` |
| `com/.../items/weapon/melee/{Mace,Sai,Spear,Sickle}.java` | empty ability helpers the weapon bodies call |
| `com/.../messages/Messages.java` | reproduces the real `get(Class, key)` lookup over `java.util.Properties` |
| `com/.../actors/hero/Hero.java`, `com/.../sprites/ItemSpriteSheet.java`, `com/.../Assets.java` | minimal stubs |

## Regenerating the golden file

Prerequisite: a JDK 21 (`javac` on PATH). From the repo root
(`JAVA_TREE` = the shattered-pixel-dungeon checkout; in the canonical layout
it is the sibling `../shattered-pixel-dungeon`):

```sh
JAVA_TREE=../shattered-pixel-dungeon
J="$JAVA_TREE/core/src/main/java/com/shatteredpixel/shatteredpixeldungeon"
OUT=build/item-golden-classes

javac -encoding UTF-8 -d "$OUT" \
  tests/items/java/com/goldenitems/GenItemGolden.java \
  tests/items/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.java \
  tests/items/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Mace.java \
  tests/items/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sai.java \
  tests/items/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Spear.java \
  tests/items/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sickle.java \
  tests/items/java/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.java \
  tests/items/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.java \
  tests/items/java/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.java \
  tests/items/java/com/shatteredpixel/shatteredpixeldungeon/Assets.java \
  "$J/items/weapon/melee/BattleAxe.java" \
  "$J/items/weapon/melee/Cudgel.java" \
  "$J/items/weapon/melee/Gauntlet.java" \
  "$J/items/weapon/melee/Glaive.java" \
  "$J/items/weapon/melee/Gloves.java" \
  "$J/items/weapon/melee/HandAxe.java" \
  "$J/items/weapon/melee/WarHammer.java" \
  "$J/items/weapon/melee/WarScythe.java"

java -cp "$OUT" GenItemGolden "$JAVA_TREE" tests/items/weapon_golden.txt
```

On Windows the same command works with `;` as the classpath separator and
backslashes; the harness itself is platform independent.

Adding a weapon to the generated set means adding it to the array in
`GenItemGolden.java` as well: the C++ test fails when the generated header and
the golden disagree on the class set.
