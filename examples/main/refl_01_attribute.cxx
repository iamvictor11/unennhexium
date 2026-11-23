#include "kua.hxx"
#include "unennhexium/refl/unennhexium_refl_attribute.hxx"
#include <cstdint>
#include <climits>
#include <string_view>

namespace refl = unennhexium::refl;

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
struct Scoped final {};

struct Foo final
{
    int flag;
    float number;
};
union Bar
{
    int i;
    float f;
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
        refl::field<Foo, &Foo::number>(Inspectable{})
    );
};
template <>
struct registry_partial<Bar> final
{
    static constexpr auto value = refl::combine(
        refl::type<Bar>(Name{ "Bar" }),
        refl::field<Bar, &Bar::i>(TypeSpecifier<int>{}, Name{ "i" }, Range<int>{ INT_MIN, INT_MAX }),
        refl::field<Bar, &Bar::i>(Inspectable{}),
        refl::field<Bar, &Bar::f>(TypeSpecifier<float>{}, Name{ "f" }),
        refl::field<Bar, &Bar::f>(Range<float>{ 0.0f, 1.0f }),
        refl::field<Bar, &Bar::f>(Inspectable{})
    );
};
template <>
struct registry_partial<Colour> final
{
    static constexpr auto value = refl::combine(
        refl::type<Colour>(Name{ "Colour" }, Scoped{}, TypeSpecifier<uint8_t>{}),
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
    registry_partial<Bar>::value,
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
    for (auto field : refl::query<Foo, Inspectable, Name>(registry))
    {
        if (field.has<Range<int> >())
        {
            auto range = field.get<Range<int> >();
            printf(
                "    [[range{ %d, %d }]]\n",
                range.min,
                range.max
            );
        }
        else if (field.has<Range<float> >())
        {
            auto range = field.get<Range<float> >();
            printf(
                "    [[range{ %f, %f }]]\n",
                range.min,
                range.max
            );
        }
        if (field.has<TypeSpecifier<int> >())
            printf("    int ");
        else if (field.has<TypeSpecifier<float> >())
            printf("    float ");
        printf("%s;\n", field.get<Name>().text);
    }
    printf("};\n");
    printf("union Bar");
    printf("\n{\n");
    for (auto field : refl::query<Bar, Inspectable, Name>(registry))
    {
        if (field.has<Range<int> >())
        {
            auto range = field.get<Range<int> >();
            printf(
                "    [[range{ %d, %d }]]\n",
                range.min,
                range.max
            );
        }
        else if (field.has<Range<float> >())
        {
            auto range = field.get<Range<float> >();
            printf(
                "    [[range{ %f, %f }]]\n",
                range.min,
                range.max
            );
        }
        if (field.has<TypeSpecifier<int> >())
            printf("    int ");
        else if (field.has<TypeSpecifier<float> >())
            printf("    float ");
        printf("%s;\n", field.get<Name>().text);
    }
    printf("};\n");
    printf("enum Colour");
    if (refl::has<Colour, TypeSpecifier<uint8_t> >(registry))
        printf(" : uint8_t");
    printf("\n{\n");
    refl::apply<Colour, Name>(registry, [](auto item) {
        if (!refl::has<Colour, Hidden>(registry, item))
            printf("    %s = %d,\n", refl::get<Colour, Name>(registry, item).text, static_cast<int>(item));
    });
    printf("};\n");

    waitEnter();
    return 0;
}
