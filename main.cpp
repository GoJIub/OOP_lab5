#include <iostream>
#include <memory_resource>

#include "include/MemoryResource.h"
#include "include/Stack.h"
#include "include/Square.h"

template <typename T>
inline void printContainer(const T& s) {
    for (const auto& v : s) std::cout << "  " << v << "\n";
}

template <typename T>
void demoStack(const std::string& title, std::pmr::memory_resource* mem, 
               std::initializer_list<T> initialValues, const T& extraValue)
{
    std::cout << "\n=== " << title << " demonstration ===\n";

    Stack<T> s(mem);

    for (const auto& val : initialValues)
        s.push(val);

    std::cout << "Stack contents (iterator):\n";
    printContainer(s);
    std::cout << "\n";

    std::cout << "pop(): removed top = " << s.top() << "\n";
    s.pop();

    std::cout << "Stack now:\n";
    printContainer(s);
    std::cout << "\n";

    std::cout << "Add one more element\n";
    s.push(extraValue);

    std::cout << "Stack after adding new element:\n";
    printContainer(s);
    std::cout << "\n";
}

int main() {
    std::cout << "=== Creating custom MemoryResource ===\n";
    CustomMemoryResource mem;

    demoStack<int>(
        "Stack<int>",
        &mem,
        {10, 20, 30},
        40
    );

    demoStack<Square<int>>(
        "Stack<Square<int>>",
        &mem,
        {
            Square<int>({0,0}, {1,0}, {1,1}, {0,1}),
            Square<int>({0,0}, {2,0}, {2,2}, {0,2}),
            Square<int>({0,0}, {3,0}, {3,3}, {0,3})
        },
        Square<int>({0,0},{4,0},{4,4},{0,4})
    );

    std::cout << "\n=== Program finished, MemoryResource will clean up remaining memory ===\n";

    return 0;
}
