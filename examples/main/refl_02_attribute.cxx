#include "kua.hxx"
#include "kawaii/refl/kawaii_refl_attribute.hxx"
#include <cstdint>
#include <climits>
#include <string_view>

namespace refl = kawaii::refl;

namespace
{
struct Name final { const char* text; };
struct Inspectable final {};
struct Hidden final {};
template <typename T>
requires (std::is_arithmetic_v<T>)
struct Range final { T min; T max; };

struct Foo final
{
    int flag;
    float number;
};
enum class Colour : uint8_t
{
    White = 0,
    Red, Orange, Yellow, Green, Blue, Indigo, Violet,
    Black
};
template <typename T>
struct registry_partial;
template <>
struct registry_partial<Foo>
{
    static constexpr auto value = refl::combine(
        refl::type<Foo>(Name{ "Foo" }),
        refl::field<Foo, &Foo::flag>(Name{ "flag" }, Hidden{}, Range<int>{ INT_MIN, INT_MAX }),
        refl::field<Foo, &Foo::flag>(Inspectable{}),
        refl::field<Foo, &Foo::number>(Name{ "number" }),
        refl::field<Foo, &Foo::number>(Range<float>{ 0.0f, 1.0f }),
        refl::field<Foo, &Foo::number>(Inspectable{})
    );
};
template <>
struct registry_partial<Colour>
{
    static constexpr auto value = refl::combine(
        refl::type<Colour>(Name{ "Colour" }),
        refl::item<Colour, Colour::White>(Name{ "White" }),
        refl::item<Colour, Colour::Red>(Name{ "Red" }),
        refl::item<Colour, Colour::Orange>(Name{ "Orange" }),
        refl::item<Colour, Colour::Yellow>(Name{ "Yellow" }),
        refl::item<Colour, Colour::Green>(Name{ "Green" }),
        refl::item<Colour, Colour::Blue>(Name{ "Blue" }),
        refl::item<Colour, Colour::Indigo>(Name{ "Indigo" }),
        refl::item<Colour, Colour::Violet>(Name{ "Violet" }),
        refl::item<Colour, Colour::Black>(Name{ "Black" })
    );
};
inline constexpr auto registry = refl::combine(
    registry_partial<Foo>::value,
    registry_partial<Colour>::value
);
}

int main()
{
    useUTF8();

    static_assert(refl::has<Foo, Name>(registry));
    static_assert(refl::has<Foo, &Foo::flag, Hidden>(registry));
    static_assert(refl::has<Foo, &Foo::flag, Range<int> >(registry));
    static_assert(refl::has<Foo, &Foo::number, Name>(registry));
    static_assert(refl::has<Foo, &Foo::number, Range<float> >(registry));
    static_assert(refl::has<Colour, Colour::Red, Name>(registry));

    
    auto Foo_number_field = &Foo::number;
        printf(
            "Foo::number[[Range]]: { %f, %f }\n",
            refl::get<Foo, Range<float> >(registry, Foo_number_field).min,
            refl::get<Foo, Range<float> >(registry, Foo_number_field).max
        );
    int d;
    printf("input int: ");
    scanf("%d", &d);
    Colour c = static_cast<Colour>(d);
    if (refl::has<Colour, Name>(registry, c))
        printf("is Colour::%s\n", refl::get<Colour, Name>(registry, c).text);
    else
        printf("undefined Colour\n");

    waitEnter();
    waitEnter();
    return 0;
}
