// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.messages.
// ArabicUtils (SPN v4.0.3). See ArabicUtils.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/ArabicUtils.h"

#include <algorithm>
#include <vector>

#include "game/com/watabou/utils/SparseArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace messages {

namespace {

using spd::game::com::watabou::utils::SparseArray;

// Java (:56-59).
constexpr jchar LAM = 0x0644;

// Java (:48-54): the Arabic block -> Presentation Forms-B base map.
SparseArray<jchar> makeArMap() {
	SparseArray<jchar> m;
	m.put(0x0622, static_cast<jchar>(0xFE81));
	m.put(0x0623, static_cast<jchar>(0xFE83));
	m.put(0x0624, static_cast<jchar>(0xFE85));
	m.put(0x0625, static_cast<jchar>(0xFE87));
	m.put(0x0626, static_cast<jchar>(0xFE89));
	m.put(0x0627, static_cast<jchar>(0xFE8D));
	m.put(0x0628, static_cast<jchar>(0xFE8F));
	m.put(0x0629, static_cast<jchar>(0xFE93));
	m.put(0x062A, static_cast<jchar>(0xFE95));
	m.put(0x062B, static_cast<jchar>(0xFE99));
	m.put(0x062C, static_cast<jchar>(0xFE9D));
	m.put(0x062D, static_cast<jchar>(0xFEA1));
	m.put(0x062E, static_cast<jchar>(0xFEA5));
	m.put(0x062F, static_cast<jchar>(0xFEA9));

	m.put(0x0630, static_cast<jchar>(0xFEAB));
	m.put(0x0631, static_cast<jchar>(0xFEAD));
	m.put(0x0632, static_cast<jchar>(0xFEAF));
	m.put(0x0633, static_cast<jchar>(0xFEB1));
	m.put(0x0634, static_cast<jchar>(0xFEB5));
	m.put(0x0635, static_cast<jchar>(0xFEB9));
	m.put(0x0636, static_cast<jchar>(0xFEBD));
	m.put(0x0637, static_cast<jchar>(0xFEC1));
	m.put(0x0638, static_cast<jchar>(0xFEC5));
	m.put(0x0639, static_cast<jchar>(0xFEC9));
	m.put(0x063A, static_cast<jchar>(0xFECD));

	m.put(0x0641, static_cast<jchar>(0xFED1));
	m.put(0x0642, static_cast<jchar>(0xFED5));
	m.put(0x0643, static_cast<jchar>(0xFED9));
	m.put(0x0644, static_cast<jchar>(0xFEDD));
	m.put(0x0645, static_cast<jchar>(0xFEE1));
	m.put(0x0646, static_cast<jchar>(0xFEE5));
	m.put(0x0647, static_cast<jchar>(0xFEE9));
	m.put(0x0648, static_cast<jchar>(0xFEED));
	m.put(0x0649, static_cast<jchar>(0xFEEF));
	m.put(0x064A, static_cast<jchar>(0xFEF1));
	return m;
}

const SparseArray<jchar>& arMap() {
	static const SparseArray<jchar> map = makeArMap();
	return map;
}

// Java (:62-75): chars that only have an end-of-sequence transformation.
const std::vector<jchar>& finalOnly() {
	static const std::vector<jchar> chars = {
		0x0622, 0x0623, 0x0624, 0x0625, 0x0627, 0x0629,
		0x062F, 0x0630, 0x0631, 0x0632, 0x0648, 0x0649,
	};
	return chars;
}

// Java (:81-87): the four Alef variants form ligatures after Lam.
SparseArray<jchar> makeAlefLamLigatures() {
	SparseArray<jchar> m;
	m.put(0x0622, static_cast<jchar>(0xFEF5));
	m.put(0x0623, static_cast<jchar>(0xFEF7));
	m.put(0x0625, static_cast<jchar>(0xFEF9));
	m.put(0x0627, static_cast<jchar>(0xFEFB));
	return m;
}

const SparseArray<jchar>& alefLamLigatures() {
	static const SparseArray<jchar> map = makeAlefLamLigatures();
	return map;
}

// Java: Character.UnicodeBlock.of(c) == Character.UnicodeBlock.ARABIC.
bool inArabicBlock(jchar c) {
	return c >= 0x0600 && c <= 0x06FF;
}

// Java: Character.isWhitespace(char). ASCII controls plus the Unicode space
// separators Java accepts (it excludes the non-breaking spaces 00A0/2007/202F).
bool javaIsWhitespace(jchar c) {
	if ((c >= 0x09 && c <= 0x0D) || (c >= 0x1C && c <= 0x20)) return true;
	if (c == 0x1680) return true;
	if (c >= 0x2000 && c <= 0x2006) return true;
	if (c >= 0x2008 && c <= 0x200A) return true;
	if (c == 0x2028 || c == 0x2029 || c == 0x205F || c == 0x3000) return true;
	return false;
}

bool containsChar(const std::vector<jchar>& list, jchar c) {
	return std::find(list.begin(), list.end(), c) != list.end();
}

void appendCodePoints(const spd::String& text, std::vector<jchar>& out) {
	const std::vector<jchar> chars = text.toCharArray();
	out.insert(out.end(), chars.begin(), chars.end());
}

}  // namespace

// Java (:43-45): ARMatcher = Pattern.compile(
//   "\\p{InArabic}|\\p{InARABIC_PRESENTATION_FORMS_B}").matcher("")
bool ArabicUtils::containsARChars(const spd::String& text) {
	for (const jchar c : text.toCharArray()) {
		if (inArabicBlock(c) || (c >= 0xFE70 && c <= 0xFEFF)) return true;
	}
	return false;
}

// Java (:105-107).
bool ArabicUtils::isZeroWidthSymbol(jchar c) {
	return c >= 0x064B && c <= 0x065F;
}

// Java (:109-111).
bool ArabicUtils::splitOn(jchar c) {
	return javaIsWhitespace(c) || c == ')' || c == '(';
}

// Java (:219-233).
jchar ArabicUtils::getLeftSymbol(const spd::String& input, int idx) {
	int i = idx - 1;
	while (i >= 0) {
		const jchar c = input.charAt(i);
		if (arMap().containsKey(c)) {
			return c;
		} else if (isZeroWidthSymbol(c)) {
			i--;  // loop again
		} else {
			return 0;
		}
	}
	return 0;
}

// Java (:235-249).
jchar ArabicUtils::getRightSymbol(const spd::String& input, int idx) {
	int i = idx + 1;
	while (i < input.length()) {
		const jchar c = input.charAt(i);
		if (arMap().containsKey(c)) {
			return c;
		} else if (isZeroWidthSymbol(c)) {
			i++;  // loop again
		} else {
			return 0;
		}
	}
	return 0;
}

// Java (:113-217).
spd::String ArabicUtils::convertTextBlockForDisplay(const spd::String& input) {
	// Java: StringBuilder result = new StringBuilder();
	std::vector<jchar> result;

	for (int i = 0; i < input.length(); i++) {
		jchar c = input.charAt(i);
		if (splitOn(c)) {
			// Java: swap ( and )
			if (c == '(') {
				result.push_back(')');
			} else if (c == ')') {
				result.push_back('(');
			} else {
				result.push_back(c);
			}
		} else {
			bool arabicWord = false;
			int j = i + 1;
			while (j < input.length() && !splitOn(input.charAt(j))) {
				if (inArabicBlock(input.charAt(j))) {
					arabicWord = true;
				}
				j++;
			}

			if (arabicWord) {
				const size_t resultEnd = result.size();

				for (int k = i; k < j; k++) {
					c = input.charAt(k);

					if (arMap().containsKey(c)) {
						// These chars aren't joinable to the left, so they can
						// only 'end' a sequence.
						if (containsChar(finalOnly(), c)) {
							if (alefLamLigatures().containsKey(c) && k != i &&
							    input.charAt(k - 1) == LAM) {
								c = alefLamLigatures().get(c);

								// Lam wasn't added, so check the symbol before it.
								if (k != i + 1 &&
								    arMap().containsKey(getLeftSymbol(input, k - 1)) &&
								    !containsChar(finalOnly(),
								                  getLeftSymbol(input, k - 1))) {
									c = static_cast<jchar>(c + 1);
								}
							} else {
								c = arMap().get(c);

								if (k != i &&
								    arMap().containsKey(getLeftSymbol(input, k)) &&
								    !containsChar(finalOnly(),
								                  getLeftSymbol(input, k))) {
									c = static_cast<jchar>(c + 1);
								}
							}
						} else {
							// We're going to form a ligature: skip this char.
							if (c == LAM && k != j - 1 &&
							    alefLamLigatures().containsKey(input.charAt(k + 1))) {
								continue;
							}

							c = arMap().get(c);
							bool end = k == j - 1 ||
							           !arMap().containsKey(getRightSymbol(input, k));
							bool start = k == i ||
							             !arMap().containsKey(getLeftSymbol(input, k));

							// Final-only chars don't join in this direction.
							if (!start &&
							    containsChar(finalOnly(), getLeftSymbol(input, k))) {
								start = true;
							}

							if (end && start) {
								// isolated, no change
							} else if (end) {
								c = static_cast<jchar>(c + 1);  // end
							} else if (start) {
								c = static_cast<jchar>(c + 2);  // start
							} else {
								c = static_cast<jchar>(c + 3);  // middle
							}
						}
					}

					result.insert(
						result.begin() + static_cast<std::ptrdiff_t>(resultEnd), c);
				}
			} else {
				// Non-Arabic words just get appended.
				appendCodePoints(input.substring(i, j), result);
			}

			i = j - 1;  // -1 because it's about to be incremented
		}
	}

	return spd::String(fromCodePoints(result));
}

}  // namespace messages
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
