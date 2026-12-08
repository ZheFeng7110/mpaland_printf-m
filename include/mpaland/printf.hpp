#ifndef MPALAND_PRINTF_HPP
#define MPALAND_PRINTF_HPP

#include <printf.h>

#undef printf
#undef sprintf
#undef snprintf
#undef vsnprintf
#undef vprintf

namespace mpaland {

#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR
ATTR_PRINTF(1, 2)
inline int printf(const char* format, ...) {
    va_list va;
    va_start(va, format);
    const int ret = ::vprintf_(format, va);
    va_end(va);
    return ret;
}

ATTR_VPRINTF(1)
inline int vprintf(const char* format, va_list va) {
    return ::vprintf_(format, va);
}
#endif // PRINTF_DISABLE_SUPPORT_PUTCHAR

ATTR_PRINTF(2, 3)
inline int sprintf(char* buffer, const char* format, ...) {
    va_list va;
    va_start(va, format);
    // Upstream v4.2.2 has no vsprintf_; sprintf_ delegates to _vsnprintf with (size_t)-1.
    const int ret = ::vsnprintf_(buffer, static_cast<size_t>(-1), format, va);
    va_end(va);
    return ret;
}

ATTR_PRINTF(3, 4)
inline int snprintf(char* buffer, size_t count, const char* format, ...) {
    va_list va;
    va_start(va, format);
    const int ret = ::vsnprintf_(buffer, count, format, va);
    va_end(va);
    return ret;
}

ATTR_VPRINTF(3)
inline int vsnprintf(char* buffer, size_t count, const char* format, va_list va) {
    return ::vsnprintf_(buffer, count, format, va);
}

ATTR_PRINTF(3, 4)
inline int fctprintf(void (*out)(char character, void* arg), void* arg, const char* format, ...) {
    va_list va;
    va_start(va, format);
    const int ret = ::vfctprintf(out, arg, format, va);
    va_end(va);
    return ret;
}

ATTR_VPRINTF(3)
inline int vfctprintf(void (*out)(char character, void* arg), void* arg, const char* format, va_list va) {
    return ::vfctprintf(out, arg, format, va);
}

} // namespace mpaland

#undef ATTR_PRINTF
#undef ATTR_VPRINTF

#endif // MPALAND_PRINTF_HPP
