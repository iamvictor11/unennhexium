// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

namespace kawaii_internal::fun::type
{
// MARK: list
template <typename... Ts>
struct list final
{
public:
    using tuple_type   = std::tuple<Ts...>;
    using variant_type = std::variant<Ts...>;
public:
    static constexpr size_t size = sizeof...(Ts);
public:
    template <typename... Us> using append  = list<Ts..., Us...>;
    template <typename... Us> using prepend = list<Us..., Ts...>;
    template <typename T>     using snoc    = list<Ts..., T>;
    template <typename T>     using cons    = list<T, Ts...>;
    template <size_t N>       using at      = std::tuple_element_t<N, tuple_type>;
};

// MARK: bridge
template <typename T>
struct to_list;
template <typename... Ts>
struct to_list<std::tuple<Ts...>> final { using type = list<Ts...>; };
template <typename T>
using to_list_t = typename to_list<T>::type;

template <typename T>
struct to_tuple;
template <typename... Ts>
struct to_tuple<list<Ts...>> final { using type = std::tuple<Ts...>; };
template <typename T>
using to_tuple_t = typename to_tuple<T>::type;

template <typename T>
struct to_variant;
template <typename... Ts>
struct to_variant<list<Ts...>> final { using type = std::variant<Ts...>; };
template <typename T>
using to_variant_t = typename to_variant<T>::type;

// MARK: is_empty
template <typename T>
struct is_empty final : std::false_type {};
template <>
struct is_empty<list<> > final : std::true_type {};
template <typename T>
inline constexpr bool is_empty_v = is_empty<T>::value;

// MARK: append
template <typename A, typename B>
struct append;
template <typename... As, typename... Bs>
struct append<list<As...>, list<Bs...> > final
{
    using type = list<As..., Bs...>;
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
struct concat<L1, L2, Rest...> final
{
    using type = typename concat<append_t<L1, L2>, Rest...>::type;
};
template <typename... Lists>
using concat_t = typename concat<Lists...>::type;

// MARK: nub
template <typename T>
struct nub;
template <typename... Ts>
struct nub<list<Ts...> > final
{
private:
    template <typename Acc, typename... Rest>
    struct impl;
    template <typename... As>
    struct impl<list<As...> >
    {
        using type = list<As...>;
    };
    template <typename... As, typename T2, typename... Rest>
    struct impl<list<As...>, T2, Rest...>
    {
        using next = std::conditional_t<
            (std::is_same_v<T2, As> || ...),
            list<As...>,
            list<As..., T2>
        >;
        using type = typename impl<next, Rest...>::type;
    };
public:
    using type = typename impl<list<>, Ts...>::type;
};
template <typename T>
using nub_t = typename nub<T>::type;

// MARK: head
template <typename L>
struct head;
template <typename T, typename... Rest>
struct head<list<T, Rest...> > final
{
    using type = T;
};
template <typename L>
using head_t = typename head<L>::type;

// MARK: tail
template <typename L>
struct tail;
template <typename T, typename... Rest>
struct tail<list<T, Rest...> > final
{
    using type = list<Rest...>;
};
template <typename L>
using tail_t = typename tail<L>::type;

// MARK: last
template <typename L>
struct last;
template <typename T>
struct last<list<T> > final
{
    using type = T;
};
template <typename T, typename... Rest>
struct last<list<T, Rest...> > final
{
    using type = typename last<list<Rest...> >::type;
};
template <typename L>
using last_t = typename last<L>::type;

// MARK: init
template <typename L>
struct init;
template <typename T>
struct init<list<T> > final
{
    using type = list<>;
};
template <typename T, typename... Rest>
struct init<list<T, Rest...> > final
{
    using type = typename append<list<T>, typename init<list<Rest...> >::type>::type;
};
template <typename L>
using init_t = typename init<L>::type;

// MARK: reverse
template <typename L>
struct reverse;
template <>
struct reverse<list<> > final
{
    using type = list<>;
};
template <typename T, typename... Rest>
struct reverse<list<T, Rest...> > final
{
    using type = typename append<typename reverse<list<Rest...> >::type, list<T> >::type;
};
template <typename L>
using reverse_t = typename reverse<L>::type;

// MARK: map
template <template <typename> class F, typename L>
struct map;
template <template <typename> class F, typename... Ts>
struct map<F, list<Ts...> > final
{
    using type = list<F<Ts>...>;
};
template <template <typename> class F, typename L>
using map_t = typename map<F, L>::type;

// MARK: filter
template <template <typename> class Pred, typename L>
struct filter;
template <template <typename> class Pred>
struct filter<Pred, list<> > final
{
    using type = list<>;
};
template <template <typename> class Pred, typename T, typename... Rest>
struct filter<Pred, list<T, Rest...> > final
{
private:
    using filtered_rest = typename filter<Pred, list<Rest...> >::type;
public:
    using type = std::conditional_t<
        Pred<T>::value,
        typename append<list<T>, filtered_rest>::type,
        filtered_rest
    >;
};
template <template <typename> class Pred, typename L>
using filter_t = typename filter<Pred, L>::type;

// MARK: take
template <size_t N, typename L>
struct take;
template <typename... Ts>
struct take<0, list<Ts...> > final
{
    using type = list<>;
};
template <size_t N>
struct take<N, list<> > final
{
    using type = list<>;
};
template <size_t N, typename T, typename... Rest>
struct take<N, list<T, Rest...> > final
{
    using type = typename append<list<T>, typename take<N - 1, list<Rest...> >::type>::type;
};
template <size_t N, typename L>
using take_t = typename take<N, L>::type;

// MARK: drop
template <size_t N, typename L>
struct drop;
template <typename... Ts>
struct drop<0, list<Ts...> > final
{
    using type = list<Ts...>;
};
template <size_t N>
struct drop<N, list<> > final
{
    using type = list<>;
};
template <size_t N, typename T, typename... Rest>
struct drop<N, list<T, Rest...> > final
{
    using type = typename drop<N - 1, list<Rest...> >::type;
};
template <size_t N, typename L>
using drop_t = typename drop<N, L>::type;

// MARK: insert_at
template <size_t N, typename T, typename L>
struct insert_at;
template <typename T, typename... Ts>
struct insert_at<0, T, list<Ts...> > final
{
    using type = list<T, Ts...>;
};
template <size_t N, typename T, typename First, typename... Rest>
struct insert_at<N, T, list<First, Rest...> > final
{
    static_assert(N <= sizeof...(Rest) + 1, "insert_at: N out of range");
    using type = typename append<list<First>, typename insert_at<N - 1, T, list<Rest...> >::type>::type;
};
template <size_t N, typename T, typename L>
using insert_at_t = typename insert_at<N, T, L>::type;

// MARK: erase_at
template <size_t N, typename L>
struct erase_at;
template <typename First, typename... Rest>
struct erase_at<0, list<First, Rest...> > final
{
    using type = list<Rest...>;
};
template <size_t N, typename First, typename... Rest>
struct erase_at<N, list<First, Rest...> > final
{
    static_assert(N <= sizeof...(Rest), "erase_at: N out of range");
    using type = typename append<list<First>, typename erase_at<N - 1, list<Rest...> >::type>::type;
};
template <size_t N, typename L>
using erase_at_t = typename erase_at<N, L>::type;

// MARK: ordering
struct lt {};
struct eq {};
struct gt {};

// MARK: insert
template <template <typename, typename> class Cmp, typename T, typename L>
struct insert;
template <template <typename, typename> class Cmp, typename T>
struct insert<Cmp, T, list<> > final
{
    using type = list<T>;
};
template <template <typename, typename> class Cmp, typename T, typename U, typename... Rest>
struct insert<Cmp, T, list<U, Rest...> > final
{
    using type = std::conditional_t<
        std::is_same_v<typename Cmp<T, U>::type, gt>,
        typename append<
            list<U>,
            typename insert<Cmp, T, list<Rest...> >::type
        >::type,
        list<T, U, Rest...>
    >;
};
template <template <typename, typename> class Cmp, typename T, typename L>
using insert_t = typename insert<Cmp, T, L>::type;

// MARK: erase
template <typename T, typename L>
struct erase;
template <typename T>
struct erase<T, list<> > final
{
    using type = list<>;
};
template <typename T, typename... Rest>
struct erase<T, list<T, Rest...> > final
{
    using type = list<Rest...>;
};
template <typename T, typename U, typename... Rest>
struct erase<T, list<U, Rest...> > final
{
    using type = typename append<
        list<U>,
        typename erase<T, list<Rest...> >::type
    >::type;
};
template <typename T, typename L>
using erase_t = typename erase<T, L>::type;

// MARK: foldl
template <template <typename, typename> class F, typename Init, typename L>
struct foldl;
template <template <typename, typename> class F, typename Init>
struct foldl<F, Init, list<> > final
{
    using type = Init;
};
template <template <typename, typename> class F, typename Init, typename T, typename... Rest>
struct foldl<F, Init, list<T, Rest...> > final
{
    using type = typename foldl<F, F<Init, T>, list<Rest...> >::type;
};
template <template <typename, typename> class F, typename Init, typename L>
using foldl_t = typename foldl<F, Init, L>::type;

// MARK: foldr
template <template <typename, typename> class F, typename Init, typename L>
struct foldr;
template <template <typename, typename> class F, typename Init>
struct foldr<F, Init, list<> > final
{
    using type = Init;
};
template <template <typename, typename> class F, typename Init, typename T, typename... Rest>
struct foldr<F, Init, list<T, Rest...> > final
{
    using type = F<T, typename foldr<F, Init, list<Rest...> >::type>;
};
template <template <typename, typename> class F, typename Init, typename L>
using foldr_t = typename foldr<F, Init, L>::type;

// MARK: zip
template <typename L1, typename L2>
struct zip;
template <typename... As, typename... Bs>
struct zip<list<As...>, list<Bs...> > final
{
    static_assert(sizeof...(As) == sizeof...(Bs), "zip: size mismatch");
    using type = list<std::pair<As, Bs>...>;
};
template <typename L1, typename L2>
using zip_t = typename zip<L1, L2>::type;

// MARK: zip_with
template <template <typename, typename> class F, typename L1, typename L2>
struct zip_with;
template <template <typename, typename> class F, typename... As, typename... Bs>
struct zip_with<F, list<As...>, list<Bs...> > final
{
    static_assert(sizeof...(As) == sizeof...(Bs), "zip_with: size mismatch");
    using type = list<F<As, Bs>...>;
};
template <template <typename, typename> class F, typename L1, typename L2>
using zip_with_t = typename zip_with<F, L1, L2>::type;

// MARK: elem
template <typename T, typename L>
struct elem;
template <typename T>
struct elem<T, list<> > final : std::false_type {};
template <typename T, typename... Ts>
struct elem<T, list<T, Ts...> > final : std::true_type {};
template <typename T, typename U, typename... Ts>
struct elem<T, list<U, Ts...> > final : elem<T, list<Ts...> > {};
template <typename T, typename L>
inline constexpr bool elem_v = elem<T, L>::value;

// MARK: count
template <typename T, typename L>
struct count;
template <typename T>
struct count<T, list<> > final : std::integral_constant<size_t, 0> {};
template <typename T, typename... Ts>
struct count<T, list<T, Ts...> > final
    : std::integral_constant<size_t, 1 + count<T, list<Ts...> >::value> {};
template <typename T, typename U, typename... Ts>
struct count<T, list<U, Ts...> > final
    : std::integral_constant<size_t, count<T, list<Ts...> >::value> {};
template <typename T, typename L>
inline constexpr size_t count_v = count<T, L>::value;

// MARK: elem_index
namespace detail
{
template <typename T, typename L>
struct elem_index_impl;
template <typename T>
struct elem_index_impl<T, list<> >
    : std::integral_constant<size_t, static_cast<size_t>(-1)> {};
template <typename T, typename... Ts>
struct elem_index_impl<T, list<T, Ts...> >
    : std::integral_constant<size_t, 0> {};
template <typename T, typename U, typename... Ts>
struct elem_index_impl<T, list<U, Ts...> >
    : std::integral_constant<size_t,
        elem_index_impl<T, list<Ts...> >::value == static_cast<size_t>(-1)
            ? static_cast<size_t>(-1)
            : elem_index_impl<T, list<Ts...> >::value + 1> {};
}
template <typename T, typename L, size_t Fallback = static_cast<size_t>(-1)>
struct elem_index final
    : std::integral_constant<
        size_t,
        detail::elem_index_impl<T, L>::value == static_cast<size_t>(-1)
            ? Fallback
            : detail::elem_index_impl<T, L>::value
    > {};
template <typename T, typename L, size_t Fallback = static_cast<size_t>(-1)>
inline constexpr size_t elem_index_v = elem_index<T, L, Fallback>::value;

// MARK: find
template <template <typename> class Pred, typename L, typename Fallback = void>
struct find;
template <template <typename> class Pred, typename Fallback>
struct find<Pred, list<>, Fallback> final
{
    using type = Fallback;
};
template <template <typename> class Pred, typename T, typename... Rest, typename Fallback>
struct find<Pred, list<T, Rest...>, Fallback> final
{
    using type = std::conditional_t<
        Pred<T>::value,
        T,
        typename find<Pred, list<Rest...>, Fallback>::type
    >;
};
template <template <typename> class Pred, typename L, typename Fallback = void>
using find_t = typename find<Pred, L, Fallback>::type;

// MARK: all
template <template <typename> class Pred, typename L>
struct all;
template <template <typename> class Pred>
struct all<Pred, list<> > final : std::true_type {};
template <template <typename> class Pred, typename T, typename... Rest>
struct all<Pred, list<T, Rest...> > final
    : std::bool_constant<Pred<T>::value && all<Pred, list<Rest...> >::value> {};
template <template <typename> class Pred, typename L>
inline constexpr bool all_v = all<Pred, L>::value;

// MARK: any
template <template <typename> class Pred, typename L>
struct any;
template <template <typename> class Pred>
struct any<Pred, list<> > final : std::false_type {};
template <template <typename> class Pred, typename T, typename... Rest>
struct any<Pred, list<T, Rest...> > final
    : std::bool_constant<Pred<T>::value || any<Pred, list<Rest...> >::value> {};
template <template <typename> class Pred, typename L>
inline constexpr bool any_v = any<Pred, L>::value;

// MARK: none
template <template <typename> class Pred, typename L>
struct none final { static constexpr bool value = !any_v<Pred, L>; };
template <template <typename> class Pred, typename L>
inline constexpr bool none_v = !any_v<Pred, L>;

// MARK: replicate
template <size_t N, typename T>
struct replicate;
template <typename T>
struct replicate<0, T> final
{
    using type = list<>;
};
template <size_t N, typename T>
struct replicate final
{
    using type = typename append<list<T>, typename replicate<N - 1, T>::type>::type;
};
template <size_t N, typename T>
using replicate_t = typename replicate<N, T>::type;

// MARK: join
template <typename L>
struct join;
template <>
struct join<list<> > final
{
    using type = list<>;
};
template <typename... Inner, typename... Rest>
struct join<list<list<Inner...>, Rest...> > final
{
    using type = typename append<list<Inner...>, typename join<list<Rest...> >::type>::type;
};
template <typename L>
using join_t = typename join<L>::type;

// MARK: iota
// 将索引作为 integral_constant 类型包，仅用于需要索引作为类型参数传给其他模板的场景
template <typename Seq>
struct iota;
template <size_t... Is>
struct iota<std::index_sequence<Is...> > final
{
    using type = list<std::integral_constant<size_t, Is>...>;
};
template <size_t N>
using iota_t = typename iota<std::make_index_sequence<N> >::type;
}

namespace kawaii::fun::type
{
using ::kawaii_internal::fun::type::list;
using ::kawaii_internal::fun::type::to_list;
using ::kawaii_internal::fun::type::to_list_t;
using ::kawaii_internal::fun::type::to_tuple;
using ::kawaii_internal::fun::type::to_tuple_t;
using ::kawaii_internal::fun::type::to_variant;
using ::kawaii_internal::fun::type::to_variant_t;
using ::kawaii_internal::fun::type::is_empty;
using ::kawaii_internal::fun::type::is_empty_v;
using ::kawaii_internal::fun::type::append;
using ::kawaii_internal::fun::type::append_t;
using ::kawaii_internal::fun::type::concat;
using ::kawaii_internal::fun::type::concat_t;
using ::kawaii_internal::fun::type::nub;
using ::kawaii_internal::fun::type::nub_t;
using ::kawaii_internal::fun::type::head;
using ::kawaii_internal::fun::type::head_t;
using ::kawaii_internal::fun::type::tail;
using ::kawaii_internal::fun::type::tail_t;
using ::kawaii_internal::fun::type::last;
using ::kawaii_internal::fun::type::last_t;
using ::kawaii_internal::fun::type::init;
using ::kawaii_internal::fun::type::init_t;
using ::kawaii_internal::fun::type::reverse;
using ::kawaii_internal::fun::type::reverse_t;
using ::kawaii_internal::fun::type::map;
using ::kawaii_internal::fun::type::map_t;
using ::kawaii_internal::fun::type::filter;
using ::kawaii_internal::fun::type::filter_t;
using ::kawaii_internal::fun::type::take;
using ::kawaii_internal::fun::type::take_t;
using ::kawaii_internal::fun::type::drop;
using ::kawaii_internal::fun::type::drop_t;
using ::kawaii_internal::fun::type::insert_at;
using ::kawaii_internal::fun::type::insert_at_t;
using ::kawaii_internal::fun::type::erase_at;
using ::kawaii_internal::fun::type::erase_at_t;
using ::kawaii_internal::fun::type::lt;
using ::kawaii_internal::fun::type::eq;
using ::kawaii_internal::fun::type::gt;
using ::kawaii_internal::fun::type::insert;
using ::kawaii_internal::fun::type::insert_t;
using ::kawaii_internal::fun::type::erase;
using ::kawaii_internal::fun::type::erase_t;
using ::kawaii_internal::fun::type::foldl;
using ::kawaii_internal::fun::type::foldl_t;
using ::kawaii_internal::fun::type::foldr;
using ::kawaii_internal::fun::type::foldr_t;
using ::kawaii_internal::fun::type::zip;
using ::kawaii_internal::fun::type::zip_t;
using ::kawaii_internal::fun::type::zip_with;
using ::kawaii_internal::fun::type::zip_with_t;
using ::kawaii_internal::fun::type::elem;
using ::kawaii_internal::fun::type::elem_v;
using ::kawaii_internal::fun::type::count;
using ::kawaii_internal::fun::type::count_v;
using ::kawaii_internal::fun::type::elem_index;
using ::kawaii_internal::fun::type::elem_index_v;
using ::kawaii_internal::fun::type::find;
using ::kawaii_internal::fun::type::find_t;
using ::kawaii_internal::fun::type::all;
using ::kawaii_internal::fun::type::all_v;
using ::kawaii_internal::fun::type::any;
using ::kawaii_internal::fun::type::any_v;
using ::kawaii_internal::fun::type::none;
using ::kawaii_internal::fun::type::none_v;
using ::kawaii_internal::fun::type::replicate;
using ::kawaii_internal::fun::type::replicate_t;
using ::kawaii_internal::fun::type::join;
using ::kawaii_internal::fun::type::join_t;
using ::kawaii_internal::fun::type::iota;
using ::kawaii_internal::fun::type::iota_t;
}
