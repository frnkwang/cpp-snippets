#include "DelayedConst.h"

#include <iostream>

int main()
{
    DelayedConst<int> i;
    i = 5;
    std::cout << *i << std::endl;
    i = 7;
    std::cout << *i << std::endl;
    i.Lock();
    i.Lock();
    i = 8;
    std::cout << *i << std::endl;
}