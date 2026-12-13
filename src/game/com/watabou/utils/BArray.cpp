// SPD C++17 port -- com.watabou.utils.BArray (SPN v4.0.3). See BArray.h.
#include "game/com/watabou/utils/BArray.h"

#include <cstring>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

namespace {

// Java's `new boolean[length]` -- zero-initialised.
inline BoolArray makeBoolArray(size_t length) { return BoolArray(length, 0); }

// The scratch buffer behind setFalse. Grow-only, zeroed, never written, so it
// behaves exactly like Java's `private static boolean[] falseArray`, including
// its "too short -> replace" growth rule. Function-local static, so there is no
// static-initialisation-order problem.
BoolArray& scratch() {
	static BoolArray s_falseArray;
	return s_falseArray;
}

}  // namespace

void BArray::setFalse(BoolArray& toBeFalse) {
	BoolArray& f = scratch();
	if (f.size() < toBeFalse.size()) {
		f.assign(toBeFalse.size(), 0);
	}
	// System.arraycopy(falseArray, 0, toBeFalse, 0, toBeFalse.length) copies
	// toBeFalse.length elements, and every one of them is false, so memset is
	// exact rather than an approximation.
	if (!toBeFalse.empty()) {
		std::memset(toBeFalse.data(), 0, toBeFalse.size());
	}
}

// --- and -------------------------------------------------------------------

BoolArray BArray::and_(const BoolArray& a, const BoolArray& b, BoolArray* result) {
	// Java: int length = a.length;
	const size_t length = a.size();

	BoolArray local;
	if (result == nullptr) {
		local = makeBoolArray(length);
		result = &local;
	} else if (result->size() < length) {
		// Java would throw ArrayIndexOutOfBoundsException; a short buffer from a
		// caller is a port bug, not a recoverable state.
		SPD_ASSERT(false, "BArray.and: result shorter than a");
	}

	if (b.size() < length) {
		SPD_ASSERT(false, "BArray.and: b shorter than a");
	}

	for (size_t i = 0; i < length; i++) {
		(*result)[i] = (a[i] && b[i]) ? 1 : 0;
	}
	// Returned by value because the Java signature returns the array. Call sites
	// that ignore the result (`BArray.and(passable, openSpace, passable)`) pay
	// one O(n) copy; call sites that use it get a value with no aliasing
	// surprise. Returning a reference would make `BoolArray r = and_(...)` share
	// the caller's buffer, which is worse.
	return *result;
}

BoolArray BArray::and_(const BoolArray& a, const BoolArray& b, BoolArray& result) {
	return and_(a, b, &result);
}

// --- or --------------------------------------------------------------------

BoolArray BArray::or_(const BoolArray& a, const BoolArray& b, BoolArray* result) {
	// Java: return or( a, b, 0, a.length, result );
	return or_(a, b, 0, static_cast<int>(a.size()), result);
}

BoolArray BArray::or_(const BoolArray& a, const BoolArray& b, BoolArray& result) {
	return or_(a, b, 0, static_cast<int>(a.size()), &result);
}

BoolArray BArray::or_(const BoolArray& a, const BoolArray& b, int offset, int length,
                      BoolArray* result) {
	// Java:
	//   if (result == null) result = new boolean[length];
	//   for (int i=offset; i < offset+length; i++) result[i] = a[i] || b[i];
	//
	// This overload is used in earnest (Dungeon.java:931, and ~20 more):
	//   BArray.or( level.visited, level.heroFOV, pos, width, level.visited );
	// i.e. offset != 0 AND result is also an input. That is legal in Java purely
	// because `result` is non-null, so the `new boolean[length]` branch is never
	// taken and the buffer is the caller's full-size array. Reproduced exactly:
	//   * a supplied buffer is used as-is when it is large enough (no reallocation,
	//     so no aliasing surprise);
	//   * with a null buffer the allocation is offset+length rather than length,
	//     so the same indices exist. Every *successful* Java call writes exactly
	//     the same cells as this does.
	// The element loop runs in increasing i and reads a[i], b[i] before writing
	// result[i], which is the order Java evaluates them in.
	if (offset < 0 || length < 0) {
		SPD_ASSERT(false, "BArray.or: negative offset/length");
		return result != nullptr ? *result : BoolArray();
	}
	const size_t start = static_cast<size_t>(offset);
	const size_t end = start + static_cast<size_t>(length);

	BoolArray local;
	if (result == nullptr) {
		local = makeBoolArray(end);  // offset+length, see above
		result = &local;
	} else if (result->size() < end) {
		SPD_ASSERT(false, "BArray.or: result shorter than offset+length");
	}

	if (b.size() < end) {
		SPD_ASSERT(false, "BArray.or: b shorter than offset+length");
	}

	for (size_t i = start; i < end; i++) {
		(*result)[i] = (a[i] || b[i]) ? 1 : 0;
	}
	return *result;
}

BoolArray BArray::or_(const BoolArray& a, const BoolArray& b, int offset, int length,
                      BoolArray& result) {
	return or_(a, b, offset, length, &result);
}

// --- not -------------------------------------------------------------------

BoolArray BArray::not_(const BoolArray& a, BoolArray* result) {
	const size_t length = a.size();

	BoolArray local;
	if (result == nullptr) {
		local = makeBoolArray(length);
		result = &local;
	} else if (result->size() < length) {
		SPD_ASSERT(false, "BArray.not: result shorter than a");
	}

	for (size_t i = 0; i < length; i++) {
		(*result)[i] = a[i] ? 0 : 1;
	}
	return *result;
}

BoolArray BArray::not_(const BoolArray& a, BoolArray& result) {
	return not_(a, &result);
}

// --- is / isNot / isOneOf / isNotOneOf -------------------------------------

BoolArray BArray::is(const std::vector<int32_t>& a, int v1, BoolArray* result) {
	const size_t length = a.size();

	BoolArray local;
	if (result == nullptr) {
		local = makeBoolArray(length);
		result = &local;
	} else if (result->size() < length) {
		SPD_ASSERT(false, "BArray.is: result shorter than a");
	}

	for (size_t i = 0; i < length; i++) {
		(*result)[i] = (a[i] == v1) ? 1 : 0;
	}
	return *result;
}

BoolArray BArray::is(const std::vector<int32_t>& a, int v1, BoolArray& result) {
	return is(a, v1, &result);
}

BoolArray BArray::isOneOf(const std::vector<int32_t>& a, const int32_t* v, int nv,
                          BoolArray* result) {
	const size_t length = a.size();

	BoolArray local;
	if (result == nullptr) {
		local = makeBoolArray(length);
		result = &local;
	} else if (result->size() < length) {
		SPD_ASSERT(false, "BArray.isOneOf: result shorter than a");
	}

	// Java: result[i] = false; loop j: if (a[i] == v[j]) { result[i] = true;
	//        break; } -- the break means the first match wins; the `false`
	// default is what is observable for a non-matching element.
	for (size_t i = 0; i < length; i++) {
		(*result)[i] = 0;
		for (int j = 0; j < nv; j++) {
			if (a[i] == v[j]) {
				(*result)[i] = 1;
				break;
			}
		}
	}
	return *result;
}

BoolArray BArray::isOneOf(const std::vector<int32_t>& a, std::initializer_list<int32_t> v,
                          BoolArray* result) {
	return isOneOf(a, v.begin(), static_cast<int>(v.size()), result);
}

BoolArray BArray::isOneOf(const std::vector<int32_t>& a, BoolArray& result,
                          std::initializer_list<int32_t> v) {
	return isOneOf(a, v.begin(), static_cast<int>(v.size()), &result);
}

BoolArray BArray::isNot(const std::vector<int32_t>& a, int v1, BoolArray* result) {
	const size_t length = a.size();

	BoolArray local;
	if (result == nullptr) {
		local = makeBoolArray(length);
		result = &local;
	} else if (result->size() < length) {
		SPD_ASSERT(false, "BArray.isNot: result shorter than a");
	}

	for (size_t i = 0; i < length; i++) {
		(*result)[i] = (a[i] != v1) ? 1 : 0;
	}
	return *result;
}

BoolArray BArray::isNot(const std::vector<int32_t>& a, int v1, BoolArray& result) {
	return isNot(a, v1, &result);
}

BoolArray BArray::isNotOneOf(const std::vector<int32_t>& a, const int32_t* v, int nv,
                             BoolArray* result) {
	const size_t length = a.size();

	BoolArray local;
	if (result == nullptr) {
		local = makeBoolArray(length);
		result = &local;
	} else if (result->size() < length) {
		SPD_ASSERT(false, "BArray.isNotOneOf: result shorter than a");
	}

	// Java: result[i] = true; loop j: if (a[i] == v[j]) { result[i] = false;
	//        break; }
	for (size_t i = 0; i < length; i++) {
		(*result)[i] = 1;
		for (int j = 0; j < nv; j++) {
			if (a[i] == v[j]) {
				(*result)[i] = 0;
				break;
			}
		}
	}
	return *result;
}

BoolArray BArray::isNotOneOf(const std::vector<int32_t>& a, std::initializer_list<int32_t> v,
                             BoolArray* result) {
	return isNotOneOf(a, v.begin(), static_cast<int>(v.size()), result);
}

BoolArray BArray::isNotOneOf(const std::vector<int32_t>& a, BoolArray& result,
                             std::initializer_list<int32_t> v) {
	return isNotOneOf(a, v.begin(), static_cast<int>(v.size()), &result);
}

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
