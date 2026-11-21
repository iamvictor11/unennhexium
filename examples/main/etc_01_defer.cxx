#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_defer.hxx"

using namespace kawaii;

int main(int argc, char* argv[])
{
    useUTF8();

    {
    auto a = defer([]{ printf("scope exit. [a]\n"); });
    auto b = defer([]{ printf("scope exit. [b]\n"); });
    auto c = defer([]{ printf("scope exit. [c]\n"); });
    c.dismiss();
    printf("scope enter.\n");
    }

    waitEnter();
    return 0;
}
