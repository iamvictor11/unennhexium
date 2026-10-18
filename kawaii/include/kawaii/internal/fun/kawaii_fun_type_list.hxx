// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

namespace kawaii_internal::fun
{
// MARK: type_list
template <typename... Ts>
struct type_list final
{
public:
    using tuple_type = std::tuple<Ts...>;
    using variant_type = std::variant<Ts...>;
public:
    static constexpr size_t size = sizeof...(Ts);
public:
    template <typename... Us> using append  = type_list<Ts..., Us...>;
    template <typename... Us> using prepend = type_list<Us..., Ts...>;
    template <typename T> using snoc = type_list<Ts..., T>;
    template <typename T> using cons = type_list<T, Ts...>;
    template <size_t N> using at = std::tuple_element_t<N, tuple_type>;
};

// MARK: null
template <typename T>
struct null final : std::false_type {};
template <>
struct null<type_list<> > final : std::true_type {};
template <typename T>
inline constexpr bool null_v = null<T>::value;

// MARK: append
template <typename A, typename B>
struct append;
template <typename... As, typename... Bs>
struct append<type_list<As...>, type_list<Bs...> > final
{
    using type = type_list<As..., Bs...>;
};
template <typename A, typename B>
using append_t = typename append<A, B>::type;

// MARK: concat
template <typename... Lists>
struct concat;
template <>
struct concat<> final
{
    using type = type_list<>;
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
struct nub<type_list<Ts...> > final
{
private:
    template <typename Acc, typename... Rest>
    struct impl;
    template <typename... As>
    struct impl<type_list<As...> >
    {
        using type = type_list<As...>;
    };
    template <typename... As, typename T2, typename... Rest>
    struct impl<type_list<As...>, T2, Rest...>
    {
        using next = std::conditional_t<
            (std::is_same_v<T2, As> || ...),
            type_list<As...>,
            type_list<As..., T2>
        >;
        using type = typename impl<next, Rest...>::type;
    };
public:
    using type = typename impl<type_list<>, Ts...>::type;
};
template <typename T>
using nub_t = typename nub<T>::type;

// MARK: head
template <typename L>
struct head;
template <typename T, typename... Rest>
struct head<type_list<T, Rest...> > final
{
    using type = T;
};
template <typename L>
using head_t = typename head<L>::type;

// MARK: tail
template <typename L>
struct tail;
template <typename T, typename... Rest>
struct tail<type_list<T, Rest...> > final
{
    using type = type_list<Rest...>;
};
template <typename L>
using tail_t = typename tail<L>::type;

// MARK: last
template <typename L>
struct last;
template <typename T>
struct last<type_list<T> > final
{
    using type = T;
};
template <typename T, typename... Rest>
struct last<type_list<T, Rest...> > final
{
    using type = typename last<type_list<Rest...> >::type;
};
template <typename L>
using last_t = typename last<L>::type;

// MARK: init
template <typename L>
struct init;
template <typename T>
struct init<type_list<T> > final
{
    using type = type_list<>;
};
template <typename T, typename... Rest>
struct init<type_list<T, Rest...> > final
{
    using type = typename append<type_list<T>, typename init<type_list<Rest...> >::type>::type;
};
template <typename L>
using init_t = typename init<L>::type;

// MARK: reverse
template <typename L>
struct reverse;
template <>
struct reverse<type_list<> > final
{
    using type = type_list<>;
};
template <typename T, typename... Rest>
struct reverse<type_list<T, Rest...> > final
{
    using type = typename append<typename reverse<type_list<Rest...> >::type, type_list<T> >::type;
};
template <typename L>
using reverse_t = typename reverse<L>::type;

// MARK: map
template <template <typename> class F, typename L>
struct map;
template <template <typename> class F, typename... Ts>
struct map<F, type_list<Ts...> > final
{
    using type = type_list<F<Ts>...>;
};
template <template <typename> class F, typename L>
using map_t = typename map<F, L>::type;

// MARK: filter
template <template <typename> class Pred, typename L>
struct filter;
template <template <typename> class Pred>
struct filter<Pred, type_list<> > final
{
    using type = type_list<>;
};
template <template <typename> class Pred, typename T, typename... Rest>
struct filter<Pred, type_list<T, Rest...> > final
{
private:
    using filtered_rest = typename filter<Pred, type_list<Rest...> >::type;
public:
    using type = std::conditional_t<
        Pred<T>::value,
        typename append<type_list<T>, filtered_rest>::type,
        filtered_rest
    >;
};
template <template <typename> class Pred, typename L>
using filter_t = typename filter<Pred, L>::type;

// MARK: take
template <size_t N, typename L>
struct take;
template <typename T, typename... Rest>
struct take<0, type_list<T, Rest...> > final
{
    using type = type_list<>;
};
template <>
struct take<0, type_list<> > final
{
    using type = type_list<>;
};
template <size_t N, typename T, typename... Rest>
struct take<N, type_list<T, Rest...> > final
{
    static_assert(N <= sizeof...(Rest) + 1, "take: N out of range");
    using type = typename append<type_list<T>, typename take<N - 1, type_list<Rest...> >::type>::type;
};
template <size_t N, typename L>
using take_t = typename take<N, L>::type;

// MARK: drop
template <size_t N, typename L>
struct drop;
template <typename T, typename... Rest>
struct drop<0, type_list<T, Rest...> > final
{
    using type = type_list<T, Rest...>;
};
template <>
struct drop<0, type_list<> > final
{
    using type = type_list<>;
};
template <size_t N, typename T, typename... Rest>
struct drop<N, type_list<T, Rest...> > final
{
    static_assert(N <= sizeof...(Rest) + 1, "drop: N out of range");
    using type = typename drop<N - 1, type_list<Rest...> >::type;
};
template <size_t N, typename L>
using drop_t = typename drop<N, L>::type;

// MARK: insert_at
template <size_t N, typename T, typename L>
struct insert_at;
template <typename T, typename... Ts>
struct insert_at<0, T, type_list<Ts...> > final
{
    using type = type_list<T, Ts...>;
};
template <size_t N, typename T, typename First, typename... Rest>
struct insert_at<N, T, type_list<First, Rest...> > final
{
    using type = typename append<type_list<First>, typename insert_at<N - 1, T, type_list<Rest...> >::type>::type;
};
template <size_t N, typename T, typename L>
using insert_at_t = typename insert_at<N, T, L>::type;

// MARK: erase_at
template <size_t N, typename L>
struct erase_at;
template <typename First, typename... Rest>
struct erase_at<0, type_list<First, Rest...> > final
{
    using type = type_list<Rest...>;
};
template <size_t N, typename First, typename... Rest>
struct erase_at<N, type_list<First, Rest...> > final
{
    using type = typename append<type_list<First>, typename erase_at<N - 1, type_list<Rest...> >::type>::type;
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
struct insert<Cmp, T, type_list<> > final
{
    using type = type_list<T>;
};

template <template <typename, typename> class Cmp, typename T, typename U, typename... Rest>
struct insert<Cmp, T, type_list<U, Rest...> > final
{
    using type = std::conditional_t<
        std::is_same_v<typename Cmp<T, U>::type, gt>,
        typename append<
            type_list<U>,
            typename insert<Cmp, T, type_list<Rest...> >::type
        >::type,
        type_list<T, U, Rest...>
    >;
};

template <template <typename, typename> class Cmp, typename T, typename L>
using insert_t = typename insert<Cmp, T, L>::type;

// MARK: erase
template <typename T, typename L>
struct erase;

template <typename T>
struct erase<T, type_list<> > final
{
    using type = type_list<>;
};

template <typename T, typename... Rest>
struct erase<T, type_list<T, Rest...> > final
{
    using type = type_list<Rest...>;
};

template <typename T, typename U, typename... Rest>
struct erase<T, type_list<U, Rest...> > final
{
    using type = typename append<
        type_list<U>,
        typename erase<T, type_list<Rest...> >::type
    >::type;
};

template <typename T, typename L>
using erase_t = typename erase<T, L>::type;

// MARK: foldl
template <template <typename, typename> class F, typename Init, typename L>
struct foldl;
template <template <typename, typename> class F, typename Init>
struct foldl<F, Init, type_list<> > final
{
    using type = Init;
};
template <template <typename, typename> class F, typename Init, typename T, typename... Rest>
struct foldl<F, Init, type_list<T, Rest...> > final
{
    using type = typename foldl<F, F<Init, T>, type_list<Rest...> >::type;
};
template <template <typename, typename> class F, typename Init, typename L>
using foldl_t = typename foldl<F, Init, L>::type;

// MARK: foldr
template <template <typename, typename> class F, typename Init, typename L>
struct foldr;
template <template <typename, typename> class F, typename Init>
struct foldr<F, Init, type_list<> > final
{
    using type = Init;
};
template <template <typename, typename> class F, typename Init, typename T, typename... Rest>
struct foldr<F, Init, type_list<T, Rest...> > final
{
    using type = F<T, typename foldr<F, Init, type_list<Rest...> >::type>;
};
template <template <typename, typename> class F, typename Init, typename L>
using foldr_t = typename foldr<F, Init, L>::type;

// MARK: zip
template <typename L1, typename L2>
struct zip;
template <typename... As, typename... Bs>
struct zip<type_list<As...>, type_list<Bs...> > final
{
    static_assert(sizeof...(As) == sizeof...(Bs), "zip: size mismatch");
    using type = type_list<std::pair<As, Bs>...>;
};
template <typename L1, typename L2>
using zip_t = typename zip<L1, L2>::type;

// MARK: zip_with
template <template <typename, typename> class F, typename L1, typename L2>
struct zip_with;
template <template <typename, typename> class F, typename... As, typename... Bs>
struct zip_with<F, type_list<As...>, type_list<Bs...> > final
{
    static_assert(sizeof...(As) == sizeof...(Bs), "zip_with: size mismatch");
    using type = type_list<F<As, Bs>...>;
};
template <template <typename, typename> class F, typename L1, typename L2>
using zip_with_t = typename zip_with<F, L1, L2>::type;

// MARK: elem
template <typename T, typename L>
struct elem;
template <typename T>
struct elem<T, type_list<> > final : std::false_type {};
template <typename T, typename... Ts>
struct elem<T, type_list<T, Ts...> > final : std::true_type {};
template <typename T, typename U, typename... Ts>
struct elem<T, type_list<U, Ts...> > final : elem<T, type_list<Ts...> > {};
template <typename T, typename L>
inline constexpr bool elem_v = elem<T, L>::value;

// MARK: count
template <typename T, typename L>
struct count;
template <typename T>
struct count<T, type_list<> > final : std::integral_constant<size_t, 0> {};
template <typename T, typename... Ts>
struct count<T, type_list<T, Ts...> > final : std::integral_constant<size_t, 1 + count<T, type_list<Ts...> >::value> {};
template <typename T, typename U, typename... Ts>
struct count<T, type_list<U, Ts...> > final : std::integral_constant<size_t, count<T, type_list<Ts...> >::value> {};
template <typename T, typename L>
inline constexpr size_t count_v = count<T, L>::value;

// MARK: elem_index
template <typename T, typename L>
struct elem_index;
template <typename T, typename... Ts>
struct elem_index<T, type_list<T, Ts...> > final : std::integral_constant<size_t, 0> {};
template <typename T, typename U, typename... Ts>
struct elem_index<T, type_list<U, Ts...> > final : std::integral_constant<size_t, 1 + elem_index<T, type_list<Ts...> >::value> {};
template <typename T, typename L>
inline constexpr size_t elem_index_v = elem_index<T, L>::value;

// MARK: find
template <template <typename> class Pred, typename L, typename Fallback = void>
struct find;
template <template <typename> class Pred, typename Fallback>
struct find<Pred, type_list<>, Fallback> final
{
    using type = Fallback;
};
template <template <typename> class Pred, typename T, typename... Rest, typename Fallback>
struct find<Pred, type_list<T, Rest...>, Fallback> final
{
    using type = std::conditional_t<
        Pred<T>::value,
        T,
        typename find<Pred, type_list<Rest...>, Fallback>::type
    >;
};
template <template <typename> class Pred, typename L, typename Fallback = void>
using find_t = typename find<Pred, L, Fallback>::type;

// MARK: all
template <template <typename> class Pred, typename L>
struct all;
template <template <typename> class Pred>
struct all<Pred, type_list<> > final : std::true_type {};
template <template <typename> class Pred, typename T, typename... Rest>
struct all<Pred, type_list<T, Rest...> > final : std::bool_constant<Pred<T>::value && all<Pred, type_list<Rest...> >::value> {};
template <template <typename> class Pred, typename L>
inline constexpr bool all_v = all<Pred, L>::value;

// MARK: any
template <template <typename> class Pred, typename L>
struct any;
template <template <typename> class Pred>
struct any<Pred, type_list<> > final : std::false_type {};
template <template <typename> class Pred, typename T, typename... Rest>
struct any<Pred, type_list<T, Rest...> > final : std::bool_constant<Pred<T>::value || any<Pred, type_list<Rest...> >::value> {};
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
    using type = type_list<>;
};
template <size_t N, typename T>
struct replicate final
{
    using type = typename append<type_list<T>, typename replicate<N - 1, T>::type>::type;
};
template <size_t N, typename T>
using replicate_t = typename replicate<N, T>::type;

// MARK: join
template <typename L>
struct join;
template <>
struct join<type_list<> > final
{
    using type = type_list<>;
};
template <typename... Inner, typename... Rest>
struct join<type_list<type_list<Inner...>, Rest...> > final
{
    using type = typename append<type_list<Inner...>, typename join<type_list<Rest...> >::type>::type;
};
template <typename L>
using join_t = typename join<L>::type;

// MARK: iota
template <typename Seq>
struct iota;
template <size_t... Is>
struct iota<std::index_sequence<Is...> > final
{
    using type = type_list<std::integral_constant<size_t, Is>...>;
};
template <size_t N>
using iota_t = typename iota<std::make_index_sequence<N> >::type;

// MARK: id
struct id
{
    template <typename T>
    constexpr T&& operator()(T&& x) const noexcept
    {
        return std::forward<T>(x);
    }
};

// MARK: constant
template <auto V>
struct constant final
{
    template <typename... Args>
    constexpr auto operator()(Args&&...) const noexcept -> decltype(V)
    {
        return V;
    }
};

// MARK: flip
struct flip final
{
    template <typename F, typename A, typename B>
    constexpr auto operator()(F&& f, A&& a, B&& b) const
        -> decltype(std::forward<F>(f)(std::forward<B>(b), std::forward<A>(a)))
    {
        return std::forward<F>(f)(std::forward<B>(b), std::forward<A>(a));
    }
};

// MARK: compose
template <typename... Fs>
struct compose;
template <>
struct compose<> final : id {};
template <typename F>
struct compose<F> final
{
    template <typename T>
    constexpr auto operator()(T&& x) const
    {
        return F{}(std::forward<T>(x));
    }
};
template <typename F, typename... Rest>
struct compose<F, Rest...> final
{
    template <typename T>
    constexpr auto operator()(T&& x) const
    {
        return F{}(compose<Rest...>{}(std::forward<T>(x)));
    }
};

// MARK: pipe
template <typename... Fs>
struct pipe;
template <>
struct pipe<> final : id {};
template <typename F>
struct pipe<F> final
{
    template <typename T>
    constexpr auto operator()(T&& x) const
    {
        return F{}(std::forward<T>(x));
    }
};
template <typename F, typename... Rest>
struct pipe<F, Rest...> final
{
    template <typename T>
    constexpr auto operator()(T&& x) const
    {
        return pipe<Rest...>{}(F{}(std::forward<T>(x)));
    }
};
}

namespace kawaii::fun
{
using ::kawaii_internal::fun::null;
using ::kawaii_internal::fun::null_v;
using ::kawaii_internal::fun::type_list;
using ::kawaii_internal::fun::append;
using ::kawaii_internal::fun::append_t;
using ::kawaii_internal::fun::concat;
using ::kawaii_internal::fun::concat_t;
using ::kawaii_internal::fun::nub;
using ::kawaii_internal::fun::nub_t;
using ::kawaii_internal::fun::head;
using ::kawaii_internal::fun::head_t;
using ::kawaii_internal::fun::tail;
using ::kawaii_internal::fun::tail_t;
using ::kawaii_internal::fun::last;
using ::kawaii_internal::fun::last_t;
using ::kawaii_internal::fun::init;
using ::kawaii_internal::fun::init_t;
using ::kawaii_internal::fun::reverse;
using ::kawaii_internal::fun::reverse_t;
using ::kawaii_internal::fun::map;
using ::kawaii_internal::fun::map_t;
using ::kawaii_internal::fun::filter;
using ::kawaii_internal::fun::filter_t;
using ::kawaii_internal::fun::take;
using ::kawaii_internal::fun::take_t;
using ::kawaii_internal::fun::drop;
using ::kawaii_internal::fun::drop_t;
using ::kawaii_internal::fun::insert_at;
using ::kawaii_internal::fun::insert_at_t;
using ::kawaii_internal::fun::erase_at;
using ::kawaii_internal::fun::erase_at_t;
using ::kawaii_internal::fun::lt;
using ::kawaii_internal::fun::eq;
using ::kawaii_internal::fun::gt;
using ::kawaii_internal::fun::insert;
using ::kawaii_internal::fun::insert_t;
using ::kawaii_internal::fun::erase;
using ::kawaii_internal::fun::erase_t;
using ::kawaii_internal::fun::foldl;
using ::kawaii_internal::fun::foldl_t;
using ::kawaii_internal::fun::foldr;
using ::kawaii_internal::fun::foldr_t;
using ::kawaii_internal::fun::zip;
using ::kawaii_internal::fun::zip_t;
using ::kawaii_internal::fun::zip_with;
using ::kawaii_internal::fun::zip_with_t;
using ::kawaii_internal::fun::elem;
using ::kawaii_internal::fun::elem_v;
using ::kawaii_internal::fun::count;
using ::kawaii_internal::fun::count_v;
using ::kawaii_internal::fun::elem_index;
using ::kawaii_internal::fun::elem_index_v;
using ::kawaii_internal::fun::find;
using ::kawaii_internal::fun::find_t;
using ::kawaii_internal::fun::all;
using ::kawaii_internal::fun::all_v;
using ::kawaii_internal::fun::any;
using ::kawaii_internal::fun::any_v;
using ::kawaii_internal::fun::none;
using ::kawaii_internal::fun::none_v;
using ::kawaii_internal::fun::replicate;
using ::kawaii_internal::fun::replicate_t;
using ::kawaii_internal::fun::join;
using ::kawaii_internal::fun::join_t;
using ::kawaii_internal::fun::iota;
using ::kawaii_internal::fun::iota_t;
using ::kawaii_internal::fun::id;
using ::kawaii_internal::fun::constant;
using ::kawaii_internal::fun::flip;
using ::kawaii_internal::fun::compose;
using ::kawaii_internal::fun::pipe;
}
