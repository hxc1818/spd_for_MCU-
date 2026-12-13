// Produces tests/messages/golden_messages.txt -- the expectations the C++
// text layer (Messages.cpp + compat/java_format.cpp) is pinned against,
// written by the REAL Java behaviour (java.util.Properties loading,
// String.format(Locale.ENGLISH), java.text.DecimalFormat, Double /
// Float.toString, the real Languages enum compiled straight from the
// reference tree).
//
// Manual, like tests/bundle/java: it needs a JDK and the read-only
// shattered-pixel-dungeon checkout. CI never runs it; it only runs the
// C++ test that READS the file. See the README.md next to this file.
//
// Line protocol (TAB-separated; every field after the op is escaped the
// same way: \\ \n \r \t, everything else raw UTF-8; lines starting with
// '#' are comments):
//
//   langinfo   <code> <status> <nativeName> <decimalSeparator> <smoothFont>
//   langmatch  <inputCode> <enumName>                 (Languages.matchCode)
//   langlocale <language> <variant> <enumName>        (Languages.matchLocale)
//   get        <key> <value>                          (English table lookup)
//   cget       <class chain, '|' joined, leaf first> <k> <value>
//   getfmt     <key> <arg descs, TAB joined> <value>  (get + String.format)
//   fmt        <spec> <arg descs, TAB joined> <value> (String.format)
//   decfmt     <langCode> <pattern> <D:bits> <value>   (DecimalFormat)
//   tostr      <D:bits|F:bits|i:n|l:n> <value>        (x.toString())
//   tohex      i:<n> <value>                           (Integer.toHexString)
//   tcase      <langCode> <input> <value>              (Messages.titleCase)
//   cap        <langCode> <input> <value>             (Messages.capitalize)
//   upper      <langCode> <input> <value>              (Messages.upperCase)
//   lower      <langCode> <input> <value>              (Messages.lowerCase)
//
// Arg descriptors: i:<int>  l:<long>  F:<float bits hex>  D:<double bits hex>
//                  s:<escaped string>  c:<code point>  b:0|1  n: (null)
package com.goldenmessages;

import com.shatteredpixel.shatteredpixeldungeon.messages.Languages;

import java.io.BufferedWriter;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.OutputStreamWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.text.DecimalFormat;
import java.text.DecimalFormatSymbols;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashSet;
import java.util.IllegalFormatException;
import java.util.List;
import java.util.Locale;
import java.util.Properties;
import java.util.Set;
import java.util.TreeSet;

public class GenMessagesGolden {

	static final String NO_TEXT_FOUND = "!!!NO TEXT FOUND!!!";

	// Assets.Messages order, verbatim from Messages.java's prop_files.
	static final String[] PROP_FILES = {
			"messages/actors/actors",
			"messages/items/items",
			"messages/journal/journal",
			"messages/levels/levels",
			"messages/misc/misc",
			"messages/plants/plants",
			"messages/scenes/scenes",
			"messages/ui/ui",
			"messages/windows/windows",
	};

	static final List<Properties> bundles = new ArrayList<>();

	static final Set<String> NO_CAPS = new HashSet<>(Arrays.asList(
			"a", "an", "and", "of", "by", "to", "the", "x", "for"));

	static final StringBuilder out = new StringBuilder();
	static int lines = 0;

	static void line(String... fields) {
		for (int i = 0; i < fields.length; i++) {
			if (i > 0) out.append('\t');
			out.append(fields[i]);
		}
		out.append('\n');
		lines++;
	}

	static void comment(String text) {
		out.append("# ").append(text).append('\n');
	}

	static String esc(String s) {
		if (s == null) return "";
		StringBuilder sb = new StringBuilder(s.length() + 8);
		for (int i = 0; i < s.length(); i++) {
			char ch = s.charAt(i);
			switch (ch) {
				case '\\': sb.append("\\\\"); break;
				case '\n': sb.append("\\n"); break;
				case '\r': sb.append("\\r"); break;
				case '\t': sb.append("\\t"); break;
				default:
					if (ch < 0x20) {
						// NUL and the other C0 controls (%c of 0, stray \f ...)
						// must never appear raw in the golden file.
						sb.append(String.format("\\u%04x", (int) ch));
					} else {
						sb.append(ch);
					}
			}
		}
		return sb.toString();
	}

	static String argDesc(Object a) {
		if (a == null) return "n:";
		if (a instanceof Integer i) return "i:" + i;
		if (a instanceof Long l) return "l:" + l;
		if (a instanceof Float f) return "F:" + Integer.toHexString(Float.floatToIntBits(f));
		if (a instanceof Double d) return "D:" + Long.toHexString(Double.doubleToLongBits(d));
		if (a instanceof Character c) return "c:" + (int) c;
		if (a instanceof Boolean b) return "b:" + (b ? "1" : "0");
		if (a instanceof String s) return "s:" + esc(s);
		throw new IllegalStateException("unsupported arg type " + a.getClass());
	}

	// -- Messages.java replica, over java.util.Properties ----------------------
	//
	// libGDX's I18NBundle is replaced by java.util.Properties here: on this
	// data they agree bit for bit (the .properties files contain none of the
	// escapes the two parsers treat differently, which tools/bake_messages.py
	// verifies and tools/test_bake_messages.py pins), and Properties returns
	// null for a miss where I18NBundle returns "???key???". Messages.java's
	// getFromBundle detects that marker by SHAPE (length == key+6 AND
	// contains the key), so the two agree unless a real value has exactly the
	// marker's shape -- which loadEnglish() refuses on, below.

	static String getFromBundle(String key) {
		for (Properties b : bundles) {
			String v = b.getProperty(key);
			if (v != null) {
				if (v.length() == key.length() + 6 && v.contains(key)) {
					throw new IllegalStateException(
							"value collides with the libGDX miss marker: " + key);
				}
				return v;
			}
		}
		return null;
	}

	static String get(Class<?> c, String k, Object... args) {
		String key;
		if (c != null) {
			key = c.getName().replace("com.shatteredpixel.shatteredpixeldungeon.", "");
			key += "." + k;
		} else {
			key = k;
		}
		String value = getFromBundle(key.toLowerCase(Locale.ENGLISH));
		if (value != null) {
			return args.length > 0 ? format(value, args) : value;
		}
		if (c != null && c.getSuperclass() != null) {
			return get(c.getSuperclass(), k, args);
		}
		return NO_TEXT_FOUND;
	}

	// Messages.format: String.format(locale(), ...) with locale() being
	// Locale.ENGLISH for ENGLISH (and forced for ARABIC), new Locale(code)
	// otherwise. The golden file only pins English-locale formatting, which
	// is also the C++ engine's fixed behaviour.
	static Locale localeOf(Languages lang) {
		if (lang == Languages.ENGLISH) return Locale.ENGLISH;
		if (lang == Languages.ARABIC) return Locale.ENGLISH;
		return new Locale(lang.code());
	}

	static String format(String fmt, Object... args) {
		return String.format(Locale.ENGLISH, fmt, args);
	}

	static String capitalize(String str, Locale loc) {
		if (str.length() == 0) return str;
		return str.substring(0, 1).toUpperCase(loc) + str.substring(1);
	}

	static String titleCase(String str, Languages lang) {
		Locale loc = localeOf(lang);
		if (lang == Languages.ENGLISH) {
			String result = "";
			for (String word : str.split("(?<=\\p{Zs})")) {
				if (NO_CAPS.contains(
						word.trim().toLowerCase(Locale.ENGLISH).replaceAll(":|[0-9]", ""))) {
					result += word;
				} else {
					result += capitalize(word, loc);
				}
			}
			return capitalize(result, loc);
		}
		return capitalize(str, loc);
	}

	// -- battery helpers --------------------------------------------------------

	static void fmt(String spec, Object... args) {
		String expected = String.format(Locale.ENGLISH, spec, args);
		String[] fields = new String[2 + args.length + 1];
		fields[0] = "fmt";
		fields[1] = esc(spec);
		for (int i = 0; i < args.length; i++) fields[2 + i] = argDesc(args[i]);
		fields[fields.length - 1] = esc(expected);
		line(fields);
	}

	// Cases Java rejects: printed for the record (the C++ fatal test pins the
	// same list); they never reach the golden file because there is no value
	// to pin -- the C++ engine aborts, exactly like Java throws here.
	static void fatalfmt(String spec, Object... args) {
		try {
			String s = String.format(Locale.ENGLISH, spec, args);
			System.out.println("FATAL-CASE NOT FATAL?! " + esc(spec) + " -> " + esc(s));
		} catch (IllegalFormatException e) {
			System.out.println("fatal " + esc(spec) + " -> "
					+ e.getClass().getSimpleName());
		}
	}

	static void fataldecfmt(String pattern, double v) {
		try {
			// NOTE: a grouping/scientific pattern does NOT throw in Java --
			// this entry records what Java WOULD print, and the C++ engine
			// refusing it is a documented port policy (the game's own
			// patterns never contain grouping or exponent parts).
			DecimalFormat df = new DecimalFormat(pattern,
					DecimalFormatSymbols.getInstance(Locale.ENGLISH));
			String s = df.format(v);
			System.out.println("decfmt-unsupported-in-port " + esc(pattern) + " -> "
					+ esc(s) + " (Java would accept)");
		} catch (RuntimeException e) {
			System.out.println("fatal decfmt " + esc(pattern) + " -> "
					+ e.getClass().getSimpleName());
		}
	}

	static void getfmt(String key, Object... args) {
		String value = getFromBundle(key);
		if (value == null) throw new IllegalStateException("getfmt key missing: " + key);
		String expected = format(value, args);
		String[] fields = new String[3 + args.length];
		fields[0] = "getfmt";
		fields[1] = esc(key);
		for (int i = 0; i < args.length; i++) fields[2 + i] = argDesc(args[i]);
		fields[fields.length - 1] = esc(expected);
		line(fields);
	}

	static void cget(Class<?> leaf, String k) {
		String chain = "";
		for (Class<?> c = leaf; c != null; c = c.getSuperclass()) {
			if (!chain.isEmpty()) chain += "|";
			chain += c.getName();
		}
		line("cget", esc(chain), esc(k), esc(get(leaf, k)));
	}

	static void get(String key) {
		String v = getFromBundle(key);
		line("get", esc(key), esc(v != null ? v : NO_TEXT_FOUND));
	}

	static void decfmt(Languages lang, String pattern, double v) {
		DecimalFormat df = new DecimalFormat(pattern,
				DecimalFormatSymbols.getInstance(localeOf(lang)));
		char sep = DecimalFormatSymbols.getInstance(localeOf(lang))
				.getDecimalSeparator();
		line("decfmt", lang.code(), esc(pattern), "D:" + Long.toHexString(Double.doubleToLongBits(v)),
				esc(df.format(v)));
		// The separator itself is pinned once, by the langinfo line.
		if (v == 0.5 && pattern.equals("#.##")) {
			System.out.println("separator for " + lang.code() + " = " + (int) sep);
		}
	}

	static void tostr(double v) {
		line("tostr", "D:" + Long.toHexString(Double.doubleToLongBits(v)),
				esc(Double.toString(v)));
	}

	static void tostr(float v) {
		line("tostr", "F:" + Integer.toHexString(Float.floatToIntBits(v)),
				esc(Float.toString(v)));
	}

	static void tostr(int v) {
		line("tostr", "i:" + v, esc(Integer.toString(v)));
	}

	static void tostr(long v) {
		line("tostr", "l:" + v, esc(Long.toString(v)));
	}

	static void tohex(int v) {
		line("tohex", "i:" + v, esc(Integer.toHexString(v)));
	}

	static void tcase(Languages lang, String input) {
		line("tcase", lang.code(), esc(input), esc(titleCase(input, lang)));
	}

	static void cap(Languages lang, String input) {
		line("cap", lang.code(), esc(input), esc(capitalize(input, localeOf(lang))));
	}

	static void upper(Languages lang, String input) {
		line("upper", lang.code(), esc(input), esc(input.toUpperCase(localeOf(lang))));
	}

	static void lower(Languages lang, String input) {
		line("lower", lang.code(), esc(input), esc(input.toLowerCase(localeOf(lang))));
	}

	// -- the batteries ---------------------------------------------------------

	static void loadEnglish(Path assets) throws IOException {
		for (String rel : PROP_FILES) {
			Path p = assets.resolve(rel + ".properties");
			Properties props = new Properties();
			try (InputStreamReader r = new InputStreamReader(
					Files.newInputStream(p), StandardCharsets.UTF_8)) {
				props.load(r);
			}
			bundles.add(props);
		}
	}

	static void langInfo() {
		comment("Languages enum, declaration order (the bake tool's ordinals).");
		for (Languages l : Languages.values()) {
			char sep = DecimalFormatSymbols.getInstance(localeOf(l)).getDecimalSeparator();
			boolean smooth = Languages.requiresSmoothFont(l);
			System.out.println("lang " + l.name() + " code=" + l.code()
					+ " status=" + l.status() + " native=" + l.nativeName()
					+ " sep=" + (int) sep + " smooth=" + smooth);
			line("langinfo", l.code(), l.status().name(), esc(l.nativeName()),
					Integer.toString(sep), smooth ? "1" : "0");
		}
		for (String code : new String[]{
				"en", "zh", "zh-hant", "ko", "ru", "in", "id", "xx", ""}) {
			line("langmatch", esc(code), Languages.matchCode(code).name());
		}
		// matchLocale. The two fields are what a java.util.Locale actually
		// exposes, getLanguage() and toString(): the C++ seam takes those
		// strings, not a Locale object. Note the legacy-code mapping: the
		// JDK rewrites "in" to "id", so new Locale("in") no longer matches
		// INDONESIAN through matchLocale (matchCode("in") still does).
		Locale[] locs = {
				new Locale("zh", "", "Hant"), new Locale("zh"),
				new Locale("zh", "TW"), new Locale("ru"), new Locale("in"),
		};
		for (Locale loc : locs) {
			line("langlocale", loc.getLanguage(), esc(loc.toString()),
					Languages.matchLocale(loc).name());
		}
	}

	static void allEnglishEntries() {
		comment("Every entry of every English bundle, in bundle order, keys");
		comment("sorted: the exact text the C++ tables must reproduce.");
		int n = 0;
		for (Properties b : bundles) {
			for (Object k : new TreeSet<>(b.stringPropertyNames())) {
				String key = (String) k;
				get(key);   // also runs the marker-shape self-check
				n++;
			}
		}
		System.out.println("english entries pinned: " + n);
	}

	static void missAndClassCases() {
		comment("Hand-picked misses (NO_TEXT_FOUND) and class-keyed lookups.");
		get("no.such.key");
		get("windows.wndblacksmith.nope");
		get("items.rings.ringofforce.diamond");   // exists? checked below: NOT in items
		get("scenes.interlevelscene$mode.nope");

		cget(com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce.class, "name");
		cget(com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce.class, "stats");
		cget(com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce.class, "diamond");
		cget(com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce.class, "prompt");
		cget(com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce.class, "no_such_key");
		cget(com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring.class, "diamond");
		cget(com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring.class, "name");
		cget(com.shatteredpixel.shatteredpixeldungeon.items.Item.class, "prompt");
		cget(com.shatteredpixel.shatteredpixeldungeon.items.Item.class, "ac_drop");
		cget(com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc.class, "prompt");
		cget(com.shatteredpixel.shatteredpixeldungeon.scenes.InterlevelScene.Mode.class, "descend");
		cget(com.shatteredpixel.shatteredpixeldungeon.scenes.InterlevelScene.Mode.class, "ascend");
		cget(com.shatteredpixel.shatteredpixeldungeon.scenes.InterlevelScene.Mode.class, "no_such_key");
	}

	static void getfmtCases() {
		comment("Bundle values driven through String.format, including the");
		comment("argument-index verbs the English data actually contains.");
		getfmt("windows.wndtradeitem.buy", 20);
		getfmt("windows.wndtradeitem.steal", 75, 3);
		getfmt("windows.wndgameinprogress.title", 7, "Necromancer");
		getfmt("windows.wndhero$statstab.title", 12, "Huntress");
		getfmt("ui.talentspane.tier", 2);
		getfmt("windows.wndblacksmith.harden", 5);
		getfmt("scenes.startscene.days_ago", 3);
		getfmt("ui.toolbar.container_empty");
	}

	static void fmtCases() {
		comment("String.format(Locale.ENGLISH) battery.");

		// -- integral ----------------------------------------------------------
		fmt("%d", 5);
		fmt("%d", -5);
		fmt("%d", 0);
		fmt("%d", Integer.MIN_VALUE);
		fmt("%d", Integer.MAX_VALUE);
		fmt("%05d", -42);
		fmt("%5d", 42);
		fmt("%-5d", 42);
		fmt("%+d", 42);
		fmt("%+d", -42);
		fmt("% d", 42);
		fmt("% d", -42);
		fmt("%,d", 1234567);
		fmt("%,d", -1234567);
		fmt("%,d", 999);
		fmt("%,d", Integer.MIN_VALUE);
		fmt("%,d", 1234567890);
		fmt("%+,d", 1234567);
		fmt("% ,d", 1234567);
		fmt("%d", 9223372036854775807L);
		fmt("%d", -9223372036854775808L);
		fmt("%,d", 9223372036854775807L);
		fmt("%,d", -9223372036854775808L);
		fmt("%025d", -1L);
		fmt("%x", 255);
		fmt("%X", 255);
		fmt("%x", -1);
		fmt("%X", -255);
		fmt("%x", -1L);
		fmt("%x", Long.MIN_VALUE);
		fmt("%X", Long.MIN_VALUE);
		fmt("%o", 8);
		fmt("%o", 7);
		fmt("%o", -1);
		fmt("%o", -1L);
		fmt("%#o", 8);
		fmt("%#o", 0);
		fmt("%#x", 255);
		fmt("%#X", 255);
		fmt("%#x", 0);
		fmt("%5x", 26);
		fmt("%-5x", 26);
		fmt("%08x", -1);

		// -- character / general ----------------------------------------------
		fmt("%c", 'A');
		fmt("%c", 65);
		fmt("%c", 0x4E2D);
		fmt("%c", 0x1F600);
		fmt("%c", 0);
		fmt("%3c", 'a');
		fmt("%-3c", 'a');
		fmt("%C", 'a');
		fmt("%s", "hello");
		fmt("%s", "");
		fmt("%10s", "hi");
		fmt("%-10s", "hi");
		fmt("%.2s", "hello");
		fmt("%5.2s", "hello");
		fmt("%.0s", "hello");
		fmt("%S", "abc");
		fmt("%s", (Object) null);
		fmt("%b", true);
		fmt("%b", false);
		// NOTE: Java prints "false" for a null reference under %b, but the C++
		// port has no null-reference argument kind (FormatArg(char*) null is
		// the STRING "null", which %b prints as "true"), so that case is NOT
		// golden-pinned; it is a documented deviation (tests/messages/README).
		fmt("%b", 5);
		fmt("%b", "x");
		fmt("%b", 5.0);
		fmt("%B", false);
		fmt("%5b", false);
		fmt("%-6b", true);

		// -- float/double: the rounding engine --------------------------------
		fmt("%f", 0.5);
		fmt("%f", -0.5);
		fmt("%f", 0.0);
		fmt("%f", -0.0);
		fmt("%.0f", 0.5);
		fmt("%.0f", 1.5);
		fmt("%.0f", 2.5);
		fmt("%.0f", -0.5);
		fmt("%.2f", 0.615);
		fmt("%.2f", 1.005);
		fmt("%.2f", 0.125);
		fmt("%.3f", 2.675);
		fmt("%.1f", 0.05);
		fmt("%.0f", -2.5);
		fmt("%f", 1234567.891);
		fmt("%,f", 1234567.891);
		fmt("%,f", -1234567.891);
		fmt("%,.2f", 1234567.891);
		fmt("%10.3f", 3.14159);
		fmt("%-10.3f", 3.14159);
		fmt("%010.3f", -2.5);
		fmt("%010.3f", 2.5);
		fmt("%010.4f", -0.5);
		fmt("%+.2f", 2.5);
		fmt("% .2f", 2.5);
		fmt("%f", 1.0 / 0.0);
		fmt("%f", -1.0 / 0.0);
		fmt("%f", 0.0 / 0.0);
		fmt("%.0f", 0.0 / 0.0);
		fmt("%e", 0.0);
		fmt("%e", -0.0);
		fmt("%e", 12345.6789);
		fmt("%.0e", 9.999);
		fmt("%.2e", 0.000123);
		fmt("%.3e", 9.9995);
		fmt("%E", 12345.6789);
		fmt("%E", 1.0 / 0.0);
		fmt("%E", 0.0 / 0.0);
		fmt("%.17e", 0.1);
		fmt("%15.2e", -1234.5);
		fmt("%e", 9.999999999999999E20);
		fmt("%e", 4.9e-324);
		fmt("%g", 0.5);
		fmt("%g", 100.0);
		fmt("%g", 1e-5);
		fmt("%g", 1234567.5);
		fmt("%g", -1234567.5);
		fmt("%g", 0.0);
		fmt("%g", -0.0);
		fmt("%g", 0.0001);
		fmt("%g", 999999.0);
		fmt("%g", 1000000.0);
		fmt("%g", 123456789.0);
		fmt("%g", 1e20);
		fmt("%.3g", 0.000123);
		fmt("%.1g", 0.55);
		fmt("%.1g", 0.65);
		fmt("%.0g", 12345.0);
		fmt("%G", 1e-5);
		fmt("%G", 1234567.5);
		fmt("%,g", 1234567.5);

		// -- %s of float/double == x.toString ---------------------------------
		fmt("%s", 1.1f);
		fmt("%s", (double) 1.1f);
		fmt("%s", 0.1f);
		fmt("%s", 3.6666667f);
		fmt("%s", 1e7f);
		fmt("%s", 1.4e-45f);
		fmt("%s", -0.0f);
		fmt("%s", 0.001f);
		fmt("%s", 0.0001f);
		fmt("%s", 9999999.0f);
		fmt("%s", 10000000.0f);
		fmt("%s", 39.99999761581421);
		fmt("%s", 1.23456789E7);
		fmt("%s", 4.9e-324);
		fmt("%s", 1.7976931348623157E308);
		fmt("%s", 2.2250738585072014E-308);
		fmt("%s", 2.225073858507201E-308);
		fmt("%s", 0.0);
		fmt("%s", -0.0);
		fmt("%s", 0.1);
		fmt("%s", 0.3);
		fmt("%s", 0.7);
		fmt("%s", 100.0);
		fmt("%s", 0.001);
		fmt("%s", 0.0001);
		fmt("%s", 0.0 / 0.0);
		fmt("%s", 1.0 / 0.0);
		fmt("%s", -1.0 / 0.0);
		fmt("%s", Float.NaN);
		fmt("%s", Float.POSITIVE_INFINITY);
		fmt("%s", Float.NEGATIVE_INFINITY);

		// -- float args through the numeric verbs -----------------------------
		fmt("%f", 1.1f);
		fmt("%.8f", 0.1f);
		fmt("%.17f", 0.1);
		fmt("%e", 1.1f);
		fmt("%.2f", 0.615f);
		fmt("%g", 100.0f);
		fmt("%.10f", 0.1f);

		// -- argument indexes --------------------------------------------------
		fmt("%2$s %s", "a", "b", "c");
		fmt("%1$s %s %s", "a", "b", "c");
		fmt("%s%1$s", "x", "y");
		fmt("%3$s %1$s %2$s", "a", "b", "c");
		fmt("%1$d%%", 50);
		fmt("%d%%%d", 5, 6);
		fmt("%1$s of %1$s", "dup");
		fmt("%1$.2f and %2$.0f", 1.5, 2.5);
		fmt("%2$d %2$d %1$d", 7, 8);
		fmt("%1$dx%1$d", 4);
		fmt("%4$s %2$s", "a", "b", "c", "d");

		// -- %% and literals ----------------------------------------------------
		fmt("100%% certain");
		fmt("no verbs at all");
		fmt("%%");
		fmt("%%%d", 5);
		fmt("%s%%", "pct");
	}

	static void fatalCases() {
		System.out.println("--- cases Java itself rejects (the C++ port fatals) ---");
		fatalfmt("%+x", 255);
		fatalfmt("%,x", 255);
		fatalfmt("%#d", 255);
		fatalfmt("%.3d", 5);
		fatalfmt("%-05d", 5);
		fatalfmt("%+ d", 5);
		fatalfmt("%0s", "x");
		fatalfmt("%d", 5.0);
		fatalfmt("%f", 5);
		fatalfmt("%x", 'A');
		fatalfmt("%d", 'A');
		fatalfmt("%o", 'A');
		fatalfmt("%5$s", "a", "b");
		fatalfmt("%s");
		fatalfmt("abc%");
		fatalfmt("%q", 5);
		fatalfmt("%<d", 5);
		fatalfmt("%F", 1.0);
		fatalfmt("%1$.2d", 5);
		fatalfmt("%--d", 5);
		fataldecfmt("###,###", 1234567.0);
		fataldecfmt("0.00E0", 1.5);
		fataldecfmt("#.##;(#.##)", 1.5);
	}

	static void decfmtCases() {
		comment("DecimalFormat battery (the game's own patterns plus '0.00'),");
		comment("through the exact DecimalFormatSymbols path Messages.java uses.");
		double[] vals = {
				0.0, -0.0, 0.5, -0.5, 0.615, -0.615, 0.125, 0.995, 1.005,
				40.000006, 3.6666666666666665, 1234.56, 12345678.9, 99.5, -99.5,
				0.05, 1e-5, 4.9e-324, -4.9e-324, 1e20, -1.5, 2.5, 3.5, 0.045,
				0.0 / 0.0, 1.0 / 0.0, -1.0 / 0.0, 1.0, 100.0, 0.99, 123.456,
				-0.045, 0.999999, 5e-324,
		};
		String[] pats = {"#", "#.##", "#.##x", "0.00"};
		Languages[] langs = {Languages.ENGLISH, Languages.RUSSIAN, Languages.GERMAN};
		for (Languages l : langs) {
			for (String p : pats) {
				for (double v : vals) {
					// The NaN text is LOCALE DATA in Java (Russian writes
					// "не число"), and the port pins the English symbols for
					// every language -- see README "does NOT pin". Game call
					// sites only ever format finite values.
					if (l != Languages.ENGLISH && !Double.isFinite(v)) continue;
					decfmt(l, p, v);
				}
			}
		}
	}

	static void tostrCases() {
		comment("Integer/Long/Float/Double toString + toHexString.");
		tostr(0);
		tostr(-1);
		tostr(Integer.MIN_VALUE);
		tostr(Integer.MAX_VALUE);
		tohex(0);
		tohex(-1);
		tohex(255);
		tohex(Integer.MIN_VALUE);
		tostr(0L);
		tostr(Long.MIN_VALUE);
		tostr(Long.MAX_VALUE);
		tostr(-9223372036854775808L);

		double[] ds = {
				0.0, -0.0, 0.1, 0.3, 0.7, 1.1, 0.001, 0.0001, 100.0, 0.5, 2.5,
				0.615, 1.005, 0.125, 0.995, 40.000006, 3.6666666666666665,
				39.99999761581421, 9999999.0, 1.23456789E7, 12345.6789,
				1234567.891, 9.999999999999999E20, 1.0E23, 4.9e-324, 5e-324,
				1.7976931348623157E308, 2.2250738585072014E-308,
				2.225073858507201E-308, 0.0 / 0.0, 1.0 / 0.0, -1.0 / 0.0,
				(double) 1.1f, 1e-3, 12345678.9,
		};
		for (double v : ds) tostr(v);
		float[] fs = {
				0.0f, -0.0f, 0.1f, 1.1f, 3.6666667f, 1e7f, 1.4e-45f, 1e-45f,
				0.001f, 0.0001f, 123.456f, 9999999.0f, 10000000.0f, 3.4e38f,
				16777216.0f, 16777217.0f, Float.NaN, Float.POSITIVE_INFINITY,
				Float.NEGATIVE_INFINITY, 0.615f, 2.5f,
		};
		for (float v : fs) tostr(v);
	}

	static void stringCases() {
		comment("titleCase / capitalize / upperCase / lowerCase. ASCII inputs");
		comment("only: the C++ String is ASCII-case-mapping by documented");
		comment("policy (java_string.h), so non-ASCII case pairs are NOT");
		comment("pinned -- they are a documented deviation, not a contract.");

		tcase(Languages.ENGLISH, "hello");
		tcase(Languages.ENGLISH, "a b");
		tcase(Languages.ENGLISH, "the big x");
		tcase(Languages.ENGLISH, "a  b");
		tcase(Languages.ENGLISH, "and");
		tcase(Languages.ENGLISH, "AND");
		tcase(Languages.ENGLISH, "x");
		tcase(Languages.ENGLISH, "X");
		tcase(Languages.ENGLISH, "a:");
		tcase(Languages.ENGLISH, "a2");
		tcase(Languages.ENGLISH, "2nd");
		tcase(Languages.ENGLISH, "the:");
		tcase(Languages.ENGLISH, "b:y the x for 3 c");
		tcase(Languages.ENGLISH, "level 7: the x of y");
		tcase(Languages.ENGLISH, "trailing ");
		tcase(Languages.ENGLISH, " lead");
		tcase(Languages.ENGLISH, "a b");
		tcase(Languages.ENGLISH, "a　b");
		tcase(Languages.ENGLISH, "for you and me");
		tcase(Languages.ENGLISH, "a b: c and");
		tcase(Languages.ENGLISH, "TO THE X");
		tcase(Languages.ENGLISH, "9 and 10");
		tcase(Languages.ENGLISH, "");
		tcase(Languages.ENGLISH, " ");
		tcase(Languages.ENGLISH, "one");
		tcase(Languages.ENGLISH, "hELLO wORLD");
		tcase(Languages.ENGLISH, "the 1st the 2nd an x");
		tcase(Languages.ENGLISH, "x7 x: x1");
		tcase(Languages.ENGLISH, "by to of a an and the for x");
		tcase(Languages.RUSSIAN, "ascii only");
		tcase(Languages.RUSSIAN, "two  words ");
		tcase(Languages.FRENCH, "tout petit");

		cap(Languages.ENGLISH, "hello");
		cap(Languages.ENGLISH, "");
		cap(Languages.ENGLISH, "a");
		cap(Languages.ENGLISH, "hello world");
		cap(Languages.ENGLISH, "1abc");
		cap(Languages.ENGLISH, " x");
		cap(Languages.ENGLISH, "  double");
		cap(Languages.RUSSIAN, "privet");

		upper(Languages.ENGLISH, "Hello World 123");
		upper(Languages.ENGLISH, "mixed CASE");
		upper(Languages.RUSSIAN, "Mixed Case");
		lower(Languages.ENGLISH, "Hello World 123");
		lower(Languages.RUSSIAN, "MiXeD");
	}

	// -- entry point ------------------------------------------------------------

	public static void main(String[] argv) throws Exception {
		Path tree = Paths.get(argv.length > 0 ? argv[0] : "../shattered-pixel-dungeon");
		Path outPath = Paths.get(argv.length > 1
				? argv[1] : "tests/messages/golden_messages.txt");

		Path assets = tree.resolve("core/src/main/assets");
		if (!Files.isDirectory(assets)) {
			System.err.println("error: no shattered-pixel-dungeon checkout at "
					+ tree + " (pass it as argv[0])");
			System.exit(2);
		}

		System.out.println("loading 9 English bundles from " + assets);
		loadEnglish(assets);

		comment("GENERATED by tests/messages/java (GenMessagesGolden.java) --");
		comment("expectations written by the real Java behaviour. Regenerate:");
		comment("  see tests/messages/java/README.md. Do not edit by hand.");
		out.append('\n');

		langInfo();
		allEnglishEntries();
		missAndClassCases();
		getfmtCases();
		fmtCases();
		decfmtCases();
		tostrCases();
		stringCases();

		fatalCases();

		Files.createDirectories(outPath.getParent());
		try (BufferedWriter w = new BufferedWriter(new OutputStreamWriter(
				Files.newOutputStream(outPath), StandardCharsets.UTF_8))) {
			w.write(out.toString());
		}
		System.out.println("wrote " + outPath + " (" + lines + " lines, "
				+ out.length() + " chars)");
		System.out.println("verified: marker-shape check passed on every value");
	}
}
