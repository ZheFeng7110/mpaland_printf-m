module;
// Capture private defines before #undef so exported names are not macro-expanded.
#ifdef PRINTF_DISABLE_SUPPORT_FLOAT
constexpr bool k_disable_support_float = true;
#undef PRINTF_DISABLE_SUPPORT_FLOAT
#else
constexpr bool k_disable_support_float = false;
#endif

#ifdef PRINTF_DISABLE_SUPPORT_EXPONENTIAL
constexpr bool k_disable_support_exponential = true;
#undef PRINTF_DISABLE_SUPPORT_EXPONENTIAL
#else
constexpr bool k_disable_support_exponential = false;
#endif

#ifdef PRINTF_DISABLE_SUPPORT_LONG_LONG
constexpr bool k_disable_support_long_long = true;
#undef PRINTF_DISABLE_SUPPORT_LONG_LONG
#else
constexpr bool k_disable_support_long_long = false;
#endif

#ifdef PRINTF_DISABLE_SUPPORT_PTRDIFF_T
constexpr bool k_disable_support_ptrdiff_t = true;
#undef PRINTF_DISABLE_SUPPORT_PTRDIFF_T
#else
constexpr bool k_disable_support_ptrdiff_t = false;
#endif

#ifdef PRINTF_DISABLE_SUPPORT_PUTCHAR
constexpr bool k_disable_support_putchar = true;
#undef PRINTF_DISABLE_SUPPORT_PUTCHAR
#else
constexpr bool k_disable_support_putchar = false;
#endif

constexpr unsigned int k_ntoa_buffer_size        = PRINTF_NTOA_BUFFER_SIZE;
#undef PRINTF_NTOA_BUFFER_SIZE
constexpr unsigned int k_ftoa_buffer_size        = PRINTF_FTOA_BUFFER_SIZE;
#undef PRINTF_FTOA_BUFFER_SIZE
constexpr unsigned int k_default_float_precision = PRINTF_DEFAULT_FLOAT_PRECISION;
#undef PRINTF_DEFAULT_FLOAT_PRECISION
constexpr double       k_max_float               = PRINTF_MAX_FLOAT;
#undef PRINTF_MAX_FLOAT

export module zhefeng7110.mwrap.mpaland_printf.macros;

export namespace mpaland_printf::macros {

inline constexpr bool         PRINTF_DISABLE_SUPPORT_FLOAT       = k_disable_support_float;
inline constexpr bool         PRINTF_DISABLE_SUPPORT_EXPONENTIAL = k_disable_support_exponential;
inline constexpr bool         PRINTF_DISABLE_SUPPORT_LONG_LONG   = k_disable_support_long_long;
inline constexpr bool         PRINTF_DISABLE_SUPPORT_PTRDIFF_T   = k_disable_support_ptrdiff_t;
inline constexpr bool         PRINTF_DISABLE_SUPPORT_PUTCHAR     = k_disable_support_putchar;
inline constexpr unsigned int PRINTF_NTOA_BUFFER_SIZE            = k_ntoa_buffer_size;
inline constexpr unsigned int PRINTF_FTOA_BUFFER_SIZE            = k_ftoa_buffer_size;
inline constexpr unsigned int PRINTF_DEFAULT_FLOAT_PRECISION     = k_default_float_precision;
inline constexpr double       PRINTF_MAX_FLOAT                   = k_max_float;

} // namespace mpaland_printf::macros
