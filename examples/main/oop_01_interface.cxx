#include "kua.hxx"
#include "unennhexium/oop/unennhexium_oop_interface.hxx"
#include <format>

namespace oop = unennhexium::oop;

struct Attribute_Range final
{
    int upper = 0, lower = 0;
};
struct Behavior_ToString final
{
    template <typename T>
    static const char* invoker(const T& self) { return self.toString(); }
};
struct Behavior_ToString2 final
{
    template <typename T>
    static const char* invoker(const T& self, int i)
    {
        
        if constexpr (requires () { self.toString(i); })
            return self.toString(i);
        else
        {
            return "no implementation";
        }
    }
};
struct Behavior_Inc final
{
    template <typename T>
    static void invoker(T& self, int i) { self.inc(i); }
};
using IFoo = oop::interface<Behavior_ToString, Behavior_ToString2, Behavior_Inc>;

struct Bar final
{
public:
    int value;
public:
    const char* toString() const { return std::format("bar: value={}", value).c_str(); }
    void inc(int i) { value += i; }
};
struct Quz final
{
public:
    int value;
public:
    const char* toString() const { return std::format("quz: value={}", value).c_str(); }
    const char* toString(int i) const { return std::format("quz: value={}", value + i).c_str(); }
    void inc(int i) { value += i; }
};

int main(int argc, char* argv[])
{
    useUTF8();

    Bar bar {};
    Quz quz {};
    IFoo ibar { bar }, iquz { quz };

    ibar.invoke<Behavior_Inc>(1);
    printf("%s\n", ibar.invoke<Behavior_ToString>());
    printf("%s\n", ibar.invoke<Behavior_ToString2>(11));
    iquz.invoke<Behavior_Inc>(2);
    printf("%s\n", iquz.invoke<Behavior_ToString2>(11));

    printf("ibar is bar: %d\n", ibar.is<Bar>());
    printf("ibar is quz: %d\n", ibar.is<Quz>());

    printf("iquz self<bar>: %p\n", iquz.self<Bar>());
    printf("iquz self<quz>: %p\n", iquz.self<Quz>());

    waitEnter();
    return 0;
}
