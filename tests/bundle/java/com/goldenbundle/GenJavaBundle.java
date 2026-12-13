// Golden-blob generator for the C++ save layer (Java -> C++ direction).
//
// WHAT THIS IS
//   Builds one save-shaped Bundle with the real, unmodified
//   com.watabou.utils.Bundle (the game's own class, from the read-only Java
//   reference tree), writes it twice -- gzip (the game's compressByDefault)
//   and plain JSON -- and commits those bytes as
//   tests/bundle/golden/golden.bundle and golden_plain.json. The C++ test
//   test_bundle_golden.cpp then loads them with spd::Bundle::read() and
//   checks every value. Any byte those two implementations disagree on
//   semantically fails the C++ test.
//
//   Before writing anything, this program re-reads its own output through
//   Bundle.read() and asserts every value (Java self-check): a golden blob
//   that the reference implementation itself cannot round-trip would be a
//   broken oracle.
//
// THE FIXTURE (chosen to cover every load-bearing divergence):
//   * Long.MIN_VALUE and 2^40        -- 64-bit range through JSON text
//   * 0.1f, -0.0f, 1/3f, 1.4e-45f    -- float bit patterns incl. the sign
//                                       bit and the smallest subnormal.
//                                       NOTE: Java writes -0.0f as the
//                                       integer-looking lexeme "-0"
//                                       (Double.toString(-0.0)); org.json
//                                       READS "-0" back as a Double because
//                                       stringToValue special-cases it
//                                       (JSONObject.java, "-0".equals).
//   * "snowman \u2603 </b> & ..."    -- org.json leaves U+2603 raw UTF-8
//                                       (it escapes only controls,
//                                       U+0080..U+00A0, U+2000..U+2100)
//                                       and escapes the '/' right after
//                                       '<' as "\/"; the C++ reader must
//                                       accept both spellings.
//   * put(key, Class) vs put(key, Class[]) -- the "class <name>" / bare-name
//                                       spelling asymmetry, Java's own.
//   * a Bundlable and a collection   -- __className restore paths
//   * String.class in the Class[]    -- a name the C++ registry does not
//                                       know: getClassArray stores null,
//                                       never fatal
//
//   Member ORDER inside Java-written blobs is org.json's HashMap order, not
//   insertion order, and may differ between JDK builds. The C++ test checks
//   values by key, never byte order; see docs/SAVES.md.
//
// USAGE (from the repo root; see tests/bundle/java/README.md):
//   java -Dfile.encoding=UTF-8 -cp <classes> com.goldenbundle.GenJavaBundle
//
//   Not part of the C++ build; regeneration is manual, like tests/random.
package com.goldenbundle;

import com.watabou.utils.Bundle;
import com.watabou.utils.Bundlable;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Collection;

public class GenJavaBundle {

    // Restored by name through the (stubbed) Reflection path, exactly like a
    // game class. Static member class: non-static member classes are skipped
    // by Bundle's restore, and a save never contains them.
    public static class GoldenItem implements Bundlable {
        public int count;
        public float ratio;
        public String label;

        public GoldenItem() {}

        public GoldenItem(int count, float ratio, String label) {
            this.count = count;
            this.ratio = ratio;
            this.label = label;
        }

        @Override
        public void restoreFromBundle(Bundle bundle) {
            count = bundle.getInt("count");
            ratio = bundle.getFloat("ratio");
            label = bundle.getString("label");
        }

        @Override
        public void storeInBundle(Bundle bundle) {
            bundle.put("count", count);
            bundle.put("ratio", ratio);
            bundle.put("label", label);
        }
    }

    public enum GoldenEnum { AWAKE, WRATH, CONFUSED }

    static final String STRING_FIXTURE =
            "snowman \u2603 </b> & \"q\" \\s /x";

    // -- build ---------------------------------------------------------------

    public static Bundle build() {
        Bundle b = new Bundle();
        b.put("int", 4242);
        b.put("negint", -17);
        b.put("long", 1099511627776L);          // 2^40
        b.put("longmin", Long.MIN_VALUE);
        b.put("float01", 0.1f);
        b.put("floatnegz", -0.0f);
        b.put("floatthird", 1.0f / 3.0f);
        b.put("floatsub", 1.4e-45f);             // Float.MIN_VALUE
        b.put("bool", true);
        b.put("boolfalse", false);
        b.put("string", STRING_FIXTURE);
        b.put("enum", GoldenEnum.WRATH);
        b.put("item", new GoldenItem(7, 0.5f, "hero"));

        Collection<Bundlable> list = new ArrayList<>();
        list.add(new GoldenItem(1, 0.25f, "a"));
        list.add(null);                          // skipped, Java parity
        list.add(new GoldenItem(2, -1.5f, "b"));
        b.put("list", list);

        b.put("cls", GoldenItem.class);
        b.put("clsArr", new Class[]{GoldenItem.class, String.class});

        b.put("intArr", new int[]{3, 1, 2});
        b.put("longArr", new long[]{1099511627776L, -7L, Long.MIN_VALUE});
        b.put("floatArr", new float[]{0.1f, -0.0f, 1.0f / 3.0f, 1.4e-45f});
        b.put("boolArr", new boolean[]{true, false});
        b.put("strArr", new String[]{"a</b>", "snow \u2603"});

        Bundle sub = new Bundle();
        sub.put("deep", 99);
        sub.put("name", "nested");
        b.put("sub", sub);
        return b;
    }

    // -- self-verification ----------------------------------------------------

    static void fail(String what) {
        throw new IllegalStateException("self-verify failed: " + what);
    }

    static void eq(long got, long want, String what) {
        if (got != want) fail(what + " (" + got + " != " + want + ")");
    }

    static void eqf(float got, float want, String what) {
        if (Float.floatToRawIntBits(got) != Float.floatToRawIntBits(want)) {
            fail(what + " (bits " + Integer.toHexString(Float.floatToRawIntBits(got))
                    + " != " + Integer.toHexString(Float.floatToRawIntBits(want)) + ")");
        }
    }

    static void eqs(String got, String want, String what) {
        if (!got.equals(want)) fail(what + " (" + got + " != " + want + ")");
    }

    static void expectFloatBits() {
        // The values this fixture relies on, pinned to their bit patterns so
        // a golden regenerated on an exotic JVM cannot drift silently.
        eqf(0.1f, fromBits(0x3dcccccd), "0.1f bits");
        eqf(-0.0f, fromBits(0x80000000), "-0.0f bits");
        eqf(1.0f / 3.0f, fromBits(0x3eaaaaab), "1/3f bits");
        eqf(1.4e-45f, fromBits(0x00000001), "Float.MIN_VALUE bits");
        eqf(0.5f, fromBits(0x3f000000), "0.5f bits");
        eqf(0.25f, fromBits(0x3e800000), "0.25f bits");
        eqf(-1.5f, fromBits(0xbfc00000), "-1.5f bits");
    }

    static float fromBits(int bits) {
        return Float.intBitsToFloat(bits);
    }

    /** Checks every fixture value on a loaded Bundle. Public: reused by
     *  VerifyJavaBundle for the C++ -> Java direction. */
    public static void verify(Bundle b) {
        eq(b.getInt("int"), 4242, "int");
        eq(b.getInt("negint"), -17, "negint");
        eq(b.getLong("long"), 1099511627776L, "long");
        eq(b.getLong("longmin"), Long.MIN_VALUE, "longmin");
        eqf(b.getFloat("float01"), fromBits(0x3dcccccd), "float01");
        eqf(b.getFloat("floatnegz"), fromBits(0x80000000), "floatnegz");
        eqf(b.getFloat("floatthird"), fromBits(0x3eaaaaab), "floatthird");
        eqf(b.getFloat("floatsub"), fromBits(0x00000001), "floatsub");
        if (!b.getBoolean("bool")) fail("bool");
        if (b.getBoolean("boolfalse")) fail("boolfalse");
        eqs(b.getString("string"), STRING_FIXTURE, "string");
        if (b.getEnum("enum", GoldenEnum.class) != GoldenEnum.WRATH) fail("enum");

        GoldenItem item = (GoldenItem) b.get("item");
        if (item == null) fail("item restored");
        eq(item.count, 7, "item.count");
        eqf(item.ratio, fromBits(0x3f000000), "item.ratio");
        eqs(item.label, "hero", "item.label");

        Collection<Bundlable> coll = b.getCollection("list");
        if (coll.size() != 2) fail("list size (null was not skipped?)");
        GoldenItem a = (GoldenItem) coll.toArray()[0];
        GoldenItem c = (GoldenItem) coll.toArray()[1];
        eq(a.count, 1, "list[0].count");
        eqf(a.ratio, fromBits(0x3e800000), "list[0].ratio");
        eqs(a.label, "a", "list[0].label");
        eq(c.count, 2, "list[1].count");
        eqf(c.ratio, fromBits(0xbfc00000), "list[1].ratio");
        eqs(c.label, "b", "list[1].label");

        if (b.getClass("cls") != GoldenItem.class) fail("cls");
        Class[] clsArr = b.getClassArray("clsArr");
        if (clsArr == null || clsArr.length != 2) fail("clsArr length");
        if (clsArr[0] != GoldenItem.class) fail("clsArr[0]");
        if (clsArr[1] != String.class) fail("clsArr[1]");

        int[] intArr = b.getIntArray("intArr");
        if (intArr == null || intArr.length != 3
                || intArr[0] != 3 || intArr[1] != 1 || intArr[2] != 2) fail("intArr");
        long[] longArr = b.getLongArray("longArr");
        if (longArr == null || longArr.length != 3
                || longArr[0] != 1099511627776L || longArr[1] != -7L
                || longArr[2] != Long.MIN_VALUE) fail("longArr");
        float[] floatArr = b.getFloatArray("floatArr");
        if (floatArr == null || floatArr.length != 4) fail("floatArr length");
        eqf(floatArr[0], fromBits(0x3dcccccd), "floatArr[0]");
        eqf(floatArr[1], fromBits(0x80000000), "floatArr[1]");
        eqf(floatArr[2], fromBits(0x3eaaaaab), "floatArr[2]");
        eqf(floatArr[3], fromBits(0x00000001), "floatArr[3]");
        boolean[] boolArr = b.getBooleanArray("boolArr");
        if (boolArr == null || boolArr.length != 2 || !boolArr[0] || boolArr[1])
            fail("boolArr");
        String[] strArr = b.getStringArray("strArr");
        if (strArr == null || strArr.length != 2
                || !strArr[0].equals("a</b>") || !strArr[1].equals("snow \u2603"))
            fail("strArr");

        Bundle sub = b.getBundle("sub");
        eq(sub.getInt("deep"), 99, "sub.deep");
        eqs(sub.getString("name"), "nested", "sub.name");
    }

    // -- write / manifest -----------------------------------------------------

    static byte[] writeBytes(Bundle b, boolean compressed) throws IOException {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        if (!Bundle.write(b, out, compressed)) fail("Bundle.write failed");
        return out.toByteArray();
    }

    static String manifest(Bundle b, byte[] gz, byte[] plain) {
        StringBuilder m = new StringBuilder();
        m.append("golden bundle manifest -- generated by GenJavaBundle.java\n");
        m.append("regeneration: see tests/bundle/java/README.md (manual)\n");
        m.append("java.version: ").append(System.getProperty("java.version")).append('\n');
        m.append("org.json: 20170516 (pinned by the game's core/build.gradle)\n");
        m.append("blobs: golden.bundle (").append(gz.length)
         .append(" gzip bytes), golden_plain.json (").append(plain.length)
         .append(" plain bytes)\n");
        m.append("member order inside blobs is org.json HashMap order; the C++ test\n");
        m.append("reads by key and never depends on it.\n");
        m.append('\n');
        m.append("int = ").append(b.getInt("int")).append('\n');
        m.append("negint = ").append(b.getInt("negint")).append('\n');
        m.append("long = ").append(b.getLong("long")).append('\n');
        m.append("longmin = ").append(b.getLong("longmin")).append('\n');
        m.append("float01 = 0x").append(Integer.toHexString(
                Float.floatToRawIntBits(b.getFloat("float01")))).append('\n');
        m.append("floatnegz = 0x").append(Integer.toHexString(
                Float.floatToRawIntBits(b.getFloat("floatnegz")))).append('\n');
        m.append("floatthird = 0x").append(Integer.toHexString(
                Float.floatToRawIntBits(b.getFloat("floatthird")))).append('\n');
        m.append("floatsub = 0x").append(Integer.toHexString(
                Float.floatToRawIntBits(b.getFloat("floatsub")))).append('\n');
        m.append("bool = ").append(b.getBoolean("bool")).append('\n');
        m.append("boolfalse = ").append(b.getBoolean("boolfalse")).append('\n');
        m.append("string = \"").append(b.getString("string")).append("\"\n");
        m.append("enum = ").append(b.getString("enum")).append('\n');
        m.append("item = GoldenItem(count=7, ratio=0x3f000000, label=\"hero\")\n");
        m.append("list = 2 GoldenItems (null skipped):\n");
        m.append("  [0] GoldenItem(count=1, ratio=0x3e800000, label=\"a\")\n");
        m.append("  [1] GoldenItem(count=2, ratio=0xbfc00000, label=\"b\")\n");
        m.append("cls = \"class ").append(GoldenItem.class.getName()).append("\"\n");
        m.append("clsArr = [\"").append(GoldenItem.class.getName())
         .append("\", \"java.lang.String\"] (bare names)\n");
        m.append("intArr = [3, 1, 2]\n");
        m.append("longArr = [1099511627776, -7, -9223372036854775808]\n");
        m.append("floatArr = [0x3dcccccd, 0x80000000, 0x3eaaaaab, 0x00000001]\n");
        m.append("boolArr = [true, false]\n");
        m.append("strArr = [\"a</b>\", \"snow \\u2603\"]\n");
        m.append("sub.deep = ").append(b.getBundle("sub").getInt("deep")).append('\n');
        m.append("sub.name = \"").append(b.getBundle("sub").getString("name")).append("\"\n");
        return m.toString();
    }

    public static void main(String[] args) throws Exception {
        expectFloatBits();
        String outDir = args.length > 0 ? args[0] : "tests/bundle/golden";

        Bundle b = build();
        byte[] gz = writeBytes(b, true);
        byte[] plain = writeBytes(b, false);

        if ((gz[0] & 0xff) != 0x1f || (gz[1] & 0xff) != 0x8b)
            fail("gzip magic missing");

        // Self-check: our own blobs must round-trip through the real reader.
        verify(Bundle.read(new ByteArrayInputStream(gz)));
        verify(Bundle.read(new ByteArrayInputStream(plain)));

        Path dir = Paths.get(outDir);
        Files.createDirectories(dir);
        Files.write(dir.resolve("golden.bundle"), gz);
        Files.write(dir.resolve("golden_plain.json"), plain);
        Files.write(dir.resolve("manifest.txt"),
                manifest(b, gz, plain).getBytes(StandardCharsets.UTF_8));

        System.out.println("verified: both blobs round-trip through the real"
                + " com.watabou.utils.Bundle");
        System.out.println("wrote " + dir.resolve("golden.bundle") + " ("
                + gz.length + " gzip bytes)");
        System.out.println("wrote " + dir.resolve("golden_plain.json") + " ("
                + plain.length + " plain bytes)");
        System.out.println("wrote " + dir.resolve("manifest.txt"));
    }
}
