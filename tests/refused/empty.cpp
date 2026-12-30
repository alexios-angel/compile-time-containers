// ctc: the container is empty
#include <ctc/deque.hpp>

constexpr bool nothing = [] {
  ctc::deque<int, 4> d;
  d.pop_front();
  return d.empty();
}();
