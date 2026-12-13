// Stub of ...items.weapon.melee.Mace for the item golden harness: the other
// weapons' duelistAbility bodies call Mace.heavyBlowAbility. The body is
// empty -- the golden never runs an ability, the stub only has to compile.
//
// Not compiled into the C++ build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee;

import com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero;

public class Mace extends MeleeWeapon {
    public static void heavyBlowAbility(Hero hero, Integer target, int charge,
                                        int damage, MeleeWeapon weapon) {
    }
}
