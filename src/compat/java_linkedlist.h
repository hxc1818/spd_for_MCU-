// SPD C++17 port -- java.util.LinkedList.
//
// Needed because PathFinder.Path extends LinkedList<Integer>, and neither of
// the existing shims can stand in: spd::ArrayList has no addFirst/removeFirst,
// and spd::ArrayDeque (Java's ArrayDeque) has no get(int) and models a
// different Java class. Java's LinkedList is BOTH a List and a Deque, and the
// game relies on both halves: Hero.java:1880/Mob.java:658 call removeFirst(),
// Mob.java:667/675 addFirst(), Hero.java:1850/Mob.java:615 getFirst(), while
// Heap.java:139 calls addAll(0, ...) and Signal.java:43-51 mixes addFirst,
// addLast and remove(Object).
//
// Storage is std::deque<T>: O(1) at both ends like the Java node chain, and
// O(1) indexing where Java's get(i) walks O(n) from the nearer end. That is a
// performance difference only; element order and the observable results of
// every operation are identical.
//
// Java-signature notes:
//   - get()/remove(int)/set() return by reference / by value exactly as in
//     java_list.h; remove(int) means *index* for integral T (the
//     ArrayList<Integer> hazard), remove(Object) only participates when T is
//     not an integral type, mirroring java_list.h's SFINAE split.
//   - add(e) is void, like java_list.h's add, not Java's always-true boolean.
//   - The range constructor is constrained on begin()/end() existing, for the
//     same reason java_list.h constrains its own: an unconstrained
//     template <class C> also matches LinkedList<T> x(nullptr) and fails
//     inside the body (tools/check_unconstrained_ctor.py guards the shape).
//
// Empty-container behaviour, split the same way java_deque.h splits it:
//   - getFirst/getLast/element/removeFirst/removeLast/pop on an EMPTY list
//     are fatal: Java throws NoSuchElementException, the port has no
//     exceptions, so throwJavaException() logs and aborts. No call site may
//     reach these on an empty list (the Hero/Mob sites all test isEmpty()
//     first, short-circuit style).
//   - peekFirst/peekLast/peek/pollFirst/pollLast on an empty list return a
//     default-constructed T -- the "null" convention java_deque.h's peek
//     already uses. (Java's LinkedList has no capacity bound, so no
//     offer/poll variant ever returns false here.)
//   - get/set/remove(int)/add(int) with an out-of-range index is a fatal
//     IndexOutOfBoundsException, like java_list.h.
#pragma once

#include "compat.h"
#include "java_list.h"

#include <deque>
#include <initializer_list>
#include <type_traits>
#include <utility>

namespace spd {

template <class T>
class LinkedList {
public:
    using value_type = T;
    using iterator = typename std::deque<T>::iterator;
    using const_iterator = typename std::deque<T>::const_iterator;

    LinkedList() = default;
    LinkedList(std::initializer_list<T> init) : d_(init) {}

    // Java: new LinkedList<>(Collection). Constrained to things that have
    // begin()/end(); see the header comment for why it must not be a bare
    // template <class C>.
    template <class C,
              class = decltype(std::declval<const C&>().begin()),
              class = decltype(std::declval<const C&>().end())>
    explicit LinkedList(const C& c) : d_(c.begin(), c.end()) {}

    // --- Java List API ------------------------------------------------------

    int size() const { return static_cast<int>(d_.size()); }
    bool isEmpty() const { return d_.empty(); }
    void clear() { d_.clear(); }

    // add(e) == addLast; returns void (see header note).
    void add(const T& e) { d_.push_back(e); }
    void add(T&& e) { d_.push_back(std::move(e)); }
    void add(int index, const T& e) { checkIndexForAdd(index); d_.insert(d_.begin() + index, e); }

    T& get(int index) { checkIndex(index); return d_[static_cast<size_t>(index)]; }
    const T& get(int index) const { checkIndex(index); return d_[static_cast<size_t>(index)]; }

    T set(int index, const T& e) {
        checkIndex(index);
        T old = std::move(d_[static_cast<size_t>(index)]);
        d_[static_cast<size_t>(index)] = e;
        return old;
    }

    T remove(int index) {
        checkIndex(index);
        T old = std::move(d_[static_cast<size_t>(index)]);
        d_.erase(d_.begin() + index);
        return old;
    }

    // remove(Object): only participates when T is not an integer type, so
    // remove(5) keeps meaning "index 5" for LinkedList<Integer> exactly as in
    // Java. Signal.java:51 removes a listener object by value.
    template <class U = T>
    typename std::enable_if<!std::is_integral<U>::value, bool>::type
    remove(const T& o) {
        for (auto it = d_.begin(); it != d_.end(); ++it)
            if (*it == o) { d_.erase(it); return true; }
        return false;
    }

    bool contains(const T& o) const {
        for (const T& v : d_) if (v == o) return true;
        return false;
    }

    int indexOf(const T& o) const {
        for (size_t i = 0; i < d_.size(); ++i) if (d_[i] == o) return static_cast<int>(i);
        return -1;
    }
    int lastIndexOf(const T& o) const {
        for (size_t i = d_.size(); i-- > 0;) if (d_[i] == o) return static_cast<int>(i);
        return -1;
    }

    // Java: boolean addAll(Collection) / boolean addAll(int, Collection).
    // Heap.java:139 inserts a bonus drop at the FRONT with addAll(0, bonus).
    void addAll(const LinkedList<T>& o) { d_.insert(d_.end(), o.d_.begin(), o.d_.end()); }
    template <class C> void addAll(const C& c) { d_.insert(d_.end(), c.begin(), c.end()); }
    void addAll(int index, const LinkedList<T>& o) {
        checkIndexForAdd(index);
        d_.insert(d_.begin() + index, o.d_.begin(), o.d_.end());
    }
    template <class C> void addAll(int index, const C& c) {
        checkIndexForAdd(index);
        d_.insert(d_.begin() + index, c.begin(), c.end());
    }

    // --- Java Deque API -----------------------------------------------------

    void addFirst(const T& e) { d_.push_front(e); }
    void addLast(const T& e) { d_.push_back(e); }
    void offerFirst(const T& e) { d_.push_front(e); }
    void offerLast(const T& e) { d_.push_back(e); }
    void push(const T& e) { d_.push_front(e); }

    // Fatal on empty, exactly like Java's NoSuchElementException under the
    // port's no-exceptions policy (see header comment).
    T getFirst() const {
        if (d_.empty()) throwJavaException("NoSuchElementException", "LinkedList.getFirst on empty list");
        return d_.front();
    }
    T getLast() const {
        if (d_.empty()) throwJavaException("NoSuchElementException", "LinkedList.getLast on empty list");
        return d_.back();
    }
    T element() const { return getFirst(); }
    T removeFirst() {
        if (d_.empty()) throwJavaException("NoSuchElementException", "LinkedList.removeFirst on empty list");
        T v = d_.front();
        d_.pop_front();
        return v;
    }
    T removeLast() {
        if (d_.empty()) throwJavaException("NoSuchElementException", "LinkedList.removeLast on empty list");
        T v = d_.back();
        d_.pop_back();
        return v;
    }
    T pop() { return removeFirst(); }

    // null-returning forms: default-constructed T is the port's "null"
    // (java_deque.h's peek convention).
    T peekFirst() const { return d_.empty() ? T() : d_.front(); }
    T peekLast() const { return d_.empty() ? T() : d_.back(); }
    T peek() const { return peekFirst(); }
    T pollFirst() {
        if (d_.empty()) return T();
        T v = d_.front();
        d_.pop_front();
        return v;
    }
    T pollLast() {
        if (d_.empty()) return T();
        T v = d_.back();
        d_.pop_back();
        return v;
    }
    T poll() { return pollFirst(); }

    // Java: <T> T[] toArray(T[] a) -- the port's shape is java_deque.h's:
    // return the contents as an ArrayList<T>. Built through ArrayList's
    // collection constructor (it has no iterator-pair constructor).
    ArrayList<T> toArray() const { return ArrayList<T>(d_); }

    // --- range-for support ---------------------------------------------------

    iterator begin() { return d_.begin(); }
    iterator end() { return d_.end(); }
    const_iterator begin() const { return d_.begin(); }
    const_iterator end() const { return d_.end(); }

private:
    void checkIndex(int i) const {
        if (i < 0 || i >= size())
            throwJavaException("IndexOutOfBoundsException", "index %d, size %d", i, size());
    }
    void checkIndexForAdd(int i) const {
        if (i < 0 || i > size())
            throwJavaException("IndexOutOfBoundsException", "add at %d, size %d", i, size());
    }

    std::deque<T> d_;
};

} // namespace spd
