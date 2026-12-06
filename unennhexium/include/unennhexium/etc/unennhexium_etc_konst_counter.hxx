// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_KONST_COUNTER_HXX
#define UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_KONST_COUNTER_HXX
#include <type_traits>

#if defined(__GNUC__) && !defined(__clang__)
#   define UNENNHEXIUM_FRIEND_RETURN_TYPE auto
#else
#	define UNENNHEXIUM_FRIEND_RETURN_TYPE bool
#endif

#if !defined(UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_BEGIN) && !defined(UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_END)
#	if defined(__INTEL_COMPILER)
#		define UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_BEGIN _Pragma("warning push"); _Pragma("warning disable 1624");
#		define UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_END   _Pragma("warning pop");
#	elif defined(__clang__)
#		define UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_BEGIN _Pragma("GCC diagnostic push"); _Pragma("GCC diagnostic ignored \"-Wundefined-internal\"");
#		define UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_END   _Pragma("GCC diagnostic pop");
#	elif defined(__GNUC__)
#		define UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_BEGIN _Pragma("GCC diagnostic push"); _Pragma("GCC diagnostic ignored \"-Wnon-template-friend\""); _Pragma("GCC diagnostic ignored \"-Wunused-function\"");
#		define UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_END   _Pragma("GCC diagnostic pop");
#	else
#		define UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_BEGIN
#		define UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_END
#	endif
#endif

namespace unennhexium_internal_konst
{
template <typename Context = void, int Start = 0, int Step = 1>
class counter_T final
{
public:
    template <int Unique>
    static constexpr int next() noexcept
    {
        return next_impl<Unique>(0) * Step + Start;
    }
    template <int Unique>
    static constexpr int curr() noexcept
    {
        return curr_impl<Unique>(0) * Step + Start;
    }

private:
    template <int I>
    struct probe_t final
    {
        UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_BEGIN
        friend constexpr UNENNHEXIUM_FRIEND_RETURN_TYPE marked(probe_t<I>) noexcept;
        UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_END
    };
    template <int I>
    struct mark_t final
    {
        static constexpr int value = I;
        friend constexpr UNENNHEXIUM_FRIEND_RETURN_TYPE marked(probe_t<I>) noexcept { return true; }
    };
    template <int Unique, int I = 0, int P = 0, bool = marked(probe_t<I + (1 << P) - 1>{})>
    static constexpr int next_impl(int) noexcept
    {
        static_assert(P < 30, "unennhexium::konst::counter overflow (>= 2^30)");
        return next_impl<Unique, I, P + 1>(0);
    }
    template <int Unique, int I = 0, int P = 0>
    static constexpr int next_impl(float) noexcept
    {
        if constexpr (P == 0) return mark_t<I>::value;
        else return next_impl<Unique, I + (1 << (P - 1)), 0>(0);
    }
    template <int Unique, int I = 0, int P = 0, bool = marked(probe_t<I + (1 << P) - 1>{})>
    static constexpr int curr_impl(int) noexcept
    {
        static_assert(P < 30, "unennhexium::konst::counter overflow (>= 2^30)");
        return curr_impl<Unique, I, P + 1>(0);
    }
    template <int Unique, int I = 0, int P = 0>
    static constexpr int curr_impl(float) noexcept
    {
        static_assert(I != 0 || P != 0, "you must call konst::counter::next() before counter::curr()!");
        if constexpr (P == 0) return I - 1;
        else return curr_impl<Unique, I + (1 << (P - 1)), 0>(0);
    }
};
}

namespace unennhexium::konst
{
template <typename Context = void, int Start = 0, int Step = 1>
using counter = ::unennhexium_internal_konst::counter_T<Context, Start, Step>;
}

#undef UNENNHEXIUM_FRIEND_RETURN_TYPE
#undef UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_BEGIN
#undef UNENNHEXIUM_FRIEND_INJECTION_PRAGMA_END

#endif
