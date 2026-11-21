// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_FUN_KAWAII_FUN_OVERLOAD_HXX
#define KAWAII_FUN_KAWAII_FUN_OVERLOAD_HXX
#include <cstdint>
#include <type_traits>
#include <utility>
#include <variant>

namespace kawaii_internal::fun
{
// MARK: overload
template <typename... Lambdas>
struct overload final : Lambdas...
{
    using Lambdas::operator()...;
};
template <typename... Lambdas>
overload(Lambdas...) -> overload<Lambdas...>;

// MARK: match
template <typename V, typename... Fs>
constexpr decltype(auto) match(V&& v, Fs&&... fs)
{
    return std::visit(
        overload<std::decay_t<Fs>...>{std::forward<Fs>(fs)...},
        std::forward<V>(v)
    );
}

// MARK: foreach
template<typename F, typename... Ts>
void foreach(F&& fn, Ts&&... args)
{
    if constexpr (sizeof...(Ts) == 0)
    {
        return;
    }
    else
    {
        if constexpr ((std::is_same_v<std::remove_cvref_t<std::invoke_result_t<F&, Ts> >, bool> && ...))
            (fn(std::forward<Ts>(args)) && ...);
        else
            (fn(std::forward<Ts>(args)), ...);
    }
}
}
namespace kawaii::fun
{
template <typename... Lambdas>
using overload = ::kawaii_internal::fun::overload<Lambdas...>;
using ::kawaii_internal::fun::match;
using ::kawaii_internal::fun::foreach;
}

#endif
