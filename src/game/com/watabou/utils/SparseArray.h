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

	// Java: T get(int key) -- IntMap returns null for a missing key, which is
	// T() here (nullptr for Ref<T>, 0 for ints). Check containsKey first when
	// the difference matters, as the shim header also warns.
	T get(int key) const {
		const size_t i = lowerBound(key);
		if (i < e_.size() && e_[i].key == key) {
			return e_[i].value;
		}
		return T();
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

	// libGDX IntMap.keys() / values() as plain accessors, for port code that
	// wants to walk both arrays without copying.
	const std::vector<int>& keys() const {
		keysCache_ = keyArray();
		return keysCache_;
	}
	const std::vector<T>& values() const {
		// Built directly rather than via valueList().vec(): valueList() returns
		// the ArrayList *by value*, so taking .vec() of the temporary would be a
		// dangling reference.
		valuesCache_.clear();
		valuesCache_.reserve(e_.size());
		for (size_t i = 0; i < e_.size(); i++) {
			valuesCache_.push_back(e_[i].value);
		}
		return valuesCache_;
	}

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

	std::vector<Entry> e_;
	// Backing storage for keys()/values() so they can return a reference like
	// libGDX's array views, without the caller having to own a vector.
	mutable std::vector<int> keysCache_;
	mutable std::vector<T> valuesCache_;
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
