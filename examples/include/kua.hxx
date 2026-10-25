#pragma once
#include <iostream>

static inline void useUTF8()
{
    printf("\x1b%%G");
}
static inline void waitEnter()
{
    std::cin.get();
}
