// SPD C++17 port -- compat runtime: fatal-Java-exception path and logging.
//
// Policy (also stated in compat.h): there are no catchable exceptions in the
// port. -fno-exceptions is used because the RP2350 build cannot afford unwind
// tables, and because an uncaught Java exception in the original game already
// means "the game is about to die". So throwJavaException() logs and aborts.
// Every call site that Java would have caught-and-continued must instead be
// rewritten as an explicit check in the ported code.
#include "compat.h"

#include <cstdarg>
#include <cstring>
#include <string>

namespace spd {
namespace {

JavaLogFn g_sink = nullptr;

// Minimal formatter. Kept in-house so the MCU build does not pull in
// vsnprintf's float/locale machinery, and so the accepted verbs are explicit:
//   %s %c %% %d %i %u %x %p, with optional 'l'/'ll' length modifier on the
// integer verbs. Each verb must be handed exactly the type in the table below
// (int for %d, long for %ld, long long for %lld, unsigned equivalents for
// %u/%x) or the va_arg is undefined.
// Two functions, deliberately: the real work takes a va_list, and a thin
// variadic wrapper does va_start/va_end. The bug CI caught (compat.cpp:136,
// "cannot convert 'const char*' to '__va_list_tag*'") was calling the
// va_list-taking function with a plain string + varargs, which silently tried
// to bind the first vararg to the va_list parameter. Never make the worker
// variadic and never pass a va_list through a variadic call.
// NOTE: va_list may be an array type on SysV/x86-64, so the helper must take
// `va_list &` semantics; taking it by value and reusing it after a call is
// undefined. Every caller below does va_start -> worker -> va_end once.
void putUnsigned(char* out, size_t cap, size_t& o, unsigned long long u, unsigned base) {
    const char* dig = (base == 16) ? "0123456789abcdef" : "0123456789";
    char tmp[24];
    int n = 0;
    if (u == 0) tmp[n++] = '0';
    while (u) { tmp[n++] = dig[u % base]; u /= base; }
    while (n && o + 1 < cap) out[o++] = tmp[--n];
}

void putSigned(char* out, size_t cap, size_t& o, long long v) {
    bool neg = v < 0;
    unsigned long long u = neg ? static_cast<unsigned long long>(-(v + 1)) + 1ULL
                              : static_cast<unsigned long long>(v);
    if (neg && o + 1 < cap) out[o++] = '-';
    putUnsigned(out, cap, o, u, 10);
}

// The real worker: takes an already-started va_list.
void formatIntoV(char* out, size_t cap, const char* fmt, va_list ap) {
    size_t o = 0;
    for (const char* p = fmt; *p && o + 1 < cap; ++p) {
        if (*p != '%') { out[o++] = *p; continue; }
        ++p;
        if (!*p) break;

        // Optional length modifier.
        bool isLong = false, isLongLong = false;
        if (*p == 'l') {
            ++p;
            isLong = true;
            if (*p == 'l') { ++p; isLongLong = true; }
        }
        if (!*p) break;

        switch (*p) {
            case 's': {
                const char* s = va_arg(ap, const char*);
                if (!s) s = "(null)";
                while (*s && o + 1 < cap) out[o++] = *s++;
                break;
            }
            case 'c':
                out[o++] = static_cast<char>(va_arg(ap, int));
                break;
            case 'd':
            case 'i': {
                long long v;
                if (isLongLong)      v = va_arg(ap, long long);
                else if (isLong)     v = va_arg(ap, long);
                else                 v = va_arg(ap, int);
                putSigned(out, cap, o, v);
                break;
            }
            case 'u':
            case 'x': {
                unsigned long long u;
                if (isLongLong)      u = va_arg(ap, unsigned long long);
                else if (isLong)     u = va_arg(ap, unsigned long);
                else                 u = va_arg(ap, unsigned int);
                putUnsigned(out, cap, o, u, (*p == 'x') ? 16u : 10u);
                break;
            }
            case 'p': {
                void* v = va_arg(ap, void*);
                out[o++] = '0';
                if (o + 1 < cap) out[o++] = 'x';
                putUnsigned(out, cap, o, reinterpret_cast<unsigned long long>(v), 16);
                break;
            }
            case '%':
                out[o++] = '%';
                break;
            default:
                // Unknown verb: print it literally rather than mis-reading the
                // varargs, which would corrupt the message silently.
                out[o++] = '%';
                if (o + 1 < cap) out[o++] = *p;
                break;
        }
    }
    out[o] = 0;
}

// Plain string concatenation into a fixed buffer, for composing an already
// formatted message without touching varargs again.
void appendStr(char* out, size_t cap, size_t& o, const char* s) {
    if (!s) s = "(null)";
    while (*s && o + 1 < cap) out[o++] = *s++;
}

void emit(const char* text) {
    if (g_sink) { g_sink(text); return; }
    std::fputs(text, stderr);
    std::fputc('\n', stderr);
    std::fflush(stderr);
}

} // namespace

void setJavaLogSink(JavaLogFn fn) { g_sink = fn; }

void javaLog(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char buf[512];
    formatIntoV(buf, sizeof buf, fmt, ap);
    va_end(ap);
    emit(buf);
}

void throwJavaException(const char* javaType, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char buf[384];
    formatIntoV(buf, sizeof buf, fmt, ap);
    va_end(ap);

    // Second stage composes the final line by plain concatenation -- no second
    // formatIntoV call, so no chance of reusing a consumed va_list.
    char line[512];
    size_t o = 0;
    appendStr(line, sizeof line, o, "spd: uncaught java ");
    appendStr(line, sizeof line, o, javaType);
    appendStr(line, sizeof line, o, ": ");
    appendStr(line, sizeof line, o, buf);
    line[o] = 0;
    emit(line);

    std::abort();
}

} // namespace spd
