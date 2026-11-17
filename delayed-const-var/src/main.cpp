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
    std::cout << (i < 9) << std::endl;
    std::cout << (i > 9) << std::endl;
    std::cout << (i == 9) << std::endl;
    i = 8;
    std::cout << *i << std::endl;
}