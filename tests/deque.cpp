#include <ctc/deque.hpp>

#include "check.hpp"
#include "elements.hpp"

#include <iterator>
#include <type_traits>
#if __cplusplus >= 202002L
#include <compare>
#include <ranges>
#endif

using D = ctc::deque<int, 6>;

template <class Change> constexpr D after(D d, Change change) {
  change(d);
  return d;
}
#define AFTER(...) after(D{1, 2, 3}, [](D &d) { __VA_ARGS__; })

CHECK(D{}.empty() && D{}.capacity() == 6 && D(2, 7) == D{7, 7} &&
      D(2) == D{0, 0});
CHECK(AFTER(d.push_front(0)) == D{0, 1, 2, 3});
CHECK(AFTER(d.emplace_front(0) = 5) == D{5, 1, 2, 3});
CHECK(AFTER(d.push_back(4); d.pop_front()) == D{2, 3, 4});
CHECK(AFTER(d.pop_back(); d.pop_front(); d.pop_front()) == D{});
CHECK(AFTER(d.insert(d.begin() + 1, 9)) == D{1, 9, 2, 3});
CHECK(AFTER(d.insert(d.begin(), 3, 9)) == D{9, 9, 9, 1, 2, 3});
CHECK(AFTER(d.insert(d.begin() + 2, {8, 9})) == D{1, 2, 8, 9, 3});
CHECK(AFTER(d.erase(d.begin() + 1)) == D{1, 3} &&
      AFTER(d.erase(d.begin(), d.begin() + 2)) == D{3});
CHECK(AFTER(d.resize(5, 9); d.resize(4)) == D{1, 2, 3, 9});
CHECK(AFTER(d.prepend_range(D{4, 5})) == D{4, 5, 1, 2, 3} &&
      AFTER(d.append_range(D{4, 5})) == D{1, 2, 3, 4, 5});
CHECK(AFTER(erase(d, 2)) == D{1, 3} &&
      AFTER(erase_if(d, [](int x) { return x > 1; })) == D{1});
CHECK(AFTER(d.insert(d.begin(), d.back()); d.push_front(d[3])) ==
      D{3, 3, 1, 2, 3});
CHECK(D{1, 2} < D{1, 3} && D{1, 2} == ctc::deque<int, 2>{1, 2} &&
      D{1, 2}.front() == 1 && D{1, 2}.back() == 2 && *D{1, 2}.rbegin() == 2);
CHECK(ctc::deque<int, 2>(D{1, 2}).full() &&
      D{1, 2}.with_capacity<3>().capacity() == 3);

/// Whether a deque with room for five has the three numbers up to the last one.
constexpr bool has_three(const ctc::deque<int, 5> &d, int last) {
  int expected = last - 2;
  for (const int one : d) {
    if (one != expected++) {
      return false;
    }
  }
  return d.size() == 3 && d.front() == last - 2 && d[1] == last - 1 &&
         d.back() == last && d.end() - d.begin() == 3 &&
         *(d.end() - 1) == last && d.begin()[2] == last;
}
/// The elements go round and round in the ring, and it is right at every place
/// where it can begin.
constexpr bool goes_round() {
  ctc::deque<int, 5> d{0, 1, 2};
  for (int i = 3; i < 40; ++i) {
    d.push_back(i);
    d.pop_front();
    ctc::deque<int, 5> other = d;
    other.insert(other.begin() + i % 4, {-1, -2});
    other.erase(other.begin() + i % 4);
    other.erase(other.begin() + i % 4);
    if (!has_three(d, i) || other != d) {
      return false;
    }
  }
  for (int i = 0; i < 40; ++i) {
    d.push_front(-i);
    d.pop_back();
  }
  return d == ctc::deque<int, 3>{-39, -38, -37};
}
CHECK(goes_round());

static_assert(
    std::is_same_v<decltype(ctc::deque{1, 2, 3}), ctc::deque<int, 3>>);
static_assert(
    std::is_same_v<std::iterator_traits<D::iterator>::iterator_category,
                   std::random_access_iterator_tag>);
static_assert(std::is_convertible_v<D::iterator, D::const_iterator> &&
              !std::is_convertible_v<D::const_iterator, D::iterator>);

#if __cplusplus >= 202002L
static_assert(std::ranges::random_access_range<D> &&
              std::ranges::random_access_range<const D> &&
              std::three_way_comparable<D>);
static_assert(same_argument<AFTER(d.push_front(0)), D{0, 1, 2, 3}> &&
              same_argument<AFTER(d.clear()), D{}>);
static_assert(
    same_argument<AFTER(d.pop_front(); d.pop_front(); d.pop_front()), D{}>);
#endif

bool copies_and_moves_elements() {
  ctc::deque<counted, 5> d;
  for (int i = 0; i < 9; ++i) {
    d.emplace_back(i);
    d.emplace_front(-i);
    if (d.size() == 4) {
      d.pop_front();
      d.pop_back();
    }
  }
  d.insert(d.begin(), counted(100));
  d.insert(d.begin() + 1, d.front());
  d.erase(d.begin() + 2);
  ctc::deque<counted, 5> copy = d;
  const ctc::deque<counted, 5> moved =
      static_cast<ctc::deque<counted, 5> &&>(d);
  return copy == moved && d.empty() &&
         counted::alive == static_cast<int>(copy.size() + moved.size()) &&
         copy.front().value == 100 && copy[1].value == 100;
}
bool lives_of_elements() {
  return copies_and_moves_elements() && counted::alive == 0;
}
CHECK_RUNNING(lives_of_elements());

int main() { return check::all(); }
