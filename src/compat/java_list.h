// SPD C++17 port -- java.util.ArrayList.
//
// Storage is std::vector<T>, elements owned by value. For Ref<T> element types
// that is exactly Java semantics (the list owns the reference, copying the list
// copies the references); for value types it is a deep copy, which is what we
// want for String/int/etc.
//
// Java-signature notes:
//   - get() returns T& (a reference into the list), like Java's reference
//     return, so `list.get(i).hp -= 5` compiles and mutates in place.
//   - remove(int) returns the removed element by value; remove(Object) returns
//     bool. As in Java, remove(5) on an ArrayList<Integer> means *index* 5;
//     we resolve that the same way (the index overload wins for integral T).
//   - set(i, v) returns the previous element.
//   - sort() with no comparator requires operator< on T (Java's Comparable).
#pragma once

#include "compat.h"

#include <vector>
#include <algorithm>
#include <type_traits>
#include <initializer_list>
#include <utility>

namespace spd {

template <class T>
class ArrayList {
public:
    using value_type = T;
    using iterator = typename std::vector<T>::iterator;
    using const_iterator = typename std::vector<T>::const_iterator;

    ArrayList() = default;
    ArrayList(std::initializer_list<T> init) : v_(init) {}
    explicit ArrayList(int initialCapacity) { if (initialCapacity > 0) v_.reserve(static_cast<size_t>(initialCapacity)); }
    // Java's `new ArrayList<>(otherCollection)` copy-from-any-collection ctor.
    //
    // SFINAE-constrained, NOT a bare `template <class C>`. An unconstrained
    // version also matches `ArrayList<T> x(nullptr)`, deducing
    // C = std::nullptr_t, and then `c.begin()` fails:
    //   error: member reference base type 'const std::nullptr_t' is not a
    //          structure or union
    // clang reports it, gcc did not - so this only showed up on the clang leg.
    // Requiring begin()/end() keeps the Java meaning ("copy this collection")
    // and makes anything else fall through to a different ctor or fail loudly.
    template <class C,
              class = decltype(std::declval<const C&>().begin()),
              class = decltype(std::declval<const C&>().end())>
    explicit ArrayList(const C& c) : v_(c.begin(), c.end()) {}

    // --- Java List API ----------------------------------------------------
    int size() const { return static_cast<int>(v_.size()); }
    bool isEmpty() const { return v_.empty(); }

    void add(const T& e) { v_.push_back(e); }
    void add(T&& e) { v_.push_back(std::move(e)); }
    void add(int index, const T& e) { checkIndexForAdd(index); v_.insert(v_.begin() + index, e); }

    T& get(int index) { checkIndex(index); return v_[static_cast<size_t>(index)]; }
    const T& get(int index) const { checkIndex(index); return v_[static_cast<size_t>(index)]; }

    T set(int index, const T& e) { checkIndex(index); T old = std::move(v_[static_cast<size_t>(index)]); v_[static_cast<size_t>(index)] = e; return old; }

    T remove(int index) {
        checkIndex(index);
        T old = std::move(v_[static_cast<size_t>(index)]);
        v_.erase(v_.begin() + index);
        return old;
    }

    // remove(Object): only participates when T is not an integer type, so
    // remove(5) keeps meaning "index 5" for ArrayList<int> exactly as in Java.
    template <class U = T>
    typename std::enable_if<!std::is_integral<U>::value, bool>::type
    remove(const T& o) {
        for (size_t i = 0; i < v_.size(); ++i)
            if (v_[i] == o) { v_.erase(v_.begin() + static_cast<long>(i)); return true; }
        return false;
    }

    void clear() { v_.clear(); }
    bool contains(const T& o) const { return indexOf(o) >= 0; }

    int indexOf(const T& o) const {
        for (size_t i = 0; i < v_.size(); ++i) if (v_[i] == o) return static_cast<int>(i);
        return -1;
    }
    int lastIndexOf(const T& o) const {
        for (size_t i = v_.size(); i-- > 0;) if (v_[i] == o) return static_cast<int>(i);
        return -1;
    }

    void addAll(const ArrayList<T>& o) { v_.insert(v_.end(), o.v_.begin(), o.v_.end()); }
    template <class C> void addAll(const C& c) { v_.insert(v_.end(), c.begin(), c.end()); }

    void removeAll(const ArrayList<T>& o) {
        std::vector<T> keep;
        keep.reserve(v_.size());
        for (const T& e : v_) if (!o.contains(e)) keep.push_back(e);
        v_.swap(keep);
    }
    void retainAll(const ArrayList<T>& o) {
        std::vector<T> keep;
        keep.reserve(v_.size());
        for (const T& e : v_) if (o.contains(e)) keep.push_back(e);
        v_.swap(keep);
    }

    // Java: T[] toArray(T[] a) / Object[] toArray(). We return std::vector<T>;
    // call sites that need a raw buffer use .data() / .size().
    std::vector<T> toArray() const { return v_; }

    ArrayList<T> subList(int from, int to) const {
        if (from < 0 || to > size() || from > to) throwJavaException("IndexOutOfBoundsException", "subList(%d,%d) size=%d", from, to, size());
        ArrayList<T> out;
        out.v_.assign(v_.begin() + from, v_.begin() + to);
        return out;
    }

    // java.util.List.sort is stable (TimSort), so equal elements keep their
    // insertion order. std::stable_sort preserves that contract.
    void sort() { std::stable_sort(v_.begin(), v_.end()); }

    template <class Cmp> void sort(Cmp cmp) {
        std::stable_sort(v_.begin(), v_.end(), [&cmp](const T& a, const T& b) { return cmp(a, b) < 0; });
    }

    // java.util.Iterator emulation for the few explicit .iterator() sites.
    //
    // Named JavaIterator, not Iterator: the class scopes already declare
    // `using iterator = std::vector<T>::iterator` for range-for support, and a
    // member function `Iterator iterator()` both hides that alias and collides
    // with it (C++ treats the name as the return type first).
    class JavaIterator {
    public:
        explicit JavaIterator(ArrayList<T>* l) : l_(l) {}
        bool hasNext() const { return i_ < l_->v_.size(); }
        T& next() {
            if (!hasNext()) throwJavaException("NoSuchElementException", "ArrayList iterator exhausted");
            return l_->v_[i_++];
        }
        void remove() {
            if (i_ == 0) throwJavaException("IllegalStateException", "Iterator.remove before next");
            l_->v_.erase(l_->v_.begin() + static_cast<long>(--i_));
        }
    private:
        ArrayList<T>* l_;
        size_t i_ = 0;
    };
    // Named javaIterator(), NOT iterator(). C++ forbids a member function from
    // sharing a name with a type alias in the same scope, and this class already
    // has `using iterator = std::vector<T>::iterator` for range-for. Renaming
    // only the *class* was not enough - the function name collides too:
    //   error: 'ArrayList<T>::JavaIterator ArrayList<T>::iterator()'
    //          conflicts with a previous declaration
    // Java call sites written as `list.iterator()` must become
    // `list.javaIterator()`; range-for (`for (auto& x : list)`) is unaffected.
    JavaIterator javaIterator() { return JavaIterator(this); }

    // Java's List.equals: same size, element-wise equal.
    bool equals(const ArrayList<T>& o) const { return v_ == o.v_; }

    // Direct vector access for port-internal code (rendering, save loops).
    std::vector<T>& vec() { return v_; }
    const std::vector<T>& vec() const { return v_; }

    // Range-for support: `for (T x : list)`.
    iterator begin() { return v_.begin(); }
    iterator end() { return v_.end(); }
    const_iterator begin() const { return v_.begin(); }
    const_iterator end() const { return v_.end(); }

private:
    void checkIndex(int i) const {
        if (i < 0 || i >= size())
            throwJavaException("IndexOutOfBoundsException", "index %d, size %d", i, size());
    }
    void checkIndexForAdd(int i) const {
        if (i < 0 || i > size())
            throwJavaException("IndexOutOfBoundsException", "add at %d, size %d", i, size());
    }

    std::vector<T> v_;
};

// Java's `new ArrayList<T>(Arrays.asList(...))` idiom, and Arrays.asList itself.
template <class T>
inline ArrayList<T> listOf(std::initializer_list<T> init) { return ArrayList<T>(init); }

} // namespace spd
