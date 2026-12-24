#include <printf.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>

#ifdef __cplusplus
#error "c_smoke_test.c must be compiled as C"
#endif

#if !defined(printf) || !defined(sprintf) || !defined(snprintf) || !defined(vsnprintf) || !defined(vprintf)
#error "printf.h must define upstream printf macros in C mode"
#endif

/* Package-internal tests still receive scope = "private" defines;
 * external C consumers do not see PRINTF_DISABLE_SUPPORT_* macros. */
#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR
static char g_putchar_buf[128];
static size_t g_putchar_len = 0;

static void reset_putchar_buf(void) {
    g_putchar_len = 0;
    g_putchar_buf[0] = '\0';
}

void _putchar(char character) {
    if (g_putchar_len + 1 < sizeof(g_putchar_buf)) {
        g_putchar_buf[g_putchar_len++] = character;
        g_putchar_buf[g_putchar_len] = '\0';
    }
}
#endif // PRINTF_DISABLE_SUPPORT_PUTCHAR

struct StrBuf {
    char data[64];
    size_t len;
};

static void append_char(char ch, void* arg) {
    struct StrBuf* out = (struct StrBuf*)arg;
    if (out->len + 1 < sizeof(out->data)) {
        out->data[out->len++] = ch;
        out->data[out->len] = '\0';
    }
}

#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR
static int call_vprintf(const char* fmt, ...) {
    va_list va;
    int ret;
    va_start(va, fmt);
    ret = vprintf(fmt, va);
    va_end(va);
    return ret;
}
#endif // PRINTF_DISABLE_SUPPORT_PUTCHAR

static int call_vsnprintf(char* buf, size_t count, const char* fmt, ...) {
    va_list va;
    int ret;
    va_start(va, fmt);
    ret = vsnprintf(buf, count, fmt, va);
    va_end(va);
    return ret;
}

static int call_vfctprintf(void (*out)(char, void*), void* arg, const char* fmt, ...) {
    va_list va;
    int ret;
    va_start(va, fmt);
    ret = vfctprintf(out, arg, fmt, va);
    va_end(va);
    return ret;
}

#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR
static int test_printf(void) {
    int n;
    reset_putchar_buf();
    n = printf("hi %s %d", "c", 42);
    if (n != 7 || strcmp(g_putchar_buf, "hi c 42") != 0) {
        return 1;
    }
    return 0;
}

static int test_vprintf(void) {
    int n;
    reset_putchar_buf();
    n = call_vprintf("v=%x", 0x2a);
    if (n != 4 || strcmp(g_putchar_buf, "v=2a") != 0) {
        return 1;
    }
    return 0;
}
#endif // PRINTF_DISABLE_SUPPORT_PUTCHAR

static int test_sprintf(void) {
    char buf[64] = {0};
    int n = sprintf(buf, "%s:%d", "sp", 123);
    if (n != 6 || strcmp(buf, "sp:123") != 0) {
        return 1;
    }
    return 0;
}

static int test_snprintf(void) {
    char buf[8] = {0};
    char small[4] = {0};
    int n = snprintf(buf, sizeof(buf), "abcdef");
    int trunc = snprintf(small, sizeof(small), "abcdef");
    if (n != 6 || strcmp(buf, "abcdef") != 0) {
        return 1;
    }
    if (trunc != 6 || strcmp(small, "abc") != 0) {
        return 1;
    }
    return 0;
}

static int test_vsnprintf(void) {
    char buf[32] = {0};
    int n = call_vsnprintf(buf, sizeof(buf), "%u-%s", 7u, "ok");
    if (n != 4 || strcmp(buf, "7-ok") != 0) {
        return 1;
    }
    return 0;
}

static int test_fctprintf(void) {
    struct StrBuf out = {{0}, 0};
    int n = fctprintf(append_char, &out, "fct:%d", 99);
    if (n != 6 || strcmp(out.data, "fct:99") != 0) {
        return 1;
    }
    return 0;
}

static int test_vfctprintf(void) {
    struct StrBuf out = {{0}, 0};
    int n = call_vfctprintf(append_char, &out, "vfct:%s", "yes");
    if (n != 8 || strcmp(out.data, "vfct:yes") != 0) {
        return 1;
    }
    return 0;
}

int main(void) {
#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR
    if (test_printf() != 0) {
        return 1;
    }
    if (test_vprintf() != 0) {
        return 2;
    }
#endif
    if (test_sprintf() != 0) {
        return 3;
    }
    if (test_snprintf() != 0) {
        return 4;
    }
    if (test_vsnprintf() != 0) {
        return 5;
    }
    if (test_fctprintf() != 0) {
        return 6;
    }
    if (test_vfctprintf() != 0) {
        return 7;
    }
    return 0;
}
