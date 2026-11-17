#include "DelayedConst.h"

#include <iostream>

struct A
{
    int x;
    char y;
};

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

    DelayedConst<A> a(1, 'b');
    a.Lock();
    std::cout << a->x << " " << a->y << std::endl;
}