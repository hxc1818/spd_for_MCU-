// SPD C++17 port -- java.util.HashMap / LinkedHashMap / HashSet / LinkedHashSet.
//
// ORDERING DECISION (per coordinator #8): iteration order is *insertion order*
// for both HashMap and LinkedHashMap. Java's HashMap order is a hash-bucket
// artifact that differs between JDK, ART and RoboVM, so the original game does
// not have a stable order either; we pick the deterministic one and use it
// everywhere. Nothing in the game logic depends on HashMap order -- the only
// place it was ever observable is save serialisation, which the save worker now
// canonicalises. This is documented so nobody "fixes" it later.
//
// get() returns V by value: for Ref<T>/String/pointer element types a missing
// key yields a null/default value, exactly like Java's `null`. For an integral
// V it yields 0, which is NOT distinguishable from a stored 0 -- so when the
// Java code tests `map.get(k) != null`, port it as containsKey(k).
#pragma once

#include "compat.h"
#include "java_list.h"
#include "java_string.h"

#include <vector>
#include <unordered_map>
#include <functional>

namespace spd {

// --- hashing ---------------------------------------------------------------
inline size_t hashOf(int v) { return static_cast<size_t>(v); }
inline size_t hashOf(unsigned v) { return v; }
inline size_t hashOf(long v) { return static_cast<size_t>(v); }
inline size_t hashOf(long long v) { return static_cast<size_t>(v); }
inline size_t hashOf(unsigned long long v) { return static_cast<size_t>(v); }
inline size_t hashOf(char v) { return static_cast<size_t>(static_cast<unsigned char>(v)); }
inline size_t hashOf(bool v) { return v ? 1231u : 1237u; }
inline size_t hashOf(jchar v) { return static_cast<size_t>(v); }
inline size_t hashOf(const String& s) { return static_cast<size_t>(s.hashCode()); }
inline size_t hashOf(const char* s) { return static_cast<size_t>(String(s).hashCode()); }
template <class T> inline size_t hashOf(const Ref<T>& p) { return static_cast<size_t>(identityHashCode(p.get())); }
template <class T> inline size_t hashOf(T* p) { return static_cast<size_t>(identityHashCode(p)); }
template <class T> inline size_t hashOf(const T& v) { return std::hash<T>()(v); }

// Adapter so the containers' internal index uses hashOf above (which knows
// about String and Ref) instead of std::hash directly. std::hash<spd::String>
// does not exist, so `std::unordered_map<String, size_t>` -- the old index --
// made HashMap<String, V> fail to compile even though hashOf(String) existed.
template <class K>
struct JavaHasher {
    size_t operator()(const K& k) const { return hashOf(k); }
};

template <class K, class V>
class HashMap {
public:
    struct Entry {
        K key;
        V value;
        Entry() = default;
        Entry(const K& k, const V& v) : key(k), value(v) {}
        const K& getKey() const { return key; }
        V& getValue() { return value; }
        const V& getValue() const { return value; }
        V setValue(const V& v) { V old = value; value = v; return old; }
    };

    HashMap() = default;
    HashMap(std::initializer_list<std::pair<K, V>> init) { for (const auto& kv : init) put(kv.first, kv.second); }
    template <class C> explicit HashMap(const C& c) { for (const auto& e : c) put(e.first, e.second); }

    int size() const { return static_cast<int>(e_.size()); }
    bool isEmpty() const { return e_.empty(); }
    void clear() { e_.clear(); idx_.clear(); }

    bool containsKey(const K& k) const { return idx_.find(k) != idx_.end(); }
    bool containsValue(const V& v) const {
        for (const Entry& e : e_) if (e.value == v) return true;
        return false;
    }

    // Java: V put(K,V) returns the previous value (or null). We return bool
    // `replaced` instead, because "previous value" is not expressible for
    // value-typed V without a sentinel. Call sites that ignore the result (all
    // of them in this codebase) read the same either way.
    bool put(const K& k, const V& v) {
        auto it = idx_.find(k);
        if (it != idx_.end()) { e_[it->second].value = v; return true; }
        idx_.emplace(k, e_.size());
        e_.emplace_back(k, v);
        return false;
    }

    // get(): default-constructed V when absent (see the header note).
    V get(const K& k) const {
        auto it = idx_.find(k);
        return it == idx_.end() ? V() : e_[it->second].value;
    }
    V getOrDefault(const K& k, const V& def) const {
        auto it = idx_.find(k);
        return it == idx_.end() ? def : e_[it->second].value;
    }
    // Pointer form for the `map.get(k) != null` idiom: nullptr when absent.
    V* find(const K& k) {
        auto it = idx_.find(k);
        return it == idx_.end() ? nullptr : &e_[it->second].value;
    }
    const V* find(const K& k) const {
        auto it = idx_.find(k);
        return it == idx_.end() ? nullptr : &e_[it->second].value;
    }
    bool tryGet(const K& k, V& out) const {
        auto it = idx_.find(k);
        if (it == idx_.end()) return false;
        out = e_[it->second].value;
        return true;
    }

    // Java: V remove(Object). Returns bool `removed` (see put()).
    bool remove(const K& k) {
        auto it = idx_.find(k);
        if (it == idx_.end()) return false;
        size_t pos = it->second;
        e_.erase(e_.begin() + static_cast<long>(pos));
        idx_.erase(it);
        for (auto& kv : idx_) if (kv.second > pos) --kv.second;
        return true;
    }

    // Views. Java returns live Collection views; we return copies, because the
    // only uses are toArray()/size()/iterator() over a snapshot.
    ArrayList<K> keySet() const {
        ArrayList<K> out;
        out.vec().reserve(e_.size());
        for (const Entry& e : e_) out.add(e.key);
        return out;
    }
    ArrayList<V> values() const {
        ArrayList<V> out;
        out.vec().reserve(e_.size());
        for (const Entry& e : e_) out.add(e.value);
        return out;
    }
    ArrayList<Entry> entrySet() const {
        ArrayList<Entry> out;
        out.vec().assign(e_.begin(), e_.end());
        return out;
    }
    const std::vector<Entry>& entries() const { return e_; }

    bool equals(const HashMap& o) const {
        if (e_.size() != o.e_.size()) return false;
        for (const Entry& e : e_)
            if (!o.containsKey(e.key) || !(o.get(e.key) == e.value)) return false;
        return true;
    }

    // Iteration in insertion order.
    typename std::vector<Entry>::iterator begin() { return e_.begin(); }
    typename std::vector<Entry>::iterator end() { return e_.end(); }
    typename std::vector<Entry>::const_iterator begin() const { return e_.begin(); }
    typename std::vector<Entry>::const_iterator end() const { return e_.end(); }

private:
    std::vector<Entry> e_;
    std::unordered_map<K, size_t, JavaHasher<K>> idx_;
};

// LinkedHashMap is the same container here (see the ordering note above), kept
// as a distinct name so the Java call sites translate verbatim and so a future
// change of HashMap's ordering cannot silently affect save layout.
template <class K, class V>
using LinkedHashMap = HashMap<K, V>;

template <class T>
class HashSet {
public:
    HashSet() = default;
    HashSet(std::initializer_list<T> init) { for (const T& v : init) add(v); }
    // `new HashSet<>(Arrays.asList(...))` and `new HashSet<>(otherCollection)`.
    template <class C> explicit HashSet(const C& c) { for (const auto& v : c) add(v); }
    explicit HashSet(const ArrayList<T>& l) { for (const T& v : l) add(v); }

    int size() const { return static_cast<int>(v_.size()); }
    bool isEmpty() const { return v_.empty(); }
    void clear() { v_.clear(); idx_.clear(); }

    bool add(const T& e) {
        if (!idx_.emplace(e, v_.size()).second) return false;
        v_.push_back(e);
        return true;
    }
    bool remove(const T& e) {
        auto it = idx_.find(e);
        if (it == idx_.end()) return false;
        size_t pos = it->second;
        v_.erase(v_.begin() + static_cast<long>(pos));
        idx_.erase(it);
        for (auto& kv : idx_) if (kv.second > pos) --kv.second;
        return true;
    }
    bool contains(const T& e) const { return idx_.find(e) != idx_.end(); }

    ArrayList<T> toArray() const {
        ArrayList<T> out;
        out.vec().assign(v_.begin(), v_.end());
        return out;
    }
    const std::vector<T>& vec() const { return v_; }

    typename std::vector<T>::iterator begin() { return v_.begin(); }
    typename std::vector<T>::iterator end() { return v_.end(); }
    typename std::vector<T>::const_iterator begin() const { return v_.begin(); }
    typename std::vector<T>::const_iterator end() const { return v_.end(); }

private:
    std::vector<T> v_;
    std::unordered_map<T, size_t, JavaHasher<T>> idx_;
};

template <class T>
using LinkedHashSet = HashSet<T>;

} // namespace spd
