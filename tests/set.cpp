#include <ctc/set.hpp>

#include "check.hpp"
#include "elements.hpp"

#include <iterator>
#include <string_view>
#include <type_traits>
#if CTC_STANDARD > 201703L
#include <compare>
#include <ranges>
#endif

using S = ctc::set<int, 8>;
using M = ctc::multiset<int, 8>;

template <class Set, class Change> constexpr Set after(Set set, Change change) {
  change(set);
  return set;
}
#define AFTER(...) after(S{1, 3, 5}, [](S &s) { __VA_ARGS__; })
#define MULTI_AFTER(...) after(M{1, 3, 3, 5}, [](M &s) { __VA_ARGS__; })

CHECK(S{3, 1, 5, 3, 1} == S{1, 3, 5} && S{}.empty() && S{3, 1}.size() == 2 &&
      *S{3, 1}.begin() == 1 && *S{3, 1}.rbegin() == 3);
CHECK(AFTER(s.insert(2)) == S{1, 2, 3, 5} && AFTER(s.insert(3)) == S{1, 3, 5} &&
      AFTER(s.insert({9, 0, 3})) == S{0, 1, 3, 5, 9} &&
      AFTER(s.insert(s.end(), 4)) == S{1, 3, 4, 5});
CHECK(AFTER(s.insert(*s.insert(4).first + 3)) == S{1, 3, 4, 5, 7} &&
      AFTER(s.insert(s.insert(3).second ? 8 : 9)) == S{1, 3, 5, 9});
CHECK(AFTER(s.erase(3)) == S{1, 5} && AFTER(s.erase(4)) == S{1, 3, 5} &&
      AFTER(s.erase(s.begin())) == S{3, 5} &&
      AFTER(s.erase(s.begin(), s.find(5))) == S{5});
CHECK(AFTER(s.insert(static_cast<int>(s.erase(3)) + 10)) == S{1, 5, 11} &&
      AFTER(s.clear()) == S{} && AFTER(s = {2, 1}) == S{1, 2});
CHECK(AFTER(auto node = s.extract(3); node.value() = 4;
            s.insert(static_cast<decltype(node) &&>(node))) == S{1, 4, 5} &&
      AFTER(S more{2, 3}; s.merge(more);
            s.insert(static_cast<int>(more.size()) + 20)) == S{1, 2, 3, 5, 21});
CHECK(AFTER(erase_if(s, [](int x) { return x > 2; })) == S{1} &&
      AFTER(s.insert_range(S{7, 8})) == S{1, 3, 5, 7, 8});
CHECK(S{1, 3}.contains(3) && !S{1, 3}.contains(2) && S{1, 3}.count(3) == 1 &&
      S{1, 3}.count(2) == 0 && S{1, 3} < S{1, 4} &&
      S{1, 3} == ctc::set<int, 2>{3, 1});

constexpr bool finds_places() {
  const S s{1, 3, 5};
  return *s.lower_bound(3) == 3 && *s.upper_bound(3) == 5 && s.data()[1] == 3 &&
         *s.lower_bound(2) == 3 && s.lower_bound(6) == s.end() &&
         s.find(4) == s.end() &&
         s.equal_range(3).second - s.equal_range(3).first == 1;
}
CHECK(finds_places());

CHECK(M{3, 1, 3} == M{1, 3, 3} && M{3, 1, 3}.count(3) == 2 &&
      MULTI_AFTER(s.insert(3)).count(3) == 3 &&
      MULTI_AFTER(s.erase(3)) == M{1, 5} &&
      MULTI_AFTER(s.erase(s.find(3))) == M{1, 3, 5});
CHECK(MULTI_AFTER(s.erase(s.equal_range(3).first, s.end())) == M{1} &&
      MULTI_AFTER(s.merge(S{3, 4})) == M{1, 3, 3, 3, 4, 5} &&
      MULTI_AFTER(s.insert({3, 0})) == M{0, 1, 3, 3, 3, 5});

/// Orders by the last digit. Elements that are alike for it stay in the order
/// in which they came.
struct last_digit {
  constexpr bool operator()(int a, int b) const { return a % 10 < b % 10; }
};
constexpr bool is_stable() {
  ctc::multiset<int, 8, last_digit> s{21, 13, 11, 3};
  s.insert({1, 23});
  s.insert(31);
  const int expected[]{21, 11, 1, 31, 13, 3, 23};
  for (int i = 0; i < 7; ++i) {
    if (*(s.begin() + i) != expected[i]) {
      return false;
    }
  }
  return ctc::set<int, 8, last_digit>{21, 13, 11, 3}.size() == 2 &&
         *ctc::set<int, 8, last_digit>{21, 11}.begin() == 21;
}
CHECK(is_stable());

/// Texts are found without making a key.
constexpr ctc::set<std::string_view, 4> names{"b", "a", "c"};
CHECK(names.contains("a") && names.find("d") == names.end() &&
      *names.begin() == "a");

static_assert(std::is_same_v<decltype(ctc::set{3, 1}), ctc::set<int, 2>> &&
              std::is_same_v<S::iterator, S::const_iterator> &&
              std::is_trivially_copyable_v<S>);
#if CTC_STANDARD > 201703L
static_assert(same_argument<S{3, 1, 5}, AFTER(s.insert(2); s.erase(2))> &&
              same_argument<S{}, AFTER(s.clear())> &&
              std::ranges::contiguous_range<S> && std::three_way_comparable<S>);
#endif

bool lives_of_elements() {
  {
    ctc::set<counted, 6> s;
    for (const int i : {3, 1, 2, 3}) {
      s.emplace(i);
    }
    if (counted::alive != 3) {
      return false;
    }
    ctc::set<counted, 6> copy = s;
    copy.erase(copy.begin());
    s = static_cast<ctc::set<counted, 6> &&>(copy);
    if (counted::alive != 2 || s.begin()->value != 2 || !copy.empty()) {
      return false;
    }
  }
  return counted::alive == 0;
}
CHECK_RUNNING(lives_of_elements());

int main() { return check::all(); }
