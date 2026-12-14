// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.items.scrolls;

import com.shatteredpixel.shatteredpixeldungeon.items.Item;
import com.shatteredpixel.shatteredpixeldungeon.messages.Messages;

public abstract class Scroll extends Item {

    public static final String AC_READ = "READ";

    protected static final float TIME_TO_READ = 1f;

    protected String rune;

    public float talentFactor = 1;
    public float talentChance = 1;

    protected boolean anonymous = false;

    {
        stackable = true;
        defaultAction = AC_READ;
    }

    public Scroll() {
        super();
        reset();
    }

    // Copied verbatim from Scroll.java (:153-163), reduced to the
    // handler==null branch: ItemStatusHandler is not part of the harness.
    public void reset() {
        rune = "KAUNAN";
    }

    // Copied verbatim from Scroll.java (:147-150).
    public void anonymize() {
        anonymous = true;
    }

    // Copied verbatim from Scroll.java (:211-213); the handler is always
    // null in this harness, like Java before initLabels().
    public boolean isKnown() {
        return anonymous;
    }

    // Copied verbatim from Scroll.java (:239-242).
    public String name() {
        return isKnown() ? super.name() : Messages.get(this, rune);
    }

    // Copied from Scroll.java (:244-248), with handler == null.
    public String info() {
        return anonymous ? desc() : super.info();
    }

    // Copied verbatim from Scroll.java (:250-253).
    public String desc() {
        return isKnown() ? super.desc() : Messages.get(this, "unknown_desc");
    }

    // Copied verbatim from Scroll.java (:277-285).
    public int value() {
        return 30 * quantity;
    }

    public int energyVal() {
        return 6 * quantity;
    }

    // Java (:194): abstract. The real subclasses implement it; the harness
    // never calls it.
    public abstract void doRead();

    // Java (:196-209). Empty here: UI-only, and the harness never calls it.
    public void readAnimation() { }
}
