// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstddef>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace kawaii_internal::fun::value
{
// MARK: npos
inline constexpr size_t npos = static_cast<size_t>(-1);

// MARK: detail
namespace detail
{
template <typename Tuple>
using tuple_size = std::tuple_size<std::remove_reference_t<Tuple> >;

template <typename Tuple, size_t... Is>
constexpr auto take_impl(Tuple&& t, std::index_sequence<Is...>)
{
    return std::make_tuple(std::get<Is>(std::forward<Tuple>(t))...);
}

template <size_t Offset, typename Tuple, size_t... Is>
constexpr auto drop_impl(Tuple&& t, std::index_sequence<Is...>)
{
    return std::make_tuple(std::get<Offset + Is>(std::forward<Tuple>(t))...);
}

template <typename Tuple, size_t... Is>
constexpr auto tail_impl(Tuple&& t, std::index_sequence<Is...>)
{
    return std::make_tuple(std::get<Is + 1>(std::forward<Tuple>(t))...);
}

template <typename Tuple, size_t... Is>
constexpr auto reverse_impl(Tuple&& t, std::index_sequence<Is...>)
{
    constexpr size_t N = sizeof...(Is);
    return std::make_tuple(std::get<N - 1 - Is>(std::forward<Tuple>(t))...);
}

template <typename F, typename Tuple, size_t... Is>
constexpr auto map_impl(F&& f, Tuple&& t, std::index_sequence<Is...>)
{
    return std::make_tuple(std::invoke(f, std::get<Is>(std::forward<Tuple>(t)))...);
}

template <template <typename> class Pred, typename T>
constexpr auto filter_one(T&& v)
{
    if constexpr (Pred<std::decay_t<T> >::value)
    {
        return std::make_tuple(std::forward<T>(v));
    }
    else
    {
        return std::tuple<> {};
    }
}

template <template <typename> class Pred, typename Tuple, size_t... Is>
constexpr auto filter_impl(Tuple&& t, std::index_sequence<Is...>)
{
    return std::tuple_cat(filter_one<Pred>(std::get<Is>(std::forward<Tuple>(t)))...);
}

template <size_t I, typename F, typename Init, typename Tuple>
constexpr auto foldl_impl(F&& f, Init&& init, Tuple&& t)
{
    if constexpr (I == tuple_size<Tuple>::value)
    {
        return std::forward<Init>(init);
    }
    else
    {
        auto next = std::invoke(f, std::forward<Init>(init), std::get<I>(std::forward<Tuple>(t)));
        return foldl_impl<I + 1>(std::forward<F>(f), std::move(next), std::forward<Tuple>(t));
    }
}

template <size_t N, typename F, typename Init, typename Tuple>
constexpr auto foldr_impl(F&& f, Init&& init, Tuple&& t)
{
    if constexpr (N == 0)
    {
        return std::forward<Init>(init);
    }
    else
    {
        auto rest = foldr_impl<N - 1>(std::forward<F>(f), std::forward<Init>(init), std::forward<Tuple>(t));
        return std::invoke(f, std::get<N - 1>(std::forward<Tuple>(t)), std::move(rest));
    }
}

template <typename F, typename A, typename B, size_t... Is>
constexpr auto zip_with_impl(F&& f, A&& a, B&& b, std::index_sequence<Is...>)
{
    return std::make_tuple(std::invoke(f,
        std::get<Is>(std::forward<A>(a)),
        std::get<Is>(std::forward<B>(b)))...);
}

template <typename Pred, typename Tuple, size_t... Is>
constexpr size_t find_index_if_impl(Pred pred, const Tuple& t, std::index_sequence<Is...>)
{
    size_t result = npos;
    ((result == npos && pred(std::get<Is>(t)) ? (result = Is, void()) : void()), ...);
    return result;
}

template <typename T, size_t... Is>
constexpr auto replicate_impl(T&& v, std::index_sequence<Is...>)
{
    return std::make_tuple(((void)Is, v)...);
}

template <typename... Fs>
struct compose_fn;
template <>
struct compose_fn<> final
{
    template <typename T>
    constexpr T&& operator()(T&& x) const noexcept { return std::forward<T>(x); }
};
template <typename F>
struct compose_fn<F> final
{
    F f;
    template <typename FF>
    constexpr explicit compose_fn(FF&& ff) : f(std::forward<FF>(ff)) {}
    template <typename T>
    constexpr auto operator()(T&& x) { return std::invoke(f, std::forward<T>(x)); }
};
template <typename F, typename... Rest>
struct compose_fn<F, Rest...> final
{
    F f;
    compose_fn<Rest...> rest;
    template <typename FF, typename... RR>
    constexpr compose_fn(FF&& ff, RR&&... rr) : f(std::forward<FF>(ff)), rest(std::forward<RR>(rr)...) {}
    template <typename T>
    constexpr auto operator()(T&& x) { return std::invoke(f, rest(std::forward<T>(x))); }
};

template <typename... Fs>
struct pipe_fn;
template <>
struct pipe_fn<> final
{
    template <typename T>
    constexpr T&& operator()(T&& x) const noexcept { return std::forward<T>(x); }
};
template <typename F>
struct pipe_fn<F> final
{
    F f;
    template <typename FF>
    constexpr explicit pipe_fn(FF&& ff) : f(std::forward<FF>(ff)) {}
    template <typename T>
    constexpr auto operator()(T&& x) { return std::invoke(f, std::forward<T>(x)); }
};
template <typename F, typename... Rest>
struct pipe_fn<F, Rest...> final
{
    F f;
    pipe_fn<Rest...> rest;
    template <typename FF, typename... RR>
    constexpr pipe_fn(FF&& ff, RR&&... rr) : f(std::forward<FF>(ff)), rest(std::forward<RR>(rr)...) {}
    template <typename T>
    constexpr auto operator()(T&& x) { return rest(std::invoke(f, std::forward<T>(x))); }
};
}

// MARK: head
template <typename Tuple>
constexpr decltype(auto) head(Tuple&& t)
{
    static_assert(detail::tuple_size<Tuple>::value > 0, "head: empty tuple");
    return std::get<0>(std::forward<Tuple>(t));
}

// MARK: last
template <typename Tuple>
constexpr decltype(auto) last(Tuple&& t)
{
    static_assert(detail::tuple_size<Tuple>::value > 0, "last: empty tuple");
    return std::get<detail::tuple_size<Tuple>::value - 1>(std::forward<Tuple>(t));
}

// MARK: tail
template <typename Tuple>
constexpr auto tail(Tuple&& t)
{
    static_assert(detail::tuple_size<Tuple>::value > 0, "tail: empty tuple");
    return detail::tail_impl(std::forward<Tuple>(t), std::make_index_sequence<detail::tuple_size<Tuple>::value - 1> {});
}

// MARK: init
template <typename Tuple>
constexpr auto init(Tuple&& t)
{
    static_assert(detail::tuple_size<Tuple>::value > 0, "init: empty tuple");
    return detail::take_impl(std::forward<Tuple>(t), std::make_index_sequence<detail::tuple_size<Tuple>::value - 1> {});
}

// MARK: reverse
template <typename Tuple>
constexpr auto reverse(Tuple&& t)
{
    return detail::reverse_impl(std::forward<Tuple>(t), std::make_index_sequence<detail::tuple_size<Tuple>::value> {});
}

// MARK: append
template <typename A, typename B>
constexpr auto append(A&& a, B&& b)
{
    return std::tuple_cat(std::forward<A>(a), std::forward<B>(b));
}

// MARK: concat
constexpr auto concat() { return std::tuple<> {}; }
template <typename A>
constexpr auto concat(A&& a) { return std::forward<A>(a); }
template <typename A, typename B, typename... Rest>
constexpr auto concat(A&& a, B&& b, Rest&&... rest)
{
    return concat(std::tuple_cat(std::forward<A>(a), std::forward<B>(b)), std::forward<Rest>(rest)...);
}

// MARK: cons
template <typename T, typename Tuple>
constexpr auto cons(T&& v, Tuple&& t)
{
    return std::tuple_cat(std::make_tuple(std::forward<T>(v)), std::forward<Tuple>(t));
}

// MARK: snoc
template <typename Tuple, typename T>
constexpr auto snoc(Tuple&& t, T&& v)
{
    return std::tuple_cat(std::forward<Tuple>(t), std::make_tuple(std::forward<T>(v)));
}

// MARK: take
template <size_t N, typename Tuple>
constexpr auto take(Tuple&& t)
{
    constexpr size_t total = detail::tuple_size<Tuple>::value;
    constexpr size_t count = N < total ? N : total;
    return detail::take_impl(std::forward<Tuple>(t), std::make_index_sequence<count> {});
}

// MARK: drop
template <size_t N, typename Tuple>
constexpr auto drop(Tuple&& t)
{
    constexpr size_t total = detail::tuple_size<Tuple>::value;
    constexpr size_t count = N < total ? N : total;
    return detail::drop_impl<count>(std::forward<Tuple>(t), std::make_index_sequence<total - count> {});
}

// MARK: insert_at
template <size_t N, typename T, typename Tuple>
constexpr auto insert_at(Tuple&& t, T&& v)
{
    return std::tuple_cat(
        take<N>(t),
        std::make_tuple(std::forward<T>(v)),
        drop<N>(t)
    );
}

// MARK: erase_at
template <size_t N, typename Tuple>
constexpr auto erase_at(Tuple&& t)
{
    return std::tuple_cat(take<N>(t), drop<N + 1>(t));
}

// MARK: map
template <typename F, typename Tuple>
constexpr auto map(F&& f, Tuple&& t)
{
    return detail::map_impl(
        std::forward<F>(f), std::forward<Tuple>(t),
        std::make_index_sequence<detail::tuple_size<Tuple>::value> {}
    );
}

// MARK: filter
template <template <typename> class Pred, typename Tuple>
constexpr auto filter(Tuple&& t)
{
    return detail::filter_impl<Pred>(
        std::forward<Tuple>(t),
        std::make_index_sequence<detail::tuple_size<Tuple>::value> {}
    );
}

// MARK: foldl
template <typename F, typename Init, typename Tuple>
constexpr auto foldl(F&& f, Init&& init, Tuple&& t)
{
    return detail::foldl_impl<0>(std::forward<F>(f), std::forward<Init>(init), std::forward<Tuple>(t));
}

// MARK: foldr
template <typename F, typename Init, typename Tuple>
constexpr auto foldr(F&& f, Init&& init, Tuple&& t)
{
    return detail::foldr_impl<detail::tuple_size<Tuple>::value>(
        std::forward<F>(f), std::forward<Init>(init), std::forward<Tuple>(t)
    );
}

// MARK: zip_with
template <typename F, typename A, typename B>
constexpr auto zip_with(F&& f, A&& a, B&& b)
{
    static_assert(detail::tuple_size<A>::value == detail::tuple_size<B>::value, "zip_with: size mismatch");
    return detail::zip_with_impl(
        std::forward<F>(f), std::forward<A>(a), std::forward<B>(b),
        std::make_index_sequence<detail::tuple_size<A>::value> {}
    );
}

// MARK: zip
template <typename A, typename B>
constexpr auto zip(A&& a, B&& b)
{
    return zip_with(
        [](auto&& x, auto&& y)
        {
            return std::make_pair(std::forward<decltype(x)>(x), std::forward<decltype(y)>(y));
        },
        std::forward<A>(a), std::forward<B>(b));
}

// MARK: elem
template <typename T, typename Tuple>
constexpr bool elem(T&& v, Tuple&& t)
{
    return std::apply([&](auto&&... xs)
    {
        return ((xs == v) || ...);
    }, std::forward<Tuple>(t));
}

// MARK: count
template <typename T, typename Tuple>
constexpr size_t count(T&& v, Tuple&& t)
{
    return std::apply([&](auto&&... xs)
    {
        return (size_t {0} + ... + (xs == v ? size_t {1} : size_t {0}));
    }, std::forward<Tuple>(t));
}

// MARK: find_index_if
template <typename Pred, typename Tuple>
constexpr size_t find_index_if(Pred pred, const Tuple& t)
{
    return detail::find_index_if_impl(pred, t, std::make_index_sequence<detail::tuple_size<Tuple>::value> {});
}

// MARK: all
template <typename Pred, typename Tuple>
constexpr bool all(Pred pred, Tuple&& t)
{
    return std::apply([&](auto&&... xs)
    {
        return (pred(xs) && ...);
    }, std::forward<Tuple>(t));
}

// MARK: any
template <typename Pred, typename Tuple>
constexpr bool any(Pred pred, Tuple&& t)
{
    return std::apply([&](auto&&... xs)
    {
        return (pred(xs) || ...);
    }, std::forward<Tuple>(t));
}

// MARK: none
template <typename Pred, typename Tuple>
constexpr bool none(Pred pred, Tuple&& t)
{
    return !any(pred, std::forward<Tuple>(t));
}

// MARK: replicate
template <size_t N, typename T>
constexpr auto replicate(T&& v)
{
    return detail::replicate_impl(std::forward<T>(v), std::make_index_sequence<N> {});
}

// MARK: join
template <typename Tuple>
constexpr auto join(Tuple&& t)
{
    return std::apply([](auto&&... inner)
    {
        return std::tuple_cat(std::forward<decltype(inner)>(inner)...);
    }, std::forward<Tuple>(t));
}

// MARK: id
struct id final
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
    constexpr auto operator()(F&& f, A&& a, B&& b) const ->
        decltype(std::invoke(std::forward<F>(f), std::forward<B>(b), std::forward<A>(a)))
    {
        return std::invoke(std::forward<F>(f), std::forward<B>(b), std::forward<A>(a));
    }
};

// MARK: compose
template <typename... Fs>
constexpr auto compose(Fs&&... fs)
{
    return detail::compose_fn<std::decay_t<Fs>...>(std::forward<Fs>(fs)...);
}

// MARK: pipe
template <typename... Fs>
constexpr auto pipe(Fs&&... fs)
{
    return detail::pipe_fn<std::decay_t<Fs>...>(std::forward<Fs>(fs)...);
}
}

namespace kawaii::fun::value
{
using ::kawaii_internal::fun::value::npos;
using ::kawaii_internal::fun::value::head;
using ::kawaii_internal::fun::value::last;
using ::kawaii_internal::fun::value::tail;
using ::kawaii_internal::fun::value::init;
using ::kawaii_internal::fun::value::reverse;
using ::kawaii_internal::fun::value::append;
using ::kawaii_internal::fun::value::concat;
using ::kawaii_internal::fun::value::cons;
using ::kawaii_internal::fun::value::snoc;
using ::kawaii_internal::fun::value::take;
using ::kawaii_internal::fun::value::drop;
using ::kawaii_internal::fun::value::insert_at;
using ::kawaii_internal::fun::value::erase_at;
using ::kawaii_internal::fun::value::map;
using ::kawaii_internal::fun::value::filter;
using ::kawaii_internal::fun::value::foldl;
using ::kawaii_internal::fun::value::foldr;
using ::kawaii_internal::fun::value::zip_with;
using ::kawaii_internal::fun::value::zip;
using ::kawaii_internal::fun::value::elem;
using ::kawaii_internal::fun::value::count;
using ::kawaii_internal::fun::value::find_index_if;
using ::kawaii_internal::fun::value::all;
using ::kawaii_internal::fun::value::any;
using ::kawaii_internal::fun::value::none;
using ::kawaii_internal::fun::value::replicate;
using ::kawaii_internal::fun::value::join;
using ::kawaii_internal::fun::value::id;
using ::kawaii_internal::fun::value::constant;
using ::kawaii_internal::fun::value::flip;
using ::kawaii_internal::fun::value::compose;
using ::kawaii_internal::fun::value::pipe;
}
