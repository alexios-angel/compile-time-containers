// ctc::span does what std::span does.
#include <ctc/span.hpp>

#if __cplusplus >= 202002L || (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L)
#include <span>

#include "same.hpp"

int main() {
  return same::holds<same::span_driver, ctc::span<int>, std::span<int>>("span")
             ? 0
             : 1;
}
#else
int main() { return 0; } // C++17 has none
#endif
