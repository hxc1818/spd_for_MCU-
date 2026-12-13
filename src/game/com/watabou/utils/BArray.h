// SPD C++17 port -- com.watabou.utils.BArray (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/BArray.java
//
// Java's `boolean[]` becomes spd::BoolArray (a std::vector<uint8_t>, NOT
// std::vector<bool>) so that elements behave like real objects: `std::vector<bool>`
// is a bit proxy, and `a[i] = b[i]` through a proxy is a trap in exactly this
// kind of element-wise loop. Java `a.length` becomes `a.size()`.
//
// NAME DEVIATION, unavoidable: Java's `and`, `or` and `not` are C++ *keywords*
// (alternative tokens for &&, || and !), so they cannot be written as member
// names at all. They keep their position and meaning as `and_`, `or_`, `not_`,
// which is the minimum rename that keeps a diff against BArray.java readable.
//
// `result == null` in Java (allocate a fresh array) becomes a null pointer.
#pragma once

#include <cstdint>
#include <initializer_list>
#include <vector>

#include "compat/compat.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

// Java `boolean[]`, element type widened to a byte so that it is a real object
// (see the note above). 0 == false, 1 == true; nothing else is ever stored.
using BoolArray = std::vector<uint8_t>;

class BArray {
public:
	// Java:
	//   private static boolean[] falseArray;
	//   public static void setFalse( boolean[] toBeFalse ) {
	//       if (falseArray == null || falseArray.length < toBeFalse.length)
	//           falseArray = new boolean[toBeFalse.length];
	//       System.arraycopy(falseArray, 0, toBeFalse, 0, toBeFalse.length);
	//   }
	// Keeps a grow-only zeroed scratch buffer, exactly like Java's static cache
	// (the Java comment says this is much faster than allocating). The buffer is
	// a function-local static so there is no static-initialisation-order problem.
	static void setFalse(BoolArray& toBeFalse);

	// Java: public static boolean[] and( boolean[] a, boolean[] b, boolean[] result )
	static BoolArray and_(const BoolArray& a, const BoolArray& b, BoolArray* result = nullptr);
	// Reference form so the Java call site `BArray.and( passable, openSpace, passable )`
	// translates to `and_(passable, openSpace, passable)` with no `&` to remember.
	static BoolArray and_(const BoolArray& a, const BoolArray& b, BoolArray& result);

	// Java: public static boolean[] or( boolean[] a, boolean[] b, boolean[] result )
	//   { return or( a, b, 0, a.length, result ); }
	static BoolArray or_(const BoolArray& a, const BoolArray& b, BoolArray* result = nullptr);
	static BoolArray or_(const BoolArray& a, const BoolArray& b, BoolArray& result);

	// Java: public static boolean[] or( boolean[] a, boolean[] b, int offset, int length, boolean[] result )
	//
	// The offset/length form is used in earnest by Dungeon.java:931 etc.
	//   BArray.or( level.visited, level.heroFOV, pos, width, level.visited );
	// where offset != 0 AND result is one of the inputs. That works in Java only
	// because `result` is non-null there, so the `new boolean[length]` branch is
	// never taken; writing outside [0,length) is fine because the buffer is the
	// caller's full-size array. The port reproduces that: a supplied buffer is
	// used as-is whenever it is large enough, so overlapping in/out (the common
	// case, a |= b in place) is exactly the Java behaviour.
	static BoolArray or_(const BoolArray& a, const BoolArray& b, int offset, int length,
	                     BoolArray* result = nullptr);
	static BoolArray or_(const BoolArray& a, const BoolArray& b, int offset, int length,
	                     BoolArray& result);

	// Java: public static boolean[] not( boolean[] a, boolean[] result )
	static BoolArray not_(const BoolArray& a, BoolArray* result = nullptr);
	static BoolArray not_(const BoolArray& a, BoolArray& result);

	// Java: public static boolean[] is( int[] a, boolean[] result, int v1 )
	static BoolArray is(const std::vector<int32_t>& a, int v1, BoolArray* result = nullptr);
	static BoolArray is(const std::vector<int32_t>& a, int v1, BoolArray& result);

	// Java: public static boolean[] isOneOf( int[] a, boolean[] result, int... v )
	static BoolArray isOneOf(const std::vector<int32_t>& a, const int32_t* v, int nv,
	                         BoolArray* result = nullptr);
	static BoolArray isOneOf(const std::vector<int32_t>& a, std::initializer_list<int32_t> v,
	                         BoolArray* result = nullptr);
	static BoolArray isOneOf(const std::vector<int32_t>& a, BoolArray& result,
	                         std::initializer_list<int32_t> v);

	// Java: public static boolean[] isNot( int[] a, boolean[] result, int v1 )
	static BoolArray isNot(const std::vector<int32_t>& a, int v1, BoolArray* result = nullptr);
	static BoolArray isNot(const std::vector<int32_t>& a, int v1, BoolArray& result);

	// Java: public static boolean[] isNotOneOf( int[] a, boolean[] result, int... v )
	static BoolArray isNotOneOf(const std::vector<int32_t>& a, const int32_t* v, int nv,
	                            BoolArray* result = nullptr);
	static BoolArray isNotOneOf(const std::vector<int32_t>& a, std::initializer_list<int32_t> v,
	                            BoolArray* result = nullptr);
	static BoolArray isNotOneOf(const std::vector<int32_t>& a, BoolArray& result,
	                            std::initializer_list<int32_t> v);
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
