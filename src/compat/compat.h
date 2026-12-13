// SPD C++17 port -- Java semantics shim, core definitions.
//
// Design notes (see docs in this header for the two big deviations):
//
// 1. NO EXCEPTIONS. The whole port is compiled with -fno-exceptions (needed on
//    RP2350 and desirable everywhere). Java code that "throws" therefore calls
//    spd::throwJavaException(), which logs file:line plus a type tag and then
//    aborts. There is no recovery path: an uncaught Java exception (NPE, index
//    out of bounds, IllegalArgument, NumberFormat) is a bug in the port, so it
//    is treated as a fatal assertion rather than a catchable condition.
//    Use SPD_ASSERT for internal invariants; use throwJavaException for cases
//    the Java code genuinely threw and we do not emulate catching.
//
// 2. NO GARBAGE COLLECTOR. Ownership is plain and explicit.
//      - Value types (String, StringBuilder, containers) are owned by value:
//        containers store their elements inline and copy on copy, exactly as
//        Java's "the list owns the reference" behaves for immutable Strings.
//      - Anything modelled after a Java object with identity that gets shared
//        (actors, items, levels, buffs) is a std::shared_ptr<T> aliased as
//        spd::Ref<T> / spd::SharedPtr<T>, created with spd::makeRef<T>(...).
//        Existing Java code that does "new Foo()" and passes the reference
//        around maps directly onto Ref<Foo>. Cycles are impossible to collect
//        with shared_ptr; the game never had reference cycles that mattered
//        (SPN holds parent/child links only parent->child), so keep it that way.
//
// This file is intentionally tiny: it is included by ~1300 translation units.
#pragma once

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <utility>
#include <type_traits>

namespace spd {

// --- ownership aliases -----------------------------------------------------
template <class T> using Ref = std::shared_ptr<T>;
template <class T> using SharedPtr = std::shared_ptr<T>;

template <class T, class... A>
inline Ref<T> makeRef(A&&... a) { return std::make_shared<T>(std::forward<A>(a)...); }

// Java `null` for a Ref<T>.
template <class T> inline bool isNull(const std::shared_ptr<T>& p) { return !p; }

// --- "exceptions" ----------------------------------------------------------
// Logs and aborts. Never returns.
[[noreturn]] void throwJavaException(const char* javaType, const char* fmt, ...);

// Installs the sink used by throwJavaException (PC build: stderr;
// MCU build: user-provided serial logger). Passing nullptr restores default.
using JavaLogFn = void (*)(const char* line);
void setJavaLogSink(JavaLogFn fn);

// Non-fatal diagnostic (Java prints a stack trace and carries on).
void javaLog(const char* fmt, ...);

#define SPD_STRINGIFY_INNER(x) #x
#define SPD_STRINGIFY(x) SPD_STRINGIFY_INNER(x)

// Internal invariant. Distinct from throwJavaException: this is "cannot happen
// if the port is correct", so it is always on.
#define SPD_ASSERT(cond, msg)                                                  \
    do {                                                                       \
        if (!(cond))                                                           \
            ::spd::throwJavaException("AssertionError",                        \
                "%s:%d: %s [%s]", __FILE__, __LINE__, msg,                     \
                SPD_STRINGIFY(cond));                                          \
    } while (0)

// --- Java primitive spellings ---------------------------------------------
// Java `char` is a UTF-16 code unit. We index strings by *code point*
// (see java_string.h), so a char must hold at least 21 bits.
using jchar = char32_t;
using jbyte = int8_t;

// --- small Java-ish helpers used all over --------------------------------

// Integer.hashCode is the identity; Long.hashCode is (int)(v ^ (v >>> 32)).
inline int32_t hashCode(int32_t v) { return v; }
inline int32_t hashCode(int64_t v) {
    uint64_t u = static_cast<uint64_t>(v);
    return static_cast<int32_t>(u ^ (u >> 32));
}
inline int32_t hashCode(bool v) { return v ? 1231 : 1237; }
inline int32_t hashCode(char v) { return static_cast<int32_t>(v); }

// Java's default Object.hashCode for identity: not reproducible, and never
// observed by the game logic (only used to break ties in sorts). Stable
// per-run pointer hash is good enough and documented as such.
inline int32_t identityHashCode(const void* p) {
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
#if UINTPTR_MAX > 0xffffffffULL
    return static_cast<int32_t>((v >> 4) ^ (v << 12) ^ (v >> 32));
#else
    // RP2350 is 32-bit: shifting a uint32_t by 32 is undefined. Keep the two
    // terms that are meaningful on the target instead of emitting UB.
    return static_cast<int32_t>((v >> 4) ^ (v << 12));
#endif
}

// Java's >>> on 32/64-bit ints.
inline int32_t ushr(int32_t v, int n) { return static_cast<int32_t>(static_cast<uint32_t>(v) >> n); }
inline int64_t ushr(int64_t v, int n) { return static_cast<int64_t>(static_cast<uint64_t>(v) >> n); }

} // namespace spd
