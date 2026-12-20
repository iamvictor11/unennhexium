// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_FUN_UNENNHEXIUM_FUN_TYPE_LIST_HXX
#define UNENNHEXIUM_FUN_UNENNHEXIUM_FUN_TYPE_LIST_HXX
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

namespace unennhexium_internal_fun::type
{
// MARK: list
template <typename... Ts>
struct list final
{
public:
    using tuple_type   = std::tuple<Ts ...>;
    using variant_type = std::variant<Ts ...>;
public:
    static constexpr size_t size = sizeof...(Ts);
public:
    template <typename... Us> using append  = list<Ts ..., Us ...>;
    template <typename... Us> using prepend = list<Us ..., Ts ...>;
    template <typename T>     using snoc    = list<Ts ..., T>;
    template <typename T>     using cons    = list<T, Ts ...>;
    template <size_t N>       using at      = std::tuple_element_t<N, tuple_type>;
};

// MARK: append
template <typename A, typename B>
struct append;
template <typename... As, typename... Bs>
struct append<list<As ...>, list<Bs ...>> final
{
    using type = list<As ..., Bs ...>;
};
template <typename A, typename B>
using append_t = typename append<A, B>::type;

// MARK: concat
template <typename... Lists>
struct concat;
template <>
struct concat<> final
{
    using type = list<>;
};
template <typename L>
struct concat<L> final
{
    using type = L;
};
template <typename L1, typename L2, typename... Rest>
struct concat<L1, L2, Rest ...> final
{
    using type = typename concat<append_t<L1, L2>, Rest ...>::type;
};
template <typename... Lists>
using concat_t = typename concat<Lists ...>::type;
}

namespace unennhexium::fun::type
{
using ::unennhexium_internal_fun::type::list;
using ::unennhexium_internal_fun::type::append;
using ::unennhexium_internal_fun::type::append_t;
using ::unennhexium_internal_fun::type::concat;
using ::unennhexium_internal_fun::type::concat_t;
}

#endif
