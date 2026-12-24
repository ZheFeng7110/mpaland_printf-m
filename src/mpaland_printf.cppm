module;
#include <mpaland/printf.hpp>

export module zhefeng7110.mwrap.mpaland_printf;
export import zhefeng7110.mwrap.mpaland_printf.macros;

export namespace mpaland {

#ifndef PRINTF_DISABLE_SUPPORT_PUTCHAR
using mpaland::printf;
using mpaland::vprintf;
#endif
using mpaland::sprintf;
using mpaland::snprintf;
using mpaland::vsnprintf;
using mpaland::fctprintf;
using mpaland::vfctprintf;

} // namespace mpaland
