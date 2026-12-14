// Stub for the item golden harness: only the members the real
// reference classes touch are declared. Not compiled into the C++
// build in any way; see tests/items/java/README.md.
package com.shatteredpixel.shatteredpixeldungeon.messages;

import java.util.Locale;
import java.util.Properties;

public class Messages {

    public static final String PREFIX =
            "com.shatteredpixel.shatteredpixeldungeon.";

    public static Properties props = new Properties();

    public static String get(Object o, String key, Object... args) {
        return get(o.getClass(), key, args);
    }

    // The REAL key rule (Messages.java:127-148): Class.getName() minus the
    // game package prefix, + "." + key, lower-cased, then up the superclass
    // chain on a miss.
    public static String get(Class<?> c, String k, Object... args) {
        while (c != null) {
            String name = c.getName().replace(PREFIX, "");
            String full = (name + "." + k).toLowerCase(Locale.ENGLISH);
            String value = props.getProperty(full);
            if (value != null) {
                return args.length == 0 ? value
                        : String.format(Locale.ENGLISH, value, args);
            }
            c = c.getSuperclass();
        }
        return "!!!NO TEXT FOUND!!!";
    }

    // The REAL decimal format (Messages.java uses DecimalFormat with the
    // English locale); the harness only needs the # / #.## patterns.
    public static String decimalFormat(String format, double number) {
        return new java.text.DecimalFormat(format,
                new java.text.DecimalFormatSymbols(Locale.ENGLISH))
                .format(number);
    }
}
