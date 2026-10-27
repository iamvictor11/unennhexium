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
template <typename T>
struct TypeSpecifier final {};
struct FinalSpecifier final {};

struct Foo final
{
    int flag;
    float number;
    void reset() {}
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
struct registry_partial<Foo> final
{
    static constexpr auto value = refl::combine(
        refl::type<Foo>(Name{ "Foo" }, FinalSpecifier{}),
        refl::field<Foo, &Foo::flag>(TypeSpecifier<int>{}, Name{ "flag" }, Range<int>{ INT_MIN, INT_MAX }),
        refl::field<Foo, &Foo::flag>(Inspectable{}),
        refl::field<Foo, &Foo::number>(TypeSpecifier<float>{}, Name{ "number" }),
        refl::field<Foo, &Foo::number>(Range<float>{ 0.0f, 1.0f }),
        refl::field<Foo, &Foo::number>(Inspectable{}),
        refl::method<Foo, &Foo::reset>(Name{ "reset" })
    );
};
template <>
struct registry_partial<Colour> final
{
    static constexpr auto value = refl::combine(
        refl::type<Colour>(Name{ "Colour" }, TypeSpecifier<uint8_t>{}),
        refl::item<Colour, Colour::White>(Name{ "White" }, Hidden{}),
        refl::item<Colour, Colour::Red>(Name{ "Red" }),
        refl::item<Colour, Colour::Orange>(Name{ "Orange" }),
        refl::item<Colour, Colour::Yellow>(Name{ "Yellow" }),
        refl::item<Colour, Colour::Green>(Name{ "Green" }),
        refl::item<Colour, Colour::Blue>(Name{ "Blue" }),
        refl::item<Colour, Colour::Indigo>(Name{ "Indigo" }),
        refl::item<Colour, Colour::Violet>(Name{ "Violet" }),
        refl::item<Colour, Colour::Black>(Name{ "Black" }, Hidden{})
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
    static_assert(refl::has<Foo, &Foo::flag, Range<int> >(registry));
    static_assert(refl::has<Foo, &Foo::number, Name>(registry));
    static_assert(refl::has<Foo, &Foo::number, Range<float> >(registry));
    static_assert(refl::has<Colour, Colour::Red, Name>(registry));

    printf("struct Foo");
    if (refl::has<Foo, FinalSpecifier>(registry))
        printf(" final");
    printf("\n{\n");
    refl::for_each<Foo, Inspectable, Name>(registry, [&](auto field) {
        if (refl::has<Foo, Range<int> >(registry, field))
        {
            auto range = refl::get<Foo, Range<int> >(registry, field);
            printf(
                "    [[range{ %d, %d }]]\n",
                range.min,
                range.max
            );
        }
        else if (refl::has<Foo, Range<float> >(registry, field))
        {
            auto range = refl::get<Foo, Range<float> >(registry, field);
            printf(
                "    [[range{ %f, %f }]]\n",
                range.min,
                range.max
            );
        }
        if (refl::has<Foo, TypeSpecifier<int> >(registry, field))
            printf("    int ");
        else if (refl::has<Foo, TypeSpecifier<float> >(registry, field))
            printf("    float ");
        printf("%s;\n", refl::get<Foo, Name>(registry, field).text);
    });
    printf("};\n");
    printf("enum Colour");
    if (refl::has<Colour, TypeSpecifier<uint8_t> >(registry))
        printf(" : uint8_t");
    printf("\n{\n");
    refl::for_each<Colour, Name>(registry, [&](auto item) {
        if (!refl::has<Colour, Hidden>(registry, item))
            printf("    %s,\n", refl::get<Colour, Name>(registry, item).text);
    });
    printf("};\n");

    waitEnter();
    return 0;
}
