#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_defer.hxx"

namespace etc = kawaii::etc;

int main(int argc, char* argv[])
{
    useUTF8();

    {
    auto a = etc::defer([]{ printf("scope exit. [a]\n"); });
    auto b = etc::defer([]{ printf("scope exit. [b]\n"); });
    auto c = etc::defer([]{ printf("scope exit. [c]\n"); });
    c.dismiss();
    printf("scope enter.\n");
    }

    waitEnter();
    return 0;
}
