// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.messages.
// ArabicUtils (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/messages/
//   ArabicUtils.java (240 lines)
//
// WHAT THIS IS: the Arabic text-shaping helpers used when displaying Arabic
// messages. convertTextBlockForDisplay() reverses an Arabic word and maps the
// Arabic Unicode block to Arabic Presentation Forms, picking the isolated /
// final / initial / medial variant from the neighbours (including Lam-Alef
// ligatures). It is pure text logic: no Android, no UI, no assets.
//
// REPRESENTATION NOTES
//   * Java indexes String in UTF-16 char units. spd::String indexes by
//     Unicode code point. Every character this class handles is in the BMP
//     (Arabic 0600-06FF and Presentation Forms-B FE70-FEFF), so for the text it
//     is written for the two are identical; astral characters (never Arabic
//     here) would differ.
//   * Java's SparseArray<Character> is SparseArray<jchar> (the compat
//     SparseArray) and ArrayList<Character> is a std::vector<jchar>.
//   * Character.UnicodeBlock.ARABIC is the 0600-06FF range test; the regex
//     \p{InArabic}|\p{InARABIC_PRESENTATION_FORMS_B} used by containsARChars is
//     reproduced as the same two range tests (the port has no <regex> by
//     design).
#pragma once

#include <cstdint>

#include "compat/java_string.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace messages {

class ArabicUtils {
public:
	// Java (:43-45).
	static bool containsARChars(const spd::String& text);

	// Java (:131-217). The main shaping routine.
	static spd::String convertTextBlockForDisplay(const spd::String& input);

private:
	// Java (:105-107).
	static bool isZeroWidthSymbol(jchar c);

	// Java (:109-111).
	static bool splitOn(jchar c);

	// Java (:219-233) / (:235-249).
	static jchar getLeftSymbol(const spd::String& input, int idx);
	static jchar getRightSymbol(const spd::String& input, int idx);
};

}  // namespace messages
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
