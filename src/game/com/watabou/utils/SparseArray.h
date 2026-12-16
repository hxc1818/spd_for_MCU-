// SPD C++17 port -- com.watabou.utils.SparseArray (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/SparseArray.java
//
// SparseArray extends libGDX's IntMap<T>, adding `synchronized` and two adapters:
// keyArray() (Java int[]) and valueList() (java.util.List<T>). The Java class
// itself adds no storage, so the port has to supply the IntMap surface that the
// game actually uses: put / get(key) / get(key, default) / remove / clear /
// containsKey / size / keys / values.
//
// WHY NOT spd::HashMap<int,T>: libGDX IntMap iterates its key table in bucket
// order, and for the keys SPD stores (small non-negative ints) that is
// ascending key order. Iteration order is observable -- `Level.save` writes
// heaps.valueList() into the bundle, and `Dungeon` walks droppedItems.keyArray()
// -- so the order is part of the data. A sorted-by-key vector reproduces it
// exactly and deterministically, and it is cheaper for the sizes involved
// (a level has tens of heap cells, not thousands).
//
// `size` IS A FIELD, NOT A METHOD. The Java source reads
// `Statistics.floorsExplored.size` (Rankings.java:216), so the port must expose
// an int member named `size`; a size() method would not compile at that call
// site. This is the Java name kept exactly, per board rule #3.
#
// `synchronized`: the port is single-threaded by design (same decision as
// Random.cpp); no locking is added.
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <type_traits>
#include <vector>

#include "compat/compat.h"
#include "compat/java_list.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

template <class T>
class SparseArray {
public:
	// Java: IntMap's `public int size`. Public and mutable, exactly as libGDX
	// leaves it; the accessors below keep it correct.
	int size = 0;

	SparseArray() = default;

	// Java: @Override public synchronized T put(int key, T value)
	// Returns the *previous* value, or a default-constructed T for a new key
	// (Java returns null; use containsKey to distinguish, as the Java code does).
	T put(int key, const T& value) {
		const size_t i = lowerBound(key);
		if (i < e_.size() && e_[i].key == key) {
			T old = e_[i].value;
			e_[i].value = value;
			return old;
		}
		e_.insert(e_.begin() + static_cast<std::ptrdiff_t>(i), Entry(key, value));
		size++;
		return T();
	}

	// Java: T get(int key) -- IntMap returns a *reference*, either to the stored
	// object or to null. Two consequences, both load-bearing:
	//
	//   * The return is a REFERENCE, because Java call sites mutate through it:
	//       Dungeon.java:522  ArrayList<Item> dropped = droppedItems.get(depth);
	//       m.get(3).add(item);            <- must grow the stored list
	//     Returning T by value here would compile and silently mutate a
	//     temporary. That bug was caught by test_sparsearray.cpp, not by reading.
	//
	//   * A MISSING key yields null in Java, and SPD leans on that:
	//       Hero.java:1022  Dungeon.level.plants.get(cell) == null
	//     For an element type that can represent null -- spd::Ref<T>, i.e.
	//     std::shared_ptr -- a static null instance is returned, which is exactly
	//     Java's null and compares equal to nullptr.
	//
	//     For a *value* element type (float, ArrayList<Item>) null is not
	//     representable, so a missing key is a port bug: the Java code either
	//     dereferences the null immediately (NPE) or guards it with containsKey.
	//     That is an assertion here rather than a silent empty value, because a
	//     silent default is how a pooled scratch buffer quietly becomes shared
	//     game state. Value-type call sites must use containsKey/tryGet/get(k,def),
	//     which is the same rule src/compat/java_map.h already documents.
	T& get(int key) {
		const size_t i = lowerBound(key);
		if (i < e_.size() && e_[i].key == key) {
			return e_[i].value;
		}
		return missing();
	}

	const T& get(int key) const {
		const size_t i = lowerBound(key);
		if (i < e_.size() && e_[i].key == key) {
			return e_[i].value;
		}
		return missing();
	}

	// Java's `map.get(k) != null` idiom, spelled as a pointer: nullptr when the
	// key is absent, otherwise the stored object. This is the form to use where
	// the Java code genuinely tests for null on a value element type.
	T* find(int key) {
		const size_t i = lowerBound(key);
		if (i < e_.size() && e_[i].key == key) {
			return &e_[i].value;
		}
		return nullptr;
	}

	const T* find(int key) const {
		const size_t i = lowerBound(key);
		if (i < e_.size() && e_[i].key == key) {
			return &e_[i].value;
		}
		return nullptr;
	}

	// Java: @Override public synchronized T get(int key, T defaultValue)
	T get(int key, const T& defaultValue) const {
		const size_t i = lowerBound(key);
		if (i < e_.size() && e_[i].key == key) {
			return e_[i].value;
		}
		return defaultValue;
	}

	// Java: @Override public synchronized T remove(int key)
	T remove(int key) {
		const size_t i = lowerBound(key);
		if (i < e_.size() && e_[i].key == key) {
			T old = e_[i].value;
			e_.erase(e_.begin() + static_cast<std::ptrdiff_t>(i));
			size--;
			return old;
		}
		return T();
	}

	bool containsKey(int key) const {
		const size_t i = lowerBound(key);
		return i < e_.size() && e_[i].key == key;
	}

	// Java: IntMap.clear()
	void clear() {
		e_.clear();
		size = 0;
	}

	bool isEmpty() const { return size == 0; }

	// Java: public synchronized int[] keyArray()
	//   return keys().toArray().toArray();
	// Ascending key order (see the header note). A std::vector<int> is the C++
	// stand-in for Java int[] and supports `for (int d : ...)` as the Java code
	// does.
	std::vector<int> keyArray() const {
		std::vector<int> out;
		out.reserve(e_.size());
		for (size_t i = 0; i < e_.size(); i++) {
			out.push_back(e_[i].key);
		}
		return out;
	}

	// Java: public synchronized List<T> valueList()
	//   return Arrays.asList(values().toArray().toArray());
	// Values in the same ascending-key order as keyArray().
	spd::ArrayList<T> valueList() const {
		spd::ArrayList<T> out;
		for (size_t i = 0; i < e_.size(); i++) {
			out.add(e_[i].value);
		}
		return out;
	}

	// libGDX IntMap also exposes keys()/values() as array views. They are
	// deliberately NOT provided: SPD only ever uses keyArray()/valueList(), and a
	// reference-returning keys() would need a cache member whose lifetime the
	// caller cannot see. Add them when a call site actually needs them.

private:
	struct Entry {
		int key;
		T value;
		Entry(int k, const T& v) : key(k), value(v) {}
	};

	// First index whose key >= `key`; the vector is always sorted by key.
	size_t lowerBound(int key) const {
		size_t lo = 0, hi = e_.size();
		while (lo < hi) {
			const size_t mid = lo + (hi - lo) / 2;
			if (e_[mid].key < key) {
				lo = mid + 1;
			} else {
				hi = mid;
			}
		}
		return lo;
	}

	// The null a Java miss returns. One static shared instance so the reference
	// stays valid forever and `get(k) == nullptr` works for Ref<T>. It is
	// function-local and const after initialisation, so no caller can write
	// through it.
	//
	// For a value element type the null is not representable. `nullFor<T>` is
	// therefore SFINAE'd: it exists only for types constructible from nullptr
	// (spd::Ref<T>), and `missing()` asserts for everything else. Value types must
	// go through get(k, default) / containsKey / find, which is the same contract
	// java_map.h documents for HashMap.
	template <class U = T>
	static typename std::enable_if<
		std::is_constructible<U, std::nullptr_t>::value, U&>::type
	nullFor() {
		static U s_null = U(nullptr);
		return s_null;
	}

	template <class U = T>
	static typename std::enable_if<
		!std::is_constructible<U, std::nullptr_t>::value, U&>::type
	nullFor() {
		missingAssert();
		// Unreachable: missingAssert() does not return. The static exists only to
		// give the compiler something to bind to after the noreturn call.
		static U s_dummy{};
		return s_dummy;
	}

	static T& missing() { return nullFor(); }

	// A value-type miss. Java returned null and the next line either NPE'd or the
	// Java code was wrong to take this path, so this is fatal rather than a
	// silent T{} -- a silent default would hand out a reference to a static
	// empty object that a caller can mutate, and two unrelated levels would then
	// share it.
	//
	// Defined here, not out of line: a template's members are only instantiated
	// on use, so an out-of-line definition leaves every element type that
	// SparseArray.cpp did not explicitly instantiate with an undefined symbol
	// at link time (char32_t was exactly that case). In-class it is implicitly
	// inline and every instantiation carries its own definition.
	[[noreturn]] static void missingAssert() {
		// No `typeid(T).name()` -- RTTI is compiled out (-fno-rtti) on every
		// target, so the element type cannot be named at runtime. The message
		// is static and points at the rule instead.
		throwJavaException(
			"NullPointerException",
			"SparseArray::get miss on a value element type: this type cannot "
			"hold Java's null. Use get(key, default), containsKey or find() "
			"instead.");
	}

	std::vector<Entry> e_;
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
