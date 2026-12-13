// Stub of ...items.weapon.melee.Spear for the item golden harness: the other
// weapons' duelistAbility bodies call Spear.spikeAbility. Empty body.
//
// Not compiled into the C++ build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee;

import com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero;

public class Spear extends MeleeWeapon {
    public static void spikeAbility(Hero hero, Integer target, int charge,
                                    int damage, MeleeWeapon weapon) {
    }
}
