// ctc::cfunction does what std::function does.
#include <ctc/cfunction.hpp>

#include <functional>

#include "same.hpp"

#if __cplusplus >= 202002L || (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L)
constexpr std::size_t groups = 4;
#else
constexpr std::size_t groups = 0; // it takes virtual functions
#endif

int main() {
  using ours = ctc::cfunction<int(int)>;
  using theirs = std::function<int(int)>;
  return same::holds<same::function_driver, ours, theirs, groups>("cfunction")
             ? 0
             : 1;
}
