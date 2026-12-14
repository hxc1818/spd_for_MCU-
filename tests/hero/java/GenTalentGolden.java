import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Golden table generator for the C++ Talent port
 * (tests/hero/test_talent.cpp).
 *
 * WHY THIS PARSES INSTEAD OF COMPILING
 * Talent.java pulls in ~50 game classes (Hero, Dungeon, Buff subclasses, items,
 * effects, the UI). Compiling the real file would need a stub tree far larger
 * than this generator, and a stubbed copy would no longer be the oracle. The
 * enum constant block is plain text, so the generator reads the UNMODIFIED
 * upstream Talent.java and extracts exactly what the save format depends on:
 * every constant's name, icon constructor argument and maxPoints, in
 * declaration order. Nothing here re-implements game logic -- it only reads the
 * declarations.
 *
 * Output format ('#' starts a comment line, fields single-space separated):
 *
 *   COUNT <n>
 *   MAX_TALENT_TIERS <value>
 *   TIER_THRESHOLDS <v0> <v1> ... <v5>
 *   TALENT <ordinal> <NAME> <icon> <maxPoints>
 *   CLASS_T<n> <HERO CLASS> <TALENT>...
 *   SUBCLASS_T<n> <SUBCLASS> <TALENT>...
 *
 * Regenerate from the repo root (Java tree is the sibling checkout):
 *
 *   javac -encoding UTF-8 -d build/java-golden/hero tests/hero/java/GenTalentGolden.java
 *   java -cp build/java-golden/hero GenTalentGolden \
 *         ../shattered-pixel-dungeon/core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.java \
 *         tests/hero/talent_golden.txt
 */
public class GenTalentGolden {

    public static void main(String[] args) throws Exception {
        if (args.length < 1) {
            throw new IllegalArgumentException("usage: GenTalentGolden <Talent.java> [out]");
        }
        String src = new String(Files.readAllBytes(Paths.get(args[0])),
                StandardCharsets.UTF_8);

        StringBuilder out = new StringBuilder();
        out.append("# Talent golden table for the C++ port (tests/hero/test_talent.cpp).\n");
        out.append("# Generated from the UNMODIFIED upstream Talent.java by\n");
        out.append("# tests/hero/java/GenTalentGolden.java -- do not edit by hand.\n");
        out.append("# Format: COUNT <n> | MAX_TALENT_TIERS <v> | TIER_THRESHOLDS <6 ints> |\n");
        out.append("#         TALENT <ordinal> <NAME> <icon> <maxPoints>\n");

        // --- enum constant block: from `public enum Talent {` to the first `;` --
        int start = src.indexOf("public enum Talent {");
        int end = src.indexOf(';', start);
        if (start < 0 || end < 0) {
            throw new IllegalStateException("Talent.java: enum block not found");
        }
        String body = src.substring(start, end).replaceAll("//[^\\n]*", "");

        Matcher m = Pattern.compile(
                "([A-Z][A-Z0-9_]+)\\s*\\(\\s*(\\d+)\\s*(?:,\\s*(\\d+))?\\s*\\)")
                .matcher(body);
        StringBuilder rows = new StringBuilder();
        int ordinal = 0;
        while (m.find()) {
            String name = m.group(1);
            int icon = Integer.parseInt(m.group(2));
            int maxPoints = m.group(3) == null ? 2 : Integer.parseInt(m.group(3));
            rows.append("TALENT ").append(ordinal).append(' ').append(name)
                .append(' ').append(icon).append(' ').append(maxPoints).append('\n');
            ordinal++;
        }
        out.append("COUNT ").append(ordinal).append('\n');

        // --- MAX_TALENT_TIERS and tierLevelThresholds --------------------
        Matcher maxTiers = Pattern.compile("MAX_TALENT_TIERS\\s*=\\s*(\\d+)").matcher(src);
        if (!maxTiers.find()) {
            throw new IllegalStateException("Talent.java: MAX_TALENT_TIERS not found");
        }
        out.append("MAX_TALENT_TIERS ").append(maxTiers.group(1)).append('\n');

        Matcher thresholds = Pattern.compile(
                "tierLevelThresholds\\s*=\\s*new int\\[\\]\\s*\\{([^}]*)\\}").matcher(src);
        if (!thresholds.find()) {
            throw new IllegalStateException("Talent.java: tierLevelThresholds not found");
        }
        out.append("TIER_THRESHOLDS");
        for (String v : thresholds.group(1).split(",")) {
            out.append(' ').append(Integer.parseInt(v.trim()));
        }
        out.append('\n');

        out.append(rows);

        // --- class/subclass affinity tables --------------------------------
        // The tier a talent belongs to and the class it belongs to are encoded
        // only in these switch tables, so they are part of the golden too.
        int classStart = src.indexOf("public static void initClassTalents( HeroClass cls");
        int subclassStart = src.indexOf("public static void initSubclassTalents( HeroSubClass cls");
        if (classStart < 0 || subclassStart < 0) {
            throw new IllegalStateException("Talent.java: init methods not found");
        }
        appendAffinity(out, "CLASS", src.substring(classStart, subclassStart));
        appendAffinity(out, "SUBCLASS", src.substring(subclassStart));

        if (args.length > 1) {
            Files.write(Paths.get(args[1]), out.toString().getBytes(StandardCharsets.UTF_8));
        } else {
            System.out.print(out);
        }
    }

    /**
     * Parses every `switch (cls)` in one init method: `case X: [default:]`
     * followed by `Collections.addAll(tierTalents, A, B, ...)`. The tier is
     * the 1-based position of the switch inside the method (Java's tier-1,
     * tier-2, tier-3 blocks in order).
     */
    private static void appendAffinity(StringBuilder out, String kind, String region) {
        int tier = 0;
        int from = 0;
        while (true) {
            int sw = region.indexOf("switch (cls)", from);
            if (sw < 0) break;
            tier++;
            int open = region.indexOf('{', sw);
            int depth = 0;
            int i = open;
            for (; i < region.length(); i++) {
                char c = region.charAt(i);
                if (c == '{') depth++;
                else if (c == '}' && --depth == 0) break;
            }
            String block = region.substring(open, i + 1);
            Matcher m = Pattern.compile(
                    "case\\s+([A-Z_]+)\\s*:(?:\\s*default\\s*:)?\\s*" +
                    "Collections\\.addAll\\(\\s*tierTalents\\s*,\\s*([^)]*)\\)")
                    .matcher(block);
            int cases = 0;
            while (m.find()) {
                cases++;
                // Subclass talents all live in tier 3 (Java's talents.get(2)).
                int shownTier = kind.equals("SUBCLASS") ? tier + 2 : tier;
                out.append(kind).append("_T").append(shownTier).append(' ')
                   .append(m.group(1));
                for (String t : m.group(2).split(",")) {
                    out.append(' ').append(t.trim());
                }
                out.append('\n');
            }
            if (cases == 0) {
                throw new IllegalStateException(
                        "no case/addAll parsed in a switch block");
            }
            from = i + 1;
        }
    }
}
