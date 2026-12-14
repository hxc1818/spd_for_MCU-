// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.actors.mobs;

import com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff;
import com.shatteredpixel.shatteredpixeldungeon.sprites.CharSprite;

public class Mob extends com.shatteredpixel.shatteredpixeldungeon.actors.Char {
    public enum State { HUNTING, WANDERING }

    public State state = State.WANDERING;

    // Mirrors the real Mob's instance fields AiState HUNTING/WANDERING,
    // which the plant code compares state against.
    public static final State HUNTING = State.HUNTING;
    public static final State WANDERING = State.WANDERING;
    public static final State PASSIVE = State.WANDERING;

    public CharSprite sprite = new CharSprite();

    public void beckon(int cell) { }

    public void damage(int dmg, Object src) { }

    public boolean isAlive() { return true; }

    public String name() { return "mob"; }
}
