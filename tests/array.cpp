#include <ctc/array.hpp>

#include "check.hpp"
#include "elements.hpp"

#include <type_traits>
#if CTC_STANDARD > 201703L
#include <compare>
#include <ranges>
#endif

using A = ctc::array<int, 3>;

template <class Change> constexpr A after(Change change) {
  A a{1, 2, 3};
  change(a);
  return a;
}
#define AFTER(...) after([](A &a) { __VA_ARGS__; })

CHECK(A{}.size() == 3 && A{} == A{0, 0, 0} && A{1} == A{1, 0, 0} &&
      !A{}.empty() && A{}.max_size() == 3);
CHECK(AFTER(a.fill(7)) == A{7, 7, 7} && AFTER(a[1] = 9) == A{1, 9, 3} &&
      AFTER(a.at(1) = 9) == A{1, 9, 3} &&
      AFTER(a.front() = a.back()) == A{3, 2, 3});
CHECK(AFTER(A b{4, 5, 6}; swap(a, b)) == A{4, 5, 6} &&
      AFTER(A b{4, 5, 6}; a.swap(b)) == A{4, 5, 6});
CHECK(A{1, 2, 3} < A{1, 2, 4} && A{1, 2, 3} != A{} &&
      *A{1, 2, 3}.rbegin() == 3 && A{1, 2, 3}.data()[1] == 2);
CHECK(ctc::get<1>(A{1, 2, 3}) == 2 && ctc::to_array({1, 2, 3}) == A{1, 2, 3} &&
      ctc::to_array("ab").size() == 3);
CHECK(ctc::array<int, 0>{}.empty() &&
      ctc::array<int, 0>{}.begin() == ctc::array<int, 0>{}.end() &&
      ctc::array<int, 0>{} == ctc::array<int, 0>{});

constexpr int sum() {
  int all = 0;
  for (const int one : A{1, 2, 3}) {
    all += one;
  }
  return all;
}
CHECK(sum() == 6);

static_assert(std::is_same_v<decltype(ctc::array{1, 2, 3}), A> &&
              std::is_aggregate_v<A> && std::is_trivially_copyable_v<A>);
#if CTC_STANDARD > 201703L
static_assert(std::ranges::contiguous_range<A> &&
              same_argument<AFTER(a[2] = 0), A{1, 2}> &&
              std::three_way_comparable<A>);
CHECK((A{1, 2, 3} <=> A{1, 2, 4}) < 0);
#endif

bool elements_that_only_move() {
  ctc::array<only_moves, 2> a{only_moves(1), only_moves(2)};
  const ctc::array<only_moves, 2> b =
      static_cast<ctc::array<only_moves, 2> &&>(a);
  return b[0].value() == 1 && b[1].value() == 2 && a[0].value() == -1;
}
CHECK_RUNNING(elements_that_only_move());

int main() { return check::all(); }
