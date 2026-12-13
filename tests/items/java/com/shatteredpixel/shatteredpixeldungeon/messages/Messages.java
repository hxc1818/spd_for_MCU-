// Stub of com.shatteredpixel.shatteredpixeldungeon.messages.Messages for the
// item golden harness.
//
// The REAL key rule is reproduced here because the golden pins the name key:
// Messages.get(Class c, String k) builds
//     c.getName() minus the game package prefix, + "." + k, lower-cased,
// then walks c.getSuperclass() on a miss (Messages.java).
//
// The text comes from the real items.properties, loaded by GenItemGolden with
// java.util.Properties -- the same oracle tests/messages/java uses and
// justifies.
//
// Not compiled into the C++ build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.messages;

import java.util.Locale;
import java.util.Properties;

public class Messages {

    public static final String PREFIX =
            "com.shatteredpixel.shatteredpixeldungeon.";

    public static Properties props = new Properties();

    public static String get(Object o, String key, Object... args) {
        Class<?> c = o.getClass();
        while (c != null) {
            String name = c.getName().replace(PREFIX, "");
            String full = (name + "." + key).toLowerCase(Locale.ENGLISH);
            String value = props.getProperty(full);
            if (value != null) {
                return args.length == 0 ? value
                        : String.format(Locale.ENGLISH, value, args);
            }
            c = c.getSuperclass();
        }
        return "!!!NO TEXT FOUND!!!";
    }
}
