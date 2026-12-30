#include "part.hpp"

#include <cstdio>

int main() {
  if (size_of_everything<17>() != size_of_everything<20>()) {
    std::puts("the containers aren't as large in C++17 as in C++20");
    return 1;
  }
  everything all;
  add<17>(all, 100);
  add<20>(all, 20);
  add<17>(all, 3);
  // Ten containers have all three numbers, two only one of them, and the string
  // has 6 letters.
  const int right = 10 * 123 + 100 + 3 + 6;
  if (sum<17>(all) != right || sum<20>(all) != right) {
    std::printf("%d and %d instead of %d\n", sum<17>(all), sum<20>(all), right);
    return 1;
  }
  return 0;
}
