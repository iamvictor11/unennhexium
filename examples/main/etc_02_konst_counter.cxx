#include "kua.hxx"
#include "unennhexium/etc/unennhexium_etc_konst_counter.hxx"

using namespace unennhexium;

template <int I>
struct C final {};
using C0 = konst::counter<C<0> >;
using C1 = konst::counter<C<1>, 100, -10>;

inline constexpr int counts_0_0[] { C0::next<__COUNTER__>(), C0::next<__COUNTER__>(), C0::next<__COUNTER__>() };
inline constexpr int current_0_0 = C0::curr<__COUNTER__>();
inline constexpr int counts_1_0[] { C1::next<__COUNTER__>(), C1::next<__COUNTER__>(), C1::next<__COUNTER__>() };
inline constexpr int current_1_0 = C1::curr<__COUNTER__>();
inline constexpr int counts_0_1[] { C0::next<__COUNTER__>(), C0::next<__COUNTER__>(), C0::next<__COUNTER__>() };
inline constexpr int current_0_1 = C0::curr<__COUNTER__>();

int main(int argc, char* argv[])
{
    useUTF8();

    for (size_t i = 0; i < std::size(counts_0_0); ++i)
        printf("[C 0 0] next: %d\n", counts_0_0[i]);
    printf("[C 0 0] curr: %d\n", current_0_0);
    for (size_t i = 0; i < std::size(counts_1_0); ++i)
        printf("[C 1 0] next: %d\n", counts_1_0[i]);
    printf("[C 1 0] curr: %d\n", current_1_0);
    for (size_t i = 0; i < std::size(counts_0_1); ++i)
        printf("[C 0 1] next: %d\n", counts_0_1[i]);
    printf("[C 0 1] curr: %d\n", current_0_1);

    printf("runtime:\n");
    int count;
    scanf("%d", &count);
    for (int i = 0; i < count; ++i)
    {
        printf("[loop] next: %d\n", C0::next<__COUNTER__>());
        printf("[loop] curr: %d\n", C0::curr<__COUNTER__>());
    }

    waitEnter();
    waitEnter();
    return 0;
}
