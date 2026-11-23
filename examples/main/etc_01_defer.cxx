#include "kua.hxx"
#include "unennhexium/etc/unennhexium_etc_defer.hxx"

using namespace unennhexium;

int main(int argc, char* argv[])
{
    useUTF8();

    {
    auto a = defer::push([]{ printf("scope exit. [a]\n"); });
    auto b = defer::push([]{ printf("scope exit. [b]\n"); });
    auto c = defer::push([]{ printf("scope exit. [c]\n"); });
    c.dismiss();
    printf("scope enter.\n");
    }

    waitEnter();
    return 0;
}
