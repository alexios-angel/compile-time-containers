// ctc: the container is full
#include <ctc/vector.hpp>

constexpr auto three = [] {
  ctc::vector<int, 2> v;
  v.push_back(1);
  v.push_back(2);
  v.push_back(3);
  return v;
}();
