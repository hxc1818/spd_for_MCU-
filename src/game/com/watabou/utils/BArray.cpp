// SPD C++17 port -- com.watabou.utils.BArray (SPN v4.0.3). See BArray.h.
#include "game/com/watabou/utils/BArray.h"

#include <cstring>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

namespace {

// Java's `if (result == null) result = new boolean[length];`, shared by every
// op below. Returns true when the caller-supplied buffer may be used as-is.
inline bool needAlloc(const BoolArray* result, size_t length) {
	return result == nullptr || result->size() != length;
}

// Java: new boolean[length] -- zero-initialised.
inline BoolArray makeBoolArray(size_t length) { return BoolArray(length, 0); }

// The scratch buffer behind setFalse. Grow-only, zeroed, never read for a value
// other than 0 -- so it behaves exactly like Java's `private static boolean[]
// falseArray`, including its "too short -> replace" growth rule.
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
	// System.arraycopy(falseArray, 0, toBeFalse, 0, toBeFalse.length):
	// copies toBeFalse.length zero bytes over the target.
	if (!toBeFalse.empty()) {
		std::memset(toBeFalse.data(), 0, toBeFalse.size());
	}
}

BoolArray BArray::and_(const BoolArray& a, const BoolArray& b, BoolArray* result) {
	// Java: int length = a.length;
	const size_t length = a.size();

	BoolArray out;
	if (needAlloc(result, length)) {
		out = makeBoolArray(length);
		result = &out;
	}

	// Java reads b[i] with no length check, so a shorter b is an
	// ArrayIndexOutOfBoundsException. Treat it as a port bug (SPD_ASSERT) rather
	// than reading past the end.
	if (b.size() < length) {
		SPD_ASSERT(false, "BArray.and: b shorter than a");
	}

	for (size_t i = 0; i < length; i++) {
		(*result)[i] = (a[i] && b[i]) ? 1 : 0;
	}
	return *result;
}

BoolArray BArray::or_(const BoolArray& a, const BoolArray& b, BoolArray* result) {
	// Java: return or( a, b, 0, a.length, result );
	return or_(a, b, 0, static_cast<int>(a.size()), result);
}

BoolArray BArray::or_(const BoolArray& a, const BoolArray& b, int offset, int length,
                      BoolArray* result) {
	// DELIBERATE, DOCUMENTED DEVIATION: Java allocates `new boolean[length]` and
	// then writes result[offset .. offset+length), so *any* call with offset != 0
	// throws ArrayIndexOutOfBoundsException before returning. Since no successful
	// Java call can have offset != 0, the only faithful-and-safe choice is to
	// size the buffer to offset+length so the same indices are writable; every
	// legal Java call (offset == 0) is bit-identical.
	if (offset < 0 || length < 0) {
		SPD_ASSERT(false, "BArray.or: negative offset/length");
		return result != nullptr ? *result : BoolArray();
	}
	const size_t total = static_cast<size_t>(offset) + static_cast<size_t>(length);
	const size_t end = static_cast<size_t>(offset + length);

	BoolArray out;
	if (result == nullptr || result->size() < end) {
		out = makeBoolArray(total);
		result = &out;
	}

	if (b.size() < end) {
		SPD_ASSERT(false, "BArray.or: b shorter than offset+length");
	}

	for (size_t i = static_cast<size_t>(offset); i < end; i++) {
		(*result)[i] = (a[i] || b[i]) ? 1 : 0;
	}
	return *result;
}

BoolArray BArray::not_(const BoolArray& a, BoolArray* result) {
	const size_t length = a.size();

	BoolArray out;
	if (needAlloc(result, length)) {
		out = makeBoolArray(length);
		result = &out;
	}

	for (size_t i = 0; i < length; i++) {
		(*result)[i] = a[i] ? 0 : 1;
	}
	return *result;
}

BoolArray BArray::is(const std::vector<int32_t>& a, int v1, BoolArray* result) {
	const size_t length = a.size();

	BoolArray out;
	if (needAlloc(result, length)) {
		out = makeBoolArray(length);
		result = &out;
	}

	for (size_t i = 0; i < length; i++) {
		(*result)[i] = (a[i] == v1) ? 1 : 0;
	}
	return *result;
}

BoolArray BArray::isOneOf(const std::vector<int32_t>& a, const int32_t* v, int nv,
                          BoolArray* result) {
	const size_t length = a.size();

	BoolArray out;
	if (needAlloc(result, length)) {
		out = makeBoolArray(length);
		result = &out;
	}

	// Java: result[i] = false; loop j: if (a[i] == v[j]) { result[i] = true;
	//        break; }  -- the break means the first match wins, which is only
	// observable as an optimisation, but the `false` default is what matters.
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

BoolArray BArray::isNot(const std::vector<int32_t>& a, int v1, BoolArray* result) {
	const size_t length = a.size();

	BoolArray out;
	if (needAlloc(result, length)) {
		out = makeBoolArray(length);
		result = &out;
	}

	for (size_t i = 0; i < length; i++) {
		(*result)[i] = (a[i] != v1) ? 1 : 0;
	}
	return *result;
}

BoolArray BArray::isNotOneOf(const std::vector<int32_t>& a, const int32_t* v, int nv,
                             BoolArray* result) {
	const size_t length = a.size();

	BoolArray out;
	if (needAlloc(result, length)) {
		out = makeBoolArray(length);
		result = &out;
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

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
