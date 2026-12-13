// SPD C++17 port -- the regex subset String.split/replaceAll/matches needs.
//
// There is no <regex> on the RP2350 target (libstdc++'s <regex> is header-only
// but enormous, throws, and is unusably slow there), and this project is built
// -fno-exceptions, so std::regex is out twice over. Instead this is a small
// backtracking matcher over Unicode code points that supports exactly the
// constructs the Shattered Pixel Dungeon source uses. The complete list, from
// grepping the 1324 .java files:
//
//   "\\n\\n"                     literals + escapes      WndHeroInfo
//   ", "                         literal                 News
//   "@"                          literal                 DesktopLaunchValidator
//   "//\\n"                      literal                 Script
//   "\\\\."                      escaped dot             DesktopLauncher
//   "\\."                        escaped dot             DesktopLauncher
//   "\\s"                        whitespace class        DungeonSeed
//   "[-\\s]"                     char class + range      DungeonSeed
//   "%20"                        literal                 WndAndroidLocalBackupRestore
//   ":|[0-9]"                    alternation + class     Messages
//   "(?<=\\p{Zs})"               lookbehind              Messages
//   "\\(.*:([0-9]*)\\)"          groups + $1 replacement DesktopLauncher
//   ".*[.,;?! ]$"                dot-star + anchor       GameLog (matches)
//   "\\d+\\.\\d+\\.\\d+"          \d + quantifiers        Rankings
//   "v[0-9]+"                    class + quantifier      ShatteredNews
//   "\\p{InHangul_Syllables}"    unicode block           platform support
//   "(.*?)(\\r\\n|\\n|\\r)(\\r\\n|\\n|\\r)---"  lazy + groups GitHubUpdates
//
// Supported: literals, '.', char classes '[...]' with ranges, negation and
// \d \s \w \D \S \W, escapes (\n \r \t \f \0 \\ and punctuation), quantifiers
// * + ? {n} {n,} {n,m} (greedy, with backtracking), lazy variants *? +? ??,
// groups (...) and (?:...), alternation '|', anchors ^ and $, fixed-width
// lookbehind (?<=...) and lookahead (?=...), and the \\p{...} categories that
// appear above. NOT supported: backreferences, named groups, \b, inline flags,
// possessive quantifiers. Unsupported syntax calls throwJavaException with
// type "PatternSyntaxException" -- a loud failure, never a silent mis-parse.
#pragma once

#include "java_string.h"

namespace spd {

struct RegexImpl;   // opaque AST, defined in java_regex.cpp

class Pattern {
public:
    Pattern() = default;
    explicit Pattern(const String& regex, int flags = 0);

    // java.util.regex.Pattern flags used by the codebase.
    static constexpr int CASE_INSENSITIVE = 0x02;
    static constexpr int MULTILINE        = 0x08;
    static constexpr int DOTALL           = 0x20;

    const String& pattern() const { return src_; }

    // Whole-string match.
    bool matches(const String& input) const;

    // Leftmost match starting at or after `from`; returns false if none.
    // NOTE ON ZERO-WIDTH MATCHES: if the returned match is empty (start==end)
    // the caller must continue from end+1, exactly as Matcher.find() does
    // internally. This is why the primitive below takes an explicit position.
    bool find(const String& input, int from, int* startOut, int* endOut) const;

    // Try to match with the pattern anchored exactly at `at` (no scanning).
    // Used by split/replaceAll and by the lookbehind implementation.
    bool matchAt(const String& input, int at, int* endOut) const;

    bool find(const String& input) const {
        int a = 0, b = 0;
        return find(input, 0, &a, &b);
    }
    bool find(const String& input, int from) const {
        int a = 0, b = 0;
        return find(input, from, &a, &b);
    }

    int firstMatchStart(const String& input, int from = 0) const;   // -1 if none
    int firstMatchEnd(const String& input, int from = 0) const;     // -1 if none

    StringArray split(const String& input, int limit) const;
    String replaceAll(const String& input, const String& repl) const;
    String replaceFirst(const String& input, const String& repl) const;

    // Group i of the first match starting at/after `from`; empty if absent.
    StringArray firstMatchGroups(const String& input, int from = 0) const;

private:
    String src_;
    int flags_ = 0;
    mutable Ref<RegexImpl> impl_;   // compiled lazily on first use
    const RegexImpl& impl() const;
};

// Convenience wrappers used where Java code calls the static helpers.
bool regexMatches(const String& regex, const String& input);

} // namespace spd
