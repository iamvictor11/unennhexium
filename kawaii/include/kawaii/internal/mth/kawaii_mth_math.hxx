// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cmath>
#include <limits>
#include <cassert>
#include <type_traits>

namespace kawaii_internal::mth
{
struct half_t;

template <typename T> inline constexpr bool is_half_v = std::is_same_v<std::remove_cv_t<T>, half_t>;

template <typename T>
concept arithmetic =
    (std::is_arithmetic_v<std::remove_cv_t<T> > || is_half_v<std::remove_cv_t<T> >) &&
    !std::is_same_v<std::remove_cv_t<T>, bool>;

// MARK: detail
namespace math_detail
{
template <typename T>
using half_to_float_t = std::conditional_t<is_half_v<std::remove_cv_t<T> >, float, T>;

template <arithmetic T>
using promote_t = std::conditional_t<
    is_half_v<std::remove_cv_t<T> >,
    float,
    std::conditional_t<std::is_integral_v<T>, double, T>
>;

template <arithmetic T, typename U>
constexpr T make_num(U v) noexcept
{
    if constexpr (is_half_v<std::remove_cv_t<T> >)
        return T{ static_cast<float>(v) };
    else
        return static_cast<T>(v);
}

template <typename T>
inline constexpr bool is_signed_integral_v = std::is_integral_v<T> && std::is_signed_v<T>;
template <typename T>
inline constexpr bool is_unsigned_integral_v = std::is_integral_v<T> && std::is_unsigned_v<T> && !std::is_same_v<std::remove_cv_t<T>, bool>;
template <typename... Ts>
inline constexpr bool all_integral_v = (std::is_integral_v<Ts> && ...);
template <typename... Ts>
inline constexpr bool has_signed_integral_v = (is_signed_integral_v<Ts> || ...);
template <typename... Ts>
inline constexpr bool has_unsigned_integral_v = (is_unsigned_integral_v<Ts> || ...);
template <typename... Ts>
inline constexpr bool mixed_signedness_v = all_integral_v<Ts...> && has_signed_integral_v<Ts...> && has_unsigned_integral_v<Ts...>;

template <typename... Ts>
struct unify final
{
    static_assert(!mixed_signedness_v<Ts...>, "kawaii::mth: mixed signed/unsigned integral types are not supported");
    static constexpr bool all_half = (is_half_v<std::remove_cv_t<Ts>> && ...);
    using type = std::conditional_t<
        all_half,
        half_t,
        std::common_type_t<half_to_float_t<Ts>...>
    >;
};

template <typename... Ts>
using unify_t = typename unify<Ts...>::type;

template <arithmetic T>
constexpr T trunc_impl(T x) noexcept
{
    if constexpr (is_half_v<std::remove_cv_t<T> >)
        return T{ std::trunc(static_cast<float>(x)) };
    else if constexpr (std::is_integral_v<T>) return x;
    else return std::trunc(x);
}

template <arithmetic T>
constexpr T fmod_impl(T a, T b) noexcept
{
    if constexpr (is_half_v<std::remove_cv_t<T> >)
        return T{ std::fmod(static_cast<float>(a), static_cast<float>(b)) };
    else if constexpr (std::is_integral_v<T>)
    {
        if (b == T{ 0 }) return T{ 0 };
        if constexpr (std::is_signed_v<T>)
            if (b == T{ -1 }) return T{ 0 };
        return static_cast<T>(a % b);
    }
    else return std::fmod(a, b);
}

template <arithmetic T>
constexpr bool isnan_impl(T x) noexcept
{
    if constexpr (is_half_v<std::remove_cv_t<T> >)
        return (x.bits & 0x7C00u) == 0x7C00u && (x.bits & 0x03FFu) != 0;
    else if constexpr (std::is_integral_v<T>) return false;
    else return !(x == x);
}

template <arithmetic T>
constexpr bool isinf_impl(T x) noexcept
{
    if constexpr (is_half_v<std::remove_cv_t<T> >)
        return (x.bits & 0x7FFFu) == 0x7C00u;
    else if constexpr (std::is_integral_v<T>) return false;
    else return x == std::numeric_limits<T>::infinity() || x == -std::numeric_limits<T>::infinity();
}

template <arithmetic T>
constexpr bool isfinite_impl(T x) noexcept
{
    if constexpr (is_half_v<std::remove_cv_t<T> >)
        return (x.bits & 0x7C00u) != 0x7C00u;
    else if constexpr (std::is_integral_v<T>) return true;
    else return !isnan_impl(x) && !isinf_impl(x);
}

template <arithmetic T>
constexpr T roundeven_impl(T x) noexcept
{
    if constexpr (is_half_v<std::remove_cv_t<T> >)
        return T{ roundeven_impl<float>(static_cast<float>(x)) };
    else if constexpr (std::is_integral_v<T>) return x;
    else
    {
        T r = std::floor(x);
        T d = x - r;
        if (d < T{ 0.5 }) return r;
        if (d > T{ 0.5 }) return r + T{ 1 };
        if (std::fmod(r, T{ 2 }) == T{ 0 }) return r;
        return r + T{ 1 };
    }
}

template <arithmetic T>
struct div_result final
{
    T quot;
    T rem;
};
}

// MARK: constant
namespace constant
{
template <arithmetic T> inline constexpr T pi       = static_cast<T>(static_cast<double>(3.141592653589793238462643383279502884L));
template <arithmetic T> inline constexpr T tau      = static_cast<T>(static_cast<double>(6.283185307179586476925286766559005768L));
template <arithmetic T> inline constexpr T e        = static_cast<T>(static_cast<double>(2.718281828459045235360287471352662498L));
template <arithmetic T> inline constexpr T phi      = static_cast<T>(static_cast<double>(1.618033988749894848204586834365638118L));
template <arithmetic T> inline constexpr T sqrt2    = static_cast<T>(static_cast<double>(1.414213562373095048801688724209698079L));
template <arithmetic T> inline constexpr T ln2      = static_cast<T>(static_cast<double>(0.693147180559945309417232121458176568L));
template <arithmetic T> inline constexpr T ln10     = static_cast<T>(static_cast<double>(2.302585092994045684017991454684364208L));
template <arithmetic T> inline constexpr T epsilon  = std::numeric_limits<T>::epsilon();
template <arithmetic T> inline constexpr T infinity = std::numeric_limits<T>::infinity();
template <arithmetic T> inline constexpr T nan      = std::numeric_limits<T>::quiet_NaN();
template <arithmetic T> inline constexpr T max      = std::numeric_limits<T>::max();
template <arithmetic T> inline constexpr T lowest   = std::numeric_limits<T>::lowest();
template <arithmetic T> inline constexpr T min      = lowest<T>;
}
template <arithmetic T> inline constexpr T constant_pi          = constant::pi<T>;
template <arithmetic T> inline constexpr T constant_tau         = constant::tau<T>;
template <arithmetic T> inline constexpr T constant_e           = constant::e<T>;
template <arithmetic T> inline constexpr T constant_phi         = constant::phi<T>;
template <arithmetic T> inline constexpr T constant_sqrt2       = constant::sqrt2<T>;
template <arithmetic T> inline constexpr T constant_ln2         = constant::ln2<T>;
template <arithmetic T> inline constexpr T constant_ln10        = constant::ln10<T>;
template <arithmetic T> inline constexpr T constant_epsilon     = constant::epsilon<T>;
template <arithmetic T> inline constexpr T constant_infinity    = constant::infinity<T>;
template <arithmetic T> inline constexpr T constant_nan         = constant::nan<T>;
template <arithmetic T> inline constexpr T constant_max         = constant::max<T>;
template <arithmetic T> inline constexpr T constant_lowest      = constant::lowest<T>;
template <arithmetic T> inline constexpr T constant_min         = constant::min<T>;

// MARK: eval
template <arithmetic T, arithmetic U>
constexpr auto rem(T a, U b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    return math_detail::fmod_impl<R>(static_cast<R>(a), static_cast<R>(b));
}
template <arithmetic T, arithmetic U>
constexpr auto fmod(T a, U b) noexcept { return rem<T, U>(a, b); }

template <arithmetic T, arithmetic U>
constexpr auto remainder(T a, U b) noexcept
{
    using R = math_detail::unify_t<T, U>;

    if constexpr (std::is_integral_v<R> && std::is_unsigned_v<R>)
    {
        return math_detail::fmod_impl<R>(static_cast<R>(a), static_cast<R>(b));
    }
    else
    {
        R x = static_cast<R>(a);
        R y = static_cast<R>(b);
        R r = math_detail::fmod_impl<R>(x, y);
        if (r == R{ 0 }) return r;

        if constexpr (std::is_integral_v<R>)
            if (y == std::numeric_limits<R>::min())
                return r;

        R ay   = y < R{ 0 } ? -y : y;
        R ar   = r < R{ 0 } ? -r : r;
        R half = ay / R{ 2 };
        if (ar > half)
        {
            r += (r < R{ 0 }) ? ay : -ay;
        }
        else if (ar == ay - ar)
        {
            R q  = math_detail::trunc_impl<R>((x - r) / y);
            R qm = math_detail::fmod_impl<R>(q, R{ 2 });
            if (qm != R{ 0 })
                r += (r < R{ 0 }) ? ay : -ay;
        }
        return r;
    }
}

template <arithmetic T, arithmetic U>
constexpr auto mod(T a, U b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    R r  = math_detail::fmod_impl<R>(static_cast<R>(a), static_cast<R>(b));
    R bb = static_cast<R>(b);
    if (r != R{ 0 } && ((r < R{ 0 }) != (bb < R{ 0 })))
        r += bb;
    return r;
}

template <arithmetic T, arithmetic U>
constexpr auto quot(T a, U b) noexcept
{
    using R = math_detail::unify_t<T, U>;

    if constexpr (std::is_integral_v<R>)
    {
        R ra = static_cast<R>(a);
        R rb = static_cast<R>(b);

        if (rb == R{ 0 })
        {
            assert(false && "quot: divisor must be non-zero");
            return R{ 0 };
        }

        if constexpr (std::is_signed_v<R>)
        {
            if (rb == R{ -1 })
            {
                if (ra == std::numeric_limits<R>::min()) return ra;
                return static_cast<R>(-ra);
            }
        }

        return static_cast<R>(ra / rb);
    }
    else
    {
        return math_detail::trunc_impl<R>(static_cast<R>(a) / static_cast<R>(b));
    }
}

template <arithmetic T, arithmetic U>
constexpr auto divmod(T a, U b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    return math_detail::div_result<R>{ quot(a, b), rem(a, b) };
}

// MARK: abs / sign / fract / trunc
template <arithmetic T>
constexpr T abs(T x) noexcept
{
    if constexpr (std::is_unsigned_v<T>) return x;
    else if constexpr (std::is_integral_v<T>)
    {
        if (x == std::numeric_limits<T>::min()) return x;
        return x < T{ 0 } ? static_cast<T>(-x) : x;
    }
    else
    {
        if (x < T{ 0 }) return -x;
        if (x == T{ 0 }) return T{ 0 };
        return x;
    }
}

template <arithmetic T>
constexpr T sign(T x) noexcept
{
    const int s = (x > T{ 0 }) - (x < T{ 0 });
    if constexpr (is_half_v<std::remove_cv_t<T> >)
        return T{ static_cast<float>(s) };
    else
        return static_cast<T>(s);
}

template <arithmetic T>
constexpr T fract(T x) noexcept
{
    if constexpr (std::is_integral_v<T>) return T{ 0 };
    else if constexpr (is_half_v<std::remove_cv_t<T> >)
        return T{ static_cast<float>(x) - std::floor(static_cast<float>(x)) };
    else return x - std::floor(x);
}

template <arithmetic T>
constexpr T frac(T x) noexcept { return fract(x); }

template <arithmetic T>
constexpr T trunc(T x) noexcept
{
    if constexpr (std::is_integral_v<T>) return x;
    else return math_detail::trunc_impl(x);
}

// MARK: floor / ceil / round
template <arithmetic T>
constexpr T floor(T x) noexcept
{
    if constexpr (std::is_integral_v<T>) return x;
    else if constexpr (is_half_v<std::remove_cv_t<T> >)
        return T{ std::floor(static_cast<float>(x)) };
    else return std::floor(x);
}

template <arithmetic T>
constexpr T ceil(T x) noexcept
{
    if constexpr (std::is_integral_v<T>) return x;
    else if constexpr (is_half_v<std::remove_cv_t<T> >)
        return T{ std::ceil(static_cast<float>(x)) };
    else return std::ceil(x);
}

template <arithmetic T>
constexpr T round(T x) noexcept
{
    if constexpr (std::is_integral_v<T>) return x;
    else if constexpr (is_half_v<std::remove_cv_t<T> >)
        return T{ std::round(static_cast<float>(x)) };
    else return std::round(x);
}

template <arithmetic T>
constexpr T roundeven(T x) noexcept
{
    if constexpr (std::is_integral_v<T>) return x;
    else return math_detail::roundeven_impl(x);
}

// MARK: sqrt / rsqrt
template <arithmetic T>
constexpr T sqrt(T x) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(std::sqrt(static_cast<F>(x)));
}

template <arithmetic T>
constexpr T rsqrt(T x) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(F{ 1 } / std::sqrt(static_cast<F>(x)));
}

template <arithmetic T>
constexpr T inversesqrt(T x) noexcept { return rsqrt(x); }

// MARK: exp / exp2
template <arithmetic T>
constexpr T exp(T x) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(std::exp(static_cast<F>(x)));
}

template <arithmetic T>
constexpr T exp2(T x) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(std::exp2(static_cast<F>(x)));
}

// MARK: log
template <arithmetic T>
constexpr T ln(T x) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(std::log(static_cast<F>(x)));
}

template <arithmetic T>
constexpr T lg(T x) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(std::log10(static_cast<F>(x)));
}

template <arithmetic T>
constexpr T log2(T x) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(std::log2(static_cast<F>(x)));
}

template <arithmetic T>
constexpr T log10(T x) noexcept { return lg(x); }

template <arithmetic T, arithmetic U>
constexpr auto log(T base, U x) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    return math_detail::make_num<R>(
        std::log(static_cast<F>(x)) / std::log(static_cast<F>(base)));
}

// MARK: pow
template <arithmetic T, arithmetic U>
constexpr auto pow(T base, U exp) noexcept
{
    using R = math_detail::unify_t<T, U>;
    if constexpr (std::is_integral_v<T> && std::is_integral_v<U>)
    {
        if (exp >= 0)
        {
            R result = R{ 1 };
            R b      = static_cast<R>(base);
            U e      = exp;
            while (e > 0)
            {
                if (e & U{ 1 }) result *= b;
                e >>= 1;
                if (e) b *= b;
            }
            return result;
        }
    }

    using F = math_detail::promote_t<R>;
    return math_detail::make_num<R>(
        std::pow(static_cast<F>(base), static_cast<F>(exp)));
}

// MARK: min / max
template <arithmetic T, arithmetic U>
constexpr auto min(T a, U b) noexcept
{
    using R = math_detail::unify_t<T, U>;

    if constexpr (!std::is_integral_v<R>)
    {
        if (math_detail::isnan_impl(static_cast<R>(a)) || math_detail::isnan_impl(static_cast<R>(b)))
            return std::numeric_limits<R>::quiet_NaN();
    }

    return a < b ? static_cast<R>(a) : static_cast<R>(b);
}

template <arithmetic T, arithmetic U>
constexpr auto max(T a, U b) noexcept
{
    using R = math_detail::unify_t<T, U>;

    if constexpr (!std::is_integral_v<R>)
    {
        if (math_detail::isnan_impl(static_cast<R>(a)) || math_detail::isnan_impl(static_cast<R>(b)))
            return std::numeric_limits<R>::quiet_NaN();
    }

    return a > b ? static_cast<R>(a) : static_cast<R>(b);
}

// MARK: range / interp
template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto clamp(T x, U lo, V hi) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    assert(static_cast<R>(lo) <= static_cast<R>(hi) && "clamp: lo must be <= hi");
    return x < static_cast<R>(lo)
        ? static_cast<R>(lo)
        : static_cast<R>(hi) < x
            ? static_cast<R>(hi)
            : static_cast<R>(x);
}

template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto lerp(T a, U b, V t) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    return static_cast<R>(a) + (static_cast<R>(b) - static_cast<R>(a)) * static_cast<R>(t);
}

template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto inv_lerp(T a, U b, V x) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    using F = math_detail::promote_t<R>;
    assert(static_cast<R>(a) != static_cast<R>(b) && "inv_lerp: a must != b");
    return math_detail::make_num<R>(
        (static_cast<F>(x) - static_cast<F>(a)) / (static_cast<F>(b) - static_cast<F>(a)));
}

template <arithmetic T>
constexpr T saturate(T x) noexcept
{
    return clamp(x, T{ 0 }, T{ 1 });
}

template <arithmetic T, arithmetic U>
constexpr auto wrap(T a, U b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    assert(b > U{ 0 } && "wrap: divisor must be positive");
    R r = mod(a, b);
    return r < R{ 0 } ? r + static_cast<R>(b) : r;
}

// MARK: step / smoothstep
template <arithmetic T, arithmetic U>
constexpr auto step(T edge, U x) noexcept
{
    using R = math_detail::unify_t<T, U>;
    return static_cast<R>(x) < static_cast<R>(edge) ? R{ 0 } : R{ 1 };
}

template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto smoothstep(T e0, U e1, V x) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    using F = math_detail::promote_t<R>;

    F f0 = static_cast<F>(e0);
    F f1 = static_cast<F>(e1);
    F fx = static_cast<F>(x);

    if (f0 == f1)
    {
        assert(false && "smoothstep: e0 must != e1");
        return math_detail::make_num<R>(fx < f0 ? F{ 0 } : F{ 1 });
    }

    F t = (fx - f0) / (f1 - f0);
    t = t < F{ 0 } ? F{ 0 } : (t > F{ 1 } ? F{ 1 } : t);
    return math_detail::make_num<R>(t * t * (F{ 3 } - F{ 2 } * t));
}

// MARK: fma
template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto fma(T a, U b, V c) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    using F = math_detail::promote_t<R>;
    return math_detail::make_num<R>(
        std::fma(static_cast<F>(a), static_cast<F>(b), static_cast<F>(c)));
}

// MARK: approx_equal / is
template <arithmetic T, arithmetic U>
constexpr bool approx_equal(T a, U b) noexcept
{
    using R = math_detail::unify_t<T, U>;

    if constexpr (std::is_integral_v<R>)
        return a == b;
    else
    {
        R x = static_cast<R>(a), y = static_cast<R>(b);
        if (x == y) return true;
        if (math_detail::isnan_impl(x) || math_detail::isnan_impl(y)) return false;
        if (math_detail::isinf_impl(x) || math_detail::isinf_impl(y)) return false;
        R diff  = x > y ? x - y : y - x;
        R ax    = x < R{ 0 } ? -x : x;
        R ay    = y < R{ 0 } ? -y : y;
        R scale = ax > ay ? ax : ay;
        return diff <= constant::epsilon<R> * (scale < R{ 1 } ? R{ 1 } : scale);
    }
}

template <arithmetic T, arithmetic U, arithmetic E>
constexpr bool approx_equal(T a, U b, E eps) noexcept
{
    using R = math_detail::unify_t<T, U, E>;

    if constexpr (std::is_integral_v<R>)
        return a == b;
    else
    {
        R x = static_cast<R>(a), y = static_cast<R>(b);
        if (x == y) return true;
        if (math_detail::isnan_impl(x) || math_detail::isnan_impl(y)) return false;
        if (math_detail::isinf_impl(x) || math_detail::isinf_impl(y)) return false;
        R diff = x > y ? x - y : y - x;
        return diff <= static_cast<R>(eps);
    }
}

// MARK: is
template <arithmetic T>
constexpr bool isnan(T x) noexcept { return math_detail::isnan_impl(x); }

template <arithmetic T>
constexpr bool isinf(T x) noexcept { return math_detail::isinf_impl(x); }

template <arithmetic T>
constexpr bool isfinite(T x) noexcept { return math_detail::isfinite_impl(x); }

// MARK: trigonometric
template <arithmetic T> constexpr T sin(T x) noexcept  { using F = math_detail::promote_t<T>; return math_detail::make_num<T>(std::sin(static_cast<F>(x))); }
template <arithmetic T> constexpr T cos(T x) noexcept  { using F = math_detail::promote_t<T>; return math_detail::make_num<T>(std::cos(static_cast<F>(x))); }
template <arithmetic T> constexpr T tan(T x) noexcept  { using F = math_detail::promote_t<T>; return math_detail::make_num<T>(std::tan(static_cast<F>(x))); }
template <arithmetic T> constexpr T asin(T x) noexcept { using F = math_detail::promote_t<T>; return math_detail::make_num<T>(std::asin(static_cast<F>(x))); }
template <arithmetic T> constexpr T acos(T x) noexcept { using F = math_detail::promote_t<T>; return math_detail::make_num<T>(std::acos(static_cast<F>(x))); }
template <arithmetic T> constexpr T atan(T x) noexcept { using F = math_detail::promote_t<T>; return math_detail::make_num<T>(std::atan(static_cast<F>(x))); }

template <arithmetic T, arithmetic U>
constexpr auto atan2(T y, U x) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    return math_detail::make_num<R>(std::atan2(static_cast<F>(y), static_cast<F>(x)));
}

// MARK: angle
template <arithmetic T>
constexpr T deg(T val) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(static_cast<F>(val) * constant::pi<F> / F{ 180 });
}

template <arithmetic T>
constexpr T grad(T val) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(static_cast<F>(val) * constant::pi<F> / F{ 200 });
}

template <arithmetic T>
constexpr T turn(T val) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(static_cast<F>(val) * F{ 2 } * constant::pi<F>);
}

template <arithmetic T>
constexpr T todeg(T rad) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(static_cast<F>(rad) * F{ 180 } / constant::pi<F>);
}

template <arithmetic T>
constexpr T tograd(T rad) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(static_cast<F>(rad) * F{ 200 } / constant::pi<F>);
}

template <arithmetic T>
constexpr T toturn(T rad) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(static_cast<F>(rad) / (F{ 2 } * constant::pi<F>));
}

template <arithmetic T>
constexpr T normalize_angle(T rad) noexcept
{
    using F = math_detail::promote_t<T>;
    F r0 = static_cast<F>(rad);

    if constexpr (std::is_integral_v<T>) return static_cast<T>(r0);
    else
    {
        F two_pi = F{ 2 } * constant::pi<F>;
        F r = math_detail::fmod_impl<F>(r0, two_pi);
        if (r < F{ 0 }) r += two_pi;
        return math_detail::make_num<T>(r);
    }
}

template <arithmetic T>
constexpr T normalize_angle_signed(T rad) noexcept
{
    using F = math_detail::promote_t<T>;
    F r0 = static_cast<F>(rad);

    if constexpr (std::is_integral_v<T>) return static_cast<T>(r0);
    else
    {
        F two_pi = F{ 2 } * constant::pi<F>;
        F pi = constant::pi<F>;
        F r = math_detail::fmod_impl<F>(r0 + pi, two_pi);
        if (r < F{ 0 }) r += two_pi;
        return math_detail::make_num<T>(r - pi);
    }
}
}

namespace kawaii::mth
{
using ::kawaii_internal::mth::arithmetic;
namespace constant = ::kawaii_internal::mth::constant;
using ::kawaii_internal::mth::constant_pi;
using ::kawaii_internal::mth::constant_tau;
using ::kawaii_internal::mth::constant_e;
using ::kawaii_internal::mth::constant_phi;
using ::kawaii_internal::mth::constant_sqrt2;
using ::kawaii_internal::mth::constant_ln2;
using ::kawaii_internal::mth::constant_ln10;
using ::kawaii_internal::mth::constant_epsilon;
using ::kawaii_internal::mth::constant_infinity;
using ::kawaii_internal::mth::constant_nan;
using ::kawaii_internal::mth::constant_max;
using ::kawaii_internal::mth::constant_lowest;
using ::kawaii_internal::mth::constant_min;
using ::kawaii_internal::mth::rem;
using ::kawaii_internal::mth::fmod;
using ::kawaii_internal::mth::remainder;
using ::kawaii_internal::mth::mod;
using ::kawaii_internal::mth::quot;
using ::kawaii_internal::mth::divmod;
using ::kawaii_internal::mth::abs;
using ::kawaii_internal::mth::sign;
using ::kawaii_internal::mth::fract;
using ::kawaii_internal::mth::frac;
using ::kawaii_internal::mth::trunc;
using ::kawaii_internal::mth::floor;
using ::kawaii_internal::mth::ceil;
using ::kawaii_internal::mth::round;
using ::kawaii_internal::mth::roundeven;
using ::kawaii_internal::mth::sqrt;
using ::kawaii_internal::mth::rsqrt;
using ::kawaii_internal::mth::inversesqrt;
using ::kawaii_internal::mth::exp;
using ::kawaii_internal::mth::exp2;
using ::kawaii_internal::mth::ln;
using ::kawaii_internal::mth::lg;
using ::kawaii_internal::mth::log;
using ::kawaii_internal::mth::log2;
using ::kawaii_internal::mth::log10;
using ::kawaii_internal::mth::pow;
using ::kawaii_internal::mth::min;
using ::kawaii_internal::mth::max;
using ::kawaii_internal::mth::clamp;
using ::kawaii_internal::mth::lerp;
using ::kawaii_internal::mth::inv_lerp;
using ::kawaii_internal::mth::saturate;
using ::kawaii_internal::mth::wrap;
using ::kawaii_internal::mth::step;
using ::kawaii_internal::mth::smoothstep;
using ::kawaii_internal::mth::fma;
using ::kawaii_internal::mth::approx_equal;
using ::kawaii_internal::mth::isnan;
using ::kawaii_internal::mth::isinf;
using ::kawaii_internal::mth::isfinite;
using ::kawaii_internal::mth::sin;
using ::kawaii_internal::mth::cos;
using ::kawaii_internal::mth::tan;
using ::kawaii_internal::mth::asin;
using ::kawaii_internal::mth::acos;
using ::kawaii_internal::mth::atan;
using ::kawaii_internal::mth::atan2;
using ::kawaii_internal::mth::deg;
using ::kawaii_internal::mth::grad;
using ::kawaii_internal::mth::turn;
using ::kawaii_internal::mth::todeg;
using ::kawaii_internal::mth::tograd;
using ::kawaii_internal::mth::toturn;
using ::kawaii_internal::mth::normalize_angle;
using ::kawaii_internal::mth::normalize_angle_signed;
}
