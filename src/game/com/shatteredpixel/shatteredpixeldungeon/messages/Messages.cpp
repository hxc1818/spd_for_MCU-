// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.messages.Messages
// (SPN v4.0.3). See Messages.h for the seam contract, the unported
// superclass walk, the args-formatter subset and the decimalFormat
// derivation; every divergence named there is implemented (or refused)
// here.
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

#include <cmath>
#include <cstring>
#include <string>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace messages {

const char* const Messages::NO_TEXT_FOUND = "!!!NO TEXT FOUND!!!";

namespace {

// ---------------------------------------------------------------------------
// The bundle seam. Default: key passthrough (see Messages.h).
// ---------------------------------------------------------------------------

spd::String defaultBackendGet(const char* key) { return spd::String(key); }

Messages::GetFn g_backend = &defaultBackendGet;

// Java :128-135:
//   key = c.getName().replace("com.shatteredpixel.shatteredpixeldungeon.", "");
//   key += "." + k;
//   ... getFromBundle(key.toLowerCase(Locale.ENGLISH))
//
// Deliberately implemented over raw bytes (std::string), NOT
// String::replace/String::toLowerCase: those two are defined in
// java_string.cpp, and that TU also defines split/replaceAll/replaceFirst,
// which reference spd::Pattern -- and java_regex.cpp is not landed, so any
// object pulling java_string.cpp.obj cannot link (same rationale as
// Integer::toString's std::to_string body). The scan below is Java's
// replace-all with an empty target (non-overlapping, left to right);
// Locale.ENGLISH lowercasing over these ASCII-only keys is exactly an A-Z
// byte fold, with UTF-8 bytes (>= 0x80) passing through untouched.
spd::String keyFor(const spd::Bundlable& b, const char* k) {
	SPD_ASSERT(k != nullptr, "Messages::get with a null local key");
	static const char PREFIX[] = "com.shatteredpixel.shatteredpixeldungeon.";
	const size_t PREFIX_LEN = sizeof(PREFIX) - 1;

	std::string key(b.javaClassName());
	std::string out;
	size_t i = 0;
	for (size_t hit; (hit = key.find(PREFIX, i)) != std::string::npos;) {
		out.append(key, i, hit - i);
		i = hit + PREFIX_LEN;  // empty target: nothing to append
	}
	out.append(key, i, std::string::npos);
	out.push_back('.');
	out.append(k);
	for (char& c : out) {
		if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
	}
	return spd::String(std::move(out));
}

// ---------------------------------------------------------------------------
// String.format(Locale.ENGLISH, fmt, args) subset. See Messages.h for the
// verb table, the catchable-vs-port-gap split, and the retirement condition.
// ---------------------------------------------------------------------------

// Decimal digits of a long long; std::to_string is locale-free and
// deterministic (same call Statistics.cpp:139 already makes).
std::string toDecimal(long long v) { return std::to_string(v); }

// Java %,d: English grouping, a comma every three digits, sign untouched.
std::string groupEnglish(const std::string& body) {
	const size_t start =
		(!body.empty() && (body[0] == '-' || body[0] == '+')) ? 1 : 0;
	std::string out;
	size_t n = body.size() - start;
	size_t lead = n % 3;
	size_t i = start;
	if (lead == 0 && n > 0) lead = 3;
	out.append(body, 0, start);
	for (size_t k = 0; k < lead; ++k) out.push_back(body[i++]);
	while (i < body.size()) {
		out.push_back(',');
		out.append(body, i, 3);
		i += 3;
	}
	return out;
}

// Java width/flags: right-justify with spaces by default, '-' left-justifies,
// '0' zero-pads numbers after the sign.
std::string padToWidth(const std::string& body, size_t width, bool leftJust,
                       bool zeroPad) {
	if (body.size() >= width) return body;
	std::string out;
	if (leftJust) {
		out = body;
		out.append(width - body.size(), ' ');
	} else if (zeroPad) {
		const size_t signLen =
			(!body.empty() && (body[0] == '-' || body[0] == '+')) ? 1 : 0;
		out.append(body, 0, signLen);
		out.append(width - body.size(), '0');
		out.append(body, signLen, body.size() - signLen);
	} else {
		out.append(width - body.size(), ' ');
		out += body;
	}
	return out;
}

// Java String.valueOf(arg) for the kinds %s can meet. FLOATING is the port
// gap (String.valueOf(double) is FloatingDecimal, unported; no ported call
// site formats a bare double into a message).
std::string valueOfStringArg(const spd::FormatArg& a) {
	switch (a.kind) {
		case spd::FormatArg::STRING:
			return a.s.str();
		case spd::FormatArg::INTEGRAL:
			return toDecimal(a.i);
		case spd::FormatArg::BOOLEAN:
			return a.b ? "true" : "false";
		case spd::FormatArg::CHAR: {
			std::string out;
			utf8Append(out, a.c);
			return out;
		}
		case spd::FormatArg::FLOATING:
			spd::throwJavaException(
				"UnsupportedOperationException",
				"Messages: %%s of a floating value needs Java's "
				"String.valueOf(double) (FloatingDecimal), which is not "
				"ported. Pass Messages::decimalFormat output or extend the "
				"formatter when a call site needs this.");
	}
	return std::string();  // unreachable
}

// The engine. Java-parity failure modes return the format string unformatted
// after spd::javaLog, exactly what Messages.java:170-175's catch does.
spd::String formatJavaSubset(const spd::String& fmt, const spd::FormatArg* args,
                             std::size_t count) {
	const std::string& f = fmt.str();
	std::string out;
	std::size_t next = 0;  // ordinary (sequential) argument index
	std::size_t i = 0;

	while (i < f.size()) {
		if (f[i] != '%') {
			out.push_back(f[i]);
			++i;
			continue;
		}
		++i;
		if (i >= f.size()) {
			spd::javaLog("Messages: trailing '%%' in \"%s\"", f.c_str());
			return fmt;
		}
		if (f[i] == '%') {
			out.push_back('%');
			++i;
			continue;
		}

		// Optional explicit argument index: digits '$'.
		std::size_t argIdx = 0;
		bool explicitIdx = false;
		{
			std::size_t j = i, v = 0, digits = 0;
			while (j < f.size() && f[j] >= '0' && f[j] <= '9') {
				v = v * 10 + static_cast<std::size_t>(f[j] - '0');
				++digits;
				++j;
			}
			if (digits > 0 && j < f.size() && f[j] == '$') {
				if (v == 0) {
					spd::javaLog("Messages: %%0$ index in \"%s\"", f.c_str());
					return fmt;
				}
				argIdx = v - 1;
				explicitIdx = true;
				i = j + 1;
			}
		}

		// Flags the message corpus uses: ',', '-', '0'.
		bool commaFlag = false, leftJust = false, zeroPad = false;
		while (i < f.size()) {
			if (f[i] == ',') {
				commaFlag = true;
				++i;
			} else if (f[i] == '-') {
				leftJust = true;
				++i;
			} else if (f[i] == '0') {
				zeroPad = true;
				++i;
			} else {
				break;
			}
		}

		// Width.
		std::size_t width = 0;
		while (i < f.size() && f[i] >= '0' && f[i] <= '9') {
			width = width * 10 + static_cast<std::size_t>(f[i] - '0');
			++i;
		}

		// Precision. Only %s uses it (as a truncation); on 'd' Java throws
		// IllegalFormatPrecisionException, which Messages.format catches.
		std::size_t precision = 0;
		bool hasPrecision = false;
		if (i < f.size() && f[i] == '.') {
			hasPrecision = true;
			++i;
			while (i < f.size() && f[i] >= '0' && f[i] <= '9') {
				precision = precision * 10 +
				            static_cast<std::size_t>(f[i] - '0');
				++i;
			}
		}

		if (i >= f.size()) {
			spd::javaLog("Messages: conversion cut off in \"%s\"", f.c_str());
			return fmt;
		}
		const char conv = f[i];
		++i;

		if (!explicitIdx) argIdx = next++;
		if (argIdx >= count) {
			spd::javaLog("Messages: missing argument %zu in \"%s\"", argIdx,
			             f.c_str());
			return fmt;
		}
		const spd::FormatArg& a = args[argIdx];

		std::string body;
		switch (conv) {
			case 's':
				body = valueOfStringArg(a);
				if (hasPrecision && precision < body.size()) {
					// Java truncates by UTF-16 code units; the corpus is
					// ASCII, so byte truncation is the same thing.
					body.resize(precision);
				}
				break;
			case 'd':
				if (a.kind != spd::FormatArg::INTEGRAL) {
					spd::javaLog("Messages: %d of a non-integer in \"%s\"",
					             f.c_str());
					return fmt;
				}
				if (hasPrecision) {
					spd::javaLog("Messages: precision on %%d in \"%s\"",
					             f.c_str());
					return fmt;
				}
				body = toDecimal(a.i);
				if (commaFlag) body = groupEnglish(body);
				break;
			case 'f':
				// PORT GAP, not a Java error (Java formats %f happily): abort
				// loudly rather than emit a half-template.
				spd::throwJavaException(
					"UnsupportedOperationException",
					"Messages: %%f is not ported (no ported call site formats "
					"a float into a message). Extend this engine, or switch "
					"Messages to compat/java_format.h's String::format once "
					"that TU lands. Format was \"%s\".", f.c_str());
			default:
				spd::javaLog("Messages: unknown conversion %%%c in \"%s\"",
				             conv, f.c_str());
				return fmt;
		}

		out += padToWidth(body, width, leftJust, zeroPad);
	}
	return spd::String(std::move(out));
}

// ---------------------------------------------------------------------------
// decimalFormat("#.##"). The composite the header comment derives: round the
// EXACT decimal expansion at the 2-fraction-digit position, half-even, ties
// only where the expansion ends exactly at the dropped 5. Everything below
// is integer and string arithmetic -- no float ops after the bit unpack, so
// no fast-math hazard can reach it.
// ---------------------------------------------------------------------------

// d is a nonempty decimal digit string; multiply by m (2..5) in place.
void multiplyDigits(std::string& d, unsigned m) {
	unsigned carry = 0;
	for (int i = static_cast<int>(d.size()) - 1; i >= 0; --i) {
		const unsigned v = static_cast<unsigned>(d[i] - '0') * m + carry;
		d[static_cast<size_t>(i)] = static_cast<char>('0' + v % 10);
		carry = v / 10;
	}
	while (carry) {
		d.insert(d.begin(), static_cast<char>('0' + carry % 10));
		carry /= 10;
	}
}

spd::String formatHashDotHashHash(double number) {
	// Java DecimalFormat's non-finite specials (DecimalFormatSymbols English:
	// NaN, and U+221E for infinity, with the minus sign).
	if (std::isnan(number)) return spd::String("NaN");
	const bool neg = std::signbit(number);
	if (std::isinf(number)) {
		return neg ? spd::String("-\xE2\x88\x9E") : spd::String("\xE2\x88\x9E");
	}

	// IEEE-754 binary64 unpack. value = mant * 2^e2, exact.
	uint64_t bits = 0;
	std::memcpy(&bits, &number, sizeof bits);
	const uint64_t frac = bits & ((1ull << 52) - 1);
	const int expField = static_cast<int>((bits >> 52) & 0x7FF);

	uint64_t mant;
	int e2;
	if (expField == 0) {
		mant = frac;      // subnormal (or zero): no implicit bit
		e2 = -1074;
	} else {
		mant = frac | (1ull << 52);
		e2 = expField - 1075;
	}

	// Exact expansion into a digit string plus the decimal point position:
	//   e2 >= 0: digits = mant * 2^e2            (integer; point after it)
	//   e2  < 0: digits = mant * 5^-e2, value = digits * 10^e2
	//            (point sits e2 places before the end of the string)
	std::string digits = std::to_string(mant);
	if (e2 >= 0) {
		for (int k = 0; k < e2; ++k) multiplyDigits(digits, 2);
	} else {
		for (int k = 0; k < -e2; ++k) multiplyDigits(digits, 5);
	}
	const int len = static_cast<int>(digits.size());
	const int pointPos = (e2 >= 0) ? len : len + e2;
	// Digit j (0-based) has decimal position pointPos-1-j; the ones digit is
	// position 0, the first fraction digit is -1.

	// Round at the 2-fraction-digit position.
	bool roundUp = false;
	const int jDrop = pointPos + 2;  // index of the digit at position -3
	if (jDrop >= 0 && jDrop < len) {
		const char d = digits[jDrop];
		if (d > '5') {
			roundUp = true;
		} else if (d == '5') {
			bool tailNonZero = false;
			for (int j = jDrop + 1; j < len; ++j) {
				if (digits[j] != '0') {
					tailNonZero = true;
					break;
				}
			}
			if (tailNonZero) {
				roundUp = true;  // strictly past the midpoint
			} else {
				// Exact tie: half-even on the kept digit at position -2
				// (an absent digit reads as '0', which is even).
				char kept = '0';
				const int jKeep = pointPos + 1;
				if (jKeep >= 0 && jKeep < len) kept = digits[jKeep];
				roundUp = (kept - '0') % 2 == 1;
			}
		}
	}

	// The kept prefix (positions >= -2), zero-extended down to position -2,
	// then the rounding increment with carry.
	std::string n;
	int keptCount = pointPos + 2;
	if (keptCount > len) keptCount = len;
	if (keptCount > 0) {
		n.assign(digits, 0, static_cast<size_t>(keptCount));
		while (static_cast<int>(n.size()) < pointPos + 2) n.push_back('0');
		if (roundUp) {
			int i = static_cast<int>(n.size()) - 1;
			for (; i >= 0; --i) {
				if (n[static_cast<size_t>(i)] == '9') {
					n[static_cast<size_t>(i)] = '0';
					continue;
				}
				++n[static_cast<size_t>(i)];
				break;
			}
			if (i < 0) n.insert(n.begin(), '1');  // 999.995 -> "1000"
		}
	} else {
		// Every digit is below position -2: rounding can only produce a
		// single 1 at position -2 (0.005 -> "0.01").
		if (roundUp) n = "1";
	}

	// Split into 2 fraction digits, strip trailing zeros, no trailing point;
	// a zero magnitude prints "0"/"-0" (sign preserved, as the JDK probes
	// pin: -1e-9 -> "-0", -0.0 -> "-0").
	std::string mag;
	if (n.empty()) {
		mag = "0";
	} else {
		std::string padded = n;
		if (padded.size() < 2) padded.insert(padded.begin(), 2 - padded.size(), '0');
		std::string intPart = padded.substr(0, padded.size() - 2);
		if (intPart.empty()) intPart = "0";
		std::string fracPart = padded.substr(padded.size() - 2);
		while (!fracPart.empty() && fracPart.back() == '0') fracPart.pop_back();
		mag = intPart;
		if (!fracPart.empty()) {
			mag.push_back('.');
			mag += fracPart;
		}
	}
	if (neg) mag.insert(mag.begin(), '-');
	return spd::String(std::move(mag));
}

}  // namespace

void Messages::setBackend(GetFn fn) {
	g_backend = fn ? fn : &defaultBackendGet;
}

// ---------------------------------------------------------------------------
// Resource grabbing (:119-149). The superclass walk is not ported
// (Messages.h); a miss is NO_TEXT_FOUND directly.
// ---------------------------------------------------------------------------

spd::String Messages::get(const char* key) {
	SPD_ASSERT(key != nullptr, "Messages::get with a null key");
	const spd::String v = g_backend(key);
	return v.isEmpty() ? spd::String(NO_TEXT_FOUND) : v;
}

spd::String Messages::get(const spd::Bundlable& b, const char* k) {
	const spd::String v = g_backend(keyFor(b, k).c_str());
	return v.isEmpty() ? spd::String(NO_TEXT_FOUND) : v;
}

spd::String Messages::getArgs(const char* key, const spd::FormatArg* args,
                              std::size_t count) {
	const spd::String v = g_backend(key);
	if (v.isEmpty()) return spd::String(NO_TEXT_FOUND);
	if (count == 0) return v;
	return formatJavaSubset(v, args, count);
}

spd::String Messages::getArgs(const spd::Bundlable& b, const char* k,
                              const spd::FormatArg* args, std::size_t count) {
	const spd::String v = g_backend(keyFor(b, k).c_str());
	if (v.isEmpty()) return spd::String(NO_TEXT_FOUND);
	if (count == 0) return v;
	return formatJavaSubset(v, args, count);
}

// ---------------------------------------------------------------------------
// decimalFormat (:180-185).
// ---------------------------------------------------------------------------

spd::String Messages::decimalFormat(const char* format, double number) {
	if (std::strcmp(format, "#.##") != 0) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Messages::decimalFormat(\"%s\"): only \"#.##\" is ported (the "
			"full java.text.DecimalFormat pattern language is not, and no "
			"ported call site uses another pattern). Extend here when one "
			"does.", format);
	}
	return formatHashDotHashHash(number);
}

}  // namespace messages
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
