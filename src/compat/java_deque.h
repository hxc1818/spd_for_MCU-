// SPD C++17 port -- java.util.ArrayDeque.
//
// A deque with Java's method names. Java's ArrayDeque forbids null elements and
// throws on pop/peek of an empty deque; here pop/removeFirst on empty is fatal
// (see compat.h) and peek on empty returns a default-constructed T, which is
// the "null" the call sites expect (the only user in the tree is the random
// generator stack, which checks isEmpty() first).
//
// Storage is std::deque<T>: the game's deque is a generator stack of at most a
// handful of entries, so the extra indirection costs nothing and avoids
// reimplementing a ring buffer.
#pragma once

#include "compat.h"
#include "java_list.h"

#include <deque>

namespace spd {

template <class T>
class ArrayDeque {
public:
    ArrayDeque() = default;
    template <class C,
              class = decltype(std::declval<const C&>().begin()),
              class = decltype(std::declval<const C&>().end())>
    explicit ArrayDeque(const C& c) : d_(c.begin(), c.end()) {}

    int size() const { return static_cast<int>(d_.size()); }
    bool isEmpty() const { return d_.empty(); }
    void clear() { d_.clear(); }

    // Stack ops (Java: push = addFirst, pop = removeFirst, peek = peekFirst).
    void push(const T& e) { d_.push_front(e); }
    T pop() {
        if (d_.empty()) throwJavaException("NoSuchElementException", "ArrayDeque.pop on empty deque");
        T v = d_.front();
        d_.pop_front();
        return v;
    }

    // Queue / deque ops.
    void addFirst(const T& e) { d_.push_front(e); }
    void addLast(const T& e) { d_.push_back(e); }
    void offerFirst(const T& e) { d_.push_front(e); }
    void offerLast(const T& e) { d_.push_back(e); }

    T removeFirst() { return pop(); }
    T removeLast() {
        if (d_.empty()) throwJavaException("NoSuchElementException", "ArrayDeque.removeLast on empty deque");
        T v = d_.back();
        d_.pop_back();
        return v;
    }
    bool pollFirst(T& out) {
        if (d_.empty()) return false;
        out = d_.front();
        d_.pop_front();
        return true;
    }
    bool pollLast(T& out) {
        if (d_.empty()) return false;
        out = d_.back();
        d_.pop_back();
        return true;
    }

    // null-returning peeks (default-constructed T == "null").
    T peekFirst() const { return d_.empty() ? T() : d_.front(); }
    T peekLast() const { return d_.empty() ? T() : d_.back(); }
    T peek() const { return peekFirst(); }
    T element() const {
        if (d_.empty()) throwJavaException("NoSuchElementException", "ArrayDeque.element on empty deque");
        return d_.front();
    }

    bool contains(const T& e) const {
        for (const T& v : d_) if (v == e) return true;
        return false;
    }
    bool removeFirstOccurrence(const T& e) {
        for (auto it = d_.begin(); it != d_.end(); ++it)
            if (*it == e) { d_.erase(it); return true; }
        return false;
    }

    ArrayList<T> toArray() const { return ArrayList<T>(d_); }

private:
    std::deque<T> d_;
};

} // namespace spd
