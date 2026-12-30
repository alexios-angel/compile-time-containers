#include <ctc/flat_set.hpp>

#include "check.hpp"
#include "elements.hpp"

using S = ctc::flat_set<int, 8>;
using M = ctc::flat_multiset<int, 8>;
using V = ctc::vector<int, 8>;

CHECK(S{3, 1, 2, 3} == S{1, 2, 3} && M{3, 1, 3} == M{1, 3, 3});
CHECK(S(V{3, 1, 3}) == S{1, 3} && M(V{3, 1, 3}).size() == 3);
CHECK(S(ctc::sorted_unique, V{1, 3}) == S{1, 3} &&
      S(ctc::sorted_unique, {1, 3}) == S{1, 3} &&
      M(ctc::sorted_equivalent, V{1, 1, 3}).count(1) == 2);
CHECK(takes_a_list<S>({3, 1}) && takes_a_list<M>({3, 3}));
constexpr S two{1, 3};
CHECK(two.begin()[1] == 3 && two.end() - two.begin() == 2);

constexpr bool inserts_what_is_sorted() {
  const int more[] = {2, 4, 6};
  S set{1, 4};
  set.insert(ctc::sorted_unique, more, more + 3);
  set.insert(ctc::sorted_unique, {8, 9});
  M several{2};
  several.insert(ctc::sorted_equivalent, more, more + 3);
  several.insert(ctc::sorted_equivalent, {6, 6});
  return set == S{1, 2, 4, 6, 8, 9} && several == M{2, 2, 4, 6, 6, 6};
}
CHECK(inserts_what_is_sorted());

constexpr bool gives_and_takes_a_vector() {
  S set{2, 1};
  const V taken = static_cast<S &&>(set).extract();
  const bool is_empty = set.empty();
  set.replace(V{9, 7, 9});
  M several;
  several.replace(V{9, 7, 9});
  return taken == V{1, 2} && is_empty && set == S{7, 9} &&
         several == M{7, 9, 9} &&
         static_cast<M &&>(several).extract() == V{7, 9, 9} && several.empty();
}
CHECK(gives_and_takes_a_vector());

constexpr bool does_what_a_set_does() {
  S set{5, 1, 3};
  const bool is_new = set.insert(4).second && !set.emplace(3).second;
  set.erase(1);
  const ctc::size_t odd = erase_if(set, [](int i) { return i % 2 != 0; });
  return is_new && odd == 2 && set == S{4} && set.contains(4) &&
         *set.lower_bound(2) == 4 && set.find(5) == set.end() &&
         S{1, 2} < S{1, 3} && set.with_capacity<2>().capacity() == 2;
}
CHECK(does_what_a_set_does());

static bool keeps_only_what_lives() {
  {
    ctc::flat_set<counted, 8> set;
    set.emplace(3);
    set.emplace(1);
    set.emplace(3);
    const auto taken = static_cast<ctc::flat_set<counted, 8> &&>(set).extract();
    if (counted::alive != 2 || !set.empty() || taken[0].value != 1) {
      return false;
    }
  }
  return counted::alive == 0;
}
CHECK_RUNNING(keeps_only_what_lives());

#if __cplusplus >= 202002L
static_assert(same_argument<S{1, 2}, S{2, 1}>);
static_assert(ctc::shrunk<S{1, 2}>().capacity() == 2);
#endif

int main() { return check::all(); }
