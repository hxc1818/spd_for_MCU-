// Stub of ...items.weapon.melee.Sickle for the item golden harness: the other
// weapons' duelistAbility bodies call Sickle.harvestAbility. Empty body.
//
// Not compiled into the C++ build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee;

import com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero;

public class Sickle extends MeleeWeapon {
    public static void harvestAbility(Hero hero, Integer target, float bleed,
                                      int damage, MeleeWeapon weapon) {
    }
}
