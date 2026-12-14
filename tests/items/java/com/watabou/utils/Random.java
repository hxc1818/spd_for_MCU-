// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.watabou.utils;

public class Random {
    public static int Int(int max) { return 0; }
    public static int IntRange(int min, int max) { return min; }
    public static float Float() { return 0f; }
    public static float Float(float max) { return 0f; }
    public static float Float(float min, float max) { return min; }
}
