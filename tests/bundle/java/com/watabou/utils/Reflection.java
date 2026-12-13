// STUB of com.watabou.utils.Reflection for the save-layer golden harness.
//
// Why a stub: the real com.watabou.utils.Reflection wraps libGDX's
// ClassReflection (com.badlogic.gdx.utils.reflect.*), which is not available
// here. Bundle.java calls four members on it: forName, newInstance,
// isMemberClass, isStatic. java.lang.reflect can provide all four with the
// same observable behaviour, so the golden blobs this harness writes are the
// bytes the real game would write for the same data.
//
// Not compiled into the C++ build in any way; see tests/bundle/java/README.md.
package com.watabou.utils;

import java.lang.reflect.Modifier;

public class Reflection {

    public static Class forName(String name) {
        try {
            return Class.forName(name);
        } catch (ClassNotFoundException e) {
            com.watabou.noosa.Game.reportException(e);
            return null;
        }
    }

    public static boolean isMemberClass(Class c) {
        return c.isMemberClass();
    }

    public static boolean isStatic(Class c) {
        return Modifier.isStatic(c.getModifiers());
    }

    public static Object newInstance(Class c) {
        try {
            return c.newInstance();
        } catch (Exception e) {
            com.watabou.noosa.Game.reportException(e);
            return null;
        }
    }
}
