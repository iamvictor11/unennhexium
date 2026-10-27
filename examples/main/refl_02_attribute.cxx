#include "kua.hxx"
#include "kawaii/refl/kawaii_refl_attribute.hxx"

namespace refl = kawaii::refl;

template <typename T>
requires (std::is_arithmetic_v<T>)
struct Range final { T min; T max; };
struct Hidden final {};
struct Label final { const char* text; };

int main(int argc, char* argv[])
{
    useUTF8();

    waitEnter();
    return 0;
}
