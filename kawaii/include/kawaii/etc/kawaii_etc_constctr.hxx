#pragma once
#include <type_traits>

namespace kawaii_internal::etc
{
namespace
{
template <typename Context = void, int Start = 0, int Step = 1>
class constctr_t final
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
    struct probe final
    {
        friend constexpr bool marked(probe<I>) noexcept;
    };
    template <int I>
    struct mark final
    {
        static constexpr int value = I;
        friend constexpr bool marked(probe<I>) noexcept { return true; }
    };
    template <int Unique, int I = 0, bool = marked(probe<I>{})>
    static constexpr int next_impl(int) noexcept
    {
        return next_impl<Unique, I + 1>(0);
    }
    template <int Unique, int I = 0>
    static constexpr int next_impl(float) noexcept
    {
        return mark<I>::value;
    }
    template <int Unique, int I = 0, bool = marked(probe<I>{})>
    static constexpr int curr_impl(int) noexcept
    {
        return curr_impl<Unique, I + 1>(0);
    }
    template <int Unique, int I = 0>
    static constexpr int curr_impl(float) noexcept
    {
        static_assert(I > 0, "you must call next() before curr()!");
        return I - 1;
    }
};
}
}

namespace kawaii::etc
{
template <typename Context = void, int Start = 0, int Step = 1>
using constctr = ::kawaii_internal::etc::constctr_t<Context, Start, Step>;
}
