// failure was caused by cast of object of dynamic type
// Only MSVC refuses this, and it is wrong. When a newer one takes it, then
// CHECK in nested.cpp is right for all, and the README has a limit less.
#include <ctc/vector.hpp>

constexpr bool grows() {
  ctc::vector<ctc::vector<int, 4>, 3> rows;
  rows.emplace_back();
  rows.emplace_back();
  rows[1].push_back(1);
  return true;
}
static_assert(grows());
