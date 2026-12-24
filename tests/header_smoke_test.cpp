#include <mpaland/printf.hpp>

#if defined(printf) || defined(sprintf) || defined(snprintf) || defined(vsnprintf) || defined(vprintf)
#error "mpaland/printf.hpp must undefine upstream printf macros"
#endif

// Package-internal tests receive scope = "private" defines (unlike external consumers).
// Save PUTCHAR before #undef so pm::PRINTF_* names are not macro-expanded below.
#ifdef PRINTF_DISABLE_SUPPORT_PUTCHAR
#define TEST_DISABLE_PUTCHAR 1
#endif
#undef PRINTF_DISABLE_SUPPORT_FLOAT
#undef PRINTF_DISABLE_SUPPORT_EXPONENTIAL
#undef PRINTF_DISABLE_SUPPORT_LONG_LONG
#undef PRINTF_DISABLE_SUPPORT_PTRDIFF_T
#undef PRINTF_DISABLE_SUPPORT_PUTCHAR
#undef PRINTF_NTOA_BUFFER_SIZE
#undef PRINTF_FTOA_BUFFER_SIZE
#undef PRINTF_DEFAULT_FLOAT_PRECISION
#undef PRINTF_MAX_FLOAT

import std;
import mcpplibs.mtest;
import zhefeng7110.mwrap.mpaland_printf.macros;

using namespace mcpplibs::mtest;
namespace pm = mpaland_printf::macros;

static_assert(std::is_same_v<decltype(pm::PRINTF_DISABLE_SUPPORT_FLOAT), const bool>);
static_assert(std::is_same_v<decltype(pm::PRINTF_DISABLE_SUPPORT_EXPONENTIAL), const bool>);
static_assert(std::is_same_v<decltype(pm::PRINTF_DISABLE_SUPPORT_LONG_LONG), const bool>);
static_assert(std::is_same_v<decltype(pm::PRINTF_DISABLE_SUPPORT_PTRDIFF_T), const bool>);
static_assert(std::is_same_v<decltype(pm::PRINTF_DISABLE_SUPPORT_PUTCHAR), const bool>);
static_assert(std::is_same_v<decltype(pm::PRINTF_NTOA_BUFFER_SIZE), const unsigned int>);
static_assert(std::is_same_v<decltype(pm::PRINTF_FTOA_BUFFER_SIZE), const unsigned int>);
static_assert(std::is_same_v<decltype(pm::PRINTF_DEFAULT_FLOAT_PRECISION), const unsigned int>);
static_assert(std::is_same_v<decltype(pm::PRINTF_MAX_FLOAT), const double>);

namespace {

#ifndef TEST_DISABLE_PUTCHAR
std::string g_putchar_buf;

struct PutcharGuard {
    PutcharGuard() { g_putchar_buf.clear(); }
};

int call_vprintf(const char* fmt, ...) {
    va_list va;
    va_start(va, fmt);
    const int ret = mpaland::vprintf(fmt, va);
    va_end(va);
    return ret;
}
#endif // TEST_DISABLE_PUTCHAR

int call_vsnprintf(char* buf, std::size_t count, const char* fmt, ...) {
    va_list va;
    va_start(va, fmt);
    const int ret = mpaland::vsnprintf(buf, count, fmt, va);
    va_end(va);
    return ret;
}

int call_vfctprintf(void (*out)(char, void*), void* arg, const char* fmt, ...) {
    va_list va;
    va_start(va, fmt);
    const int ret = mpaland::vfctprintf(out, arg, fmt, va);
    va_end(va);
    return ret;
}

void append_char(char ch, void* arg) {
    static_cast<std::string*>(arg)->push_back(ch);
}

} // namespace

#ifndef TEST_DISABLE_SUPPORT_PUTCHAR
extern "C" void _putchar(char character) {
    g_putchar_buf.push_back(character);
}
#endif

UTest header_smoke{"mpaland/printf.hpp smoke tests", [] {
#ifndef TEST_DISABLE_SUPPORT_PUTCHAR
    "printf"_test = [] {
        PutcharGuard guard;
        const int n = mpaland::printf("hi %s %d", "hdr", 42);
        expect(eq(n, 9));
        expect(eq(g_putchar_buf, std::string("hi hdr 42")));
    };

    "vprintf"_test = [] {
        PutcharGuard guard;
        const int n = call_vprintf("v=%x", 0x2a);
        expect(eq(n, 4));
        expect(eq(g_putchar_buf, std::string("v=2a")));
    };
#endif // TEST_DISABLE_PUTCHAR

    "sprintf"_test = [] {
        char buf[64]{};
        const int n = mpaland::sprintf(buf, "%s:%d", "sp", 123);
        expect(eq(n, 6));
        expect(eq(std::string(buf), std::string("sp:123")));
    };

    "snprintf"_test = [] {
        char buf[8]{};
        const int n = mpaland::snprintf(buf, sizeof(buf), "abcdef");
        expect(eq(n, 6));
        expect(eq(std::string(buf), std::string("abcdef")));

        char small[4]{};
        const int trunc = mpaland::snprintf(small, sizeof(small), "abcdef");
        expect(eq(trunc, 6));
        expect(eq(std::string(small), std::string("abc")));
    };

    "vsnprintf"_test = [] {
        char buf[32]{};
        const int n = call_vsnprintf(buf, sizeof(buf), "%u-%s", 7u, "ok");
        expect(eq(n, 4));
        expect(eq(std::string(buf), std::string("7-ok")));
    };

    "fctprintf"_test = [] {
        std::string out;
        const int n = mpaland::fctprintf(append_char, &out, "fct:%d", 99);
        expect(eq(n, 6));
        expect(eq(out, std::string("fct:99")));
    };

    "vfctprintf"_test = [] {
        std::string out;
        const int n = call_vfctprintf(append_char, &out, "vfct:%s", "yes");
        expect(eq(n, 8));
        expect(eq(out, std::string("vfct:yes")));
    };

    "feature_flags"_test = [] {
        char buf[64]{};
        mpaland::snprintf(buf, sizeof(buf), "%.2f", 3.14);
        if constexpr (pm::PRINTF_DISABLE_SUPPORT_FLOAT) {
            expect(eq(std::string(buf), std::string("f")));
        } else {
            expect(eq(std::string(buf), std::string("3.14")));
        }

        mpaland::snprintf(buf, sizeof(buf), "%.1e", 10.0);
        if constexpr (pm::PRINTF_DISABLE_SUPPORT_FLOAT || pm::PRINTF_DISABLE_SUPPORT_EXPONENTIAL) {
            expect(eq(std::string(buf), std::string("e")));
        } else {
            expect(eq(std::string(buf), std::string("1.0e+01")));
        }

        expect(pm::PRINTF_NTOA_BUFFER_SIZE >= 1U);
        expect(pm::PRINTF_FTOA_BUFFER_SIZE >= 1U);
        expect(pm::PRINTF_MAX_FLOAT > 0.0);
    };
}};
