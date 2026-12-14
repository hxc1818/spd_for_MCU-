// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items.potions;

import com.shatteredpixel.shatteredpixeldungeon.items.Item;
import com.shatteredpixel.shatteredpixeldungeon.messages.Messages;

public class Potion extends Item {

    public static final String AC_DRINK = "DRINK";
    public static final String AC_CHOOSE = "CHOOSE";

    protected String color;

    protected float talentFactor = 1;
    protected float talentChance = 1;

    protected boolean anonymous = false;

    {
        stackable = true;
        defaultAction = AC_DRINK;
    }

    public Potion() {
        super();
        reset();
    }

    // Copied verbatim from Potion.java (:198-208), reduced to the
    // handler==null branch: ItemStatusHandler is not part of the harness.
    public void reset() {
        color = "crimson";
    }

    // Copied verbatim from Potion.java (:193-196).
    public void anonymize() {
        anonymous = true;
    }

    // Copied verbatim from Potion.java (:349-351); the handler is always
    // null in this harness, like Java before initColors().
    public boolean isKnown() {
        return anonymous;
    }

    // Copied verbatim from Potion.java (:377-380).
    public String name() {
        return isKnown() ? super.name() : Messages.get(this, color);
    }

    // Copied from Potion.java (:382-386), with handler == null.
    public String info() {
        return anonymous ? desc() : super.info();
    }

    // Copied verbatim from Potion.java (:388-391).
    public String desc() {
        return isKnown() ? super.desc() : Messages.get(this, "unknown_desc");
    }

    // Copied verbatim from Potion.java (:440-448).
    public int value() {
        return 30 * quantity;
    }

    public int energyVal() {
        return 6 * quantity;
    }

    // Java (:332-342): the effect seams the subclasses override.
    public void apply(com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero hero) { }
    public void shatter(int cell) { }

    // Java (:419-438): not exercised by the harness.
    protected void splash(int cell) { }
}
