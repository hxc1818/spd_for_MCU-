// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.actors.hero;

import com.shatteredpixel.shatteredpixeldungeon.sprites.CharSprite;

public class Hero extends com.shatteredpixel.shatteredpixeldungeon.actors.Char {
    public HeroSubClass subClass;
    public Object curAction;

    // Field hiding: Char.sprite is a plain Object for the plant/mob stubs;
    // the potion/scroll code calls sprite methods, so Hero's sprite is typed.
    public CharSprite sprite = new CharSprite();

    public Belongings belongings = new Belongings();

    public int STR;
    public int lvl;

    public int STR() { return STR; }
    public int maxExp() { return 10; }
    public void earnExp(int exp, Class<?> source) { }
}
