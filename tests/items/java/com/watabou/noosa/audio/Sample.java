// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.watabou.noosa.audio;

public class Sample {
    public static final Sample INSTANCE = new Sample();

    public void play(Object sound) { }
    public void play(Object sound, float volume) { }
    public void play(Object sound, float volume, float pitch) { }
    public void play(Object sound, float volume, float pitch, float pan) { }
}
