#include <ctc/flat_map.hpp>

#include "check.hpp"
#include "elements.hpp"

#include <iterator>
#include <type_traits>
#include <utility>
#if CTC_STANDARD > 201703L
#include <ranges>
#endif

using M = ctc::flat_map<int, char, 8>;
using Several = ctc::flat_multimap<int, char, 8>;
using Keys = ctc::vector<int, 8>;
using Values = ctc::vector<char, 8>;

CHECK(M{{3, 'c'}, {1, 'a'}} == M{{1, 'a'}, {3, 'c'}} &&
      M{{1, 'a'}} != M{{1, 'b'}} && M{{1, 'a'}} < M{{1, 'b'}});
CHECK(M{{1, 'a'}, {1, 'b'}}.at(1) == 'a'); // the first one stays, as in std
CHECK(M{{3, 'c'}, {1, 'a'}}.keys() == Keys{1, 3} &&
      M{{3, 'c'}, {1, 'a'}}.values() == Values{'a', 'c'});
CHECK(M(Keys{3, 1, 3}, Values{'c', 'a', 'd'}) == M{{1, 'a'}, {3, 'c'}} &&
      M(ctc::sorted_unique, Keys{1, 3}, Values{'a', 'c'}).at(3) == 'c' &&
      M(ctc::sorted_unique, {{1, 'a'}, {3, 'c'}}).size() == 2 &&
      Several(ctc::sorted_equivalent, {{1, 'a'}, {1, 'c'}}).count(1) == 2);
CHECK(takes_a_list<M>({{2, 'b'}, {1, 'a'}}) &&
      takes_a_list<Several>({{2, 'b'}, {2, 'c'}}));
CHECK(Several{{2, 'x'}, {1, 'a'}, {2, 'y'}}.values() == Values{'a', 'x', 'y'});

constexpr bool changes() {
  M map;
  map[5] = 'e';
  map[1] = 'a';
  map.try_emplace(3, 'c');
  map.insert_or_assign(5, 'f');
  const auto made = map.insert({4, 'd'});
  map.emplace(2, 'b');
  for (auto element : map) { // which is a pair of references
    if (element.first == 2) {
      element.second = 'B';
    }
  }
  made.first->second = 'D';
  return made.second && !map.insert({4, 'x'}).second &&
         map.keys() == Keys{1, 2, 3, 4, 5} &&
         map.values() == Values{'a', 'B', 'D', 'd', 'f'};
}
CHECK(changes());

constexpr bool erases() {
  M map{{1, 'a'}, {2, 'b'}, {3, 'c'}, {4, 'd'}, {5, 'e'}};
  const auto next = map.erase(map.find(2));
  const bool is_right = next->first == 3 && next->second == 'c';
  const ctc::size_t gone =
      erase_if(map, [](auto element) { return element.second >= 'd'; });
  return is_right && gone == 2 && map == M{{1, 'a'}, {3, 'c'}} &&
         map.erase(3) == 1 && map.erase(3) == 0 && map.size() == 1;
}
CHECK(erases());

constexpr bool gives_and_takes_vectors() {
  M map{{2, 'b'}, {1, 'a'}};
  const auto taken = static_cast<M &&>(map).extract();
  const bool is_empty = map.empty() && map.values().empty();
  map.replace(Keys{9, 7}, Values{'i', 'g'});
  M other = static_cast<M &&>(map);
  return is_empty && taken.keys == Keys{1, 2} &&
         taken.values == Values{'a', 'b'} && map.empty() &&
         other == M{{7, 'g'}, {9, 'i'}};
}
CHECK(gives_and_takes_vectors());

constexpr bool goes_both_ways() {
  const M map{{1, 'a'}, {2, 'b'}, {3, 'c'}};
  const auto last = map.rbegin();
  M::const_iterator it = M{}.begin();
  it = map.begin() + 2;
  return last->first == 3 && (*last).second == 'c' && it - map.begin() == 2 &&
         it[-1].second == 'b' && it > map.begin() && *--it == map.begin()[1] &&
         map.with_capacity<3>().full();
}
CHECK(goes_both_ways());

static_assert(
    std::is_same_v<decltype(*M().begin()), ctc::pair<const int &, char &>>);
static_assert(std::is_same_v<decltype(*std::declval<const M &>().begin()),
                             ctc::pair<const int &, const char &>>);
static_assert(!std::is_convertible_v<ctc::pair<int, char>,
                                     ctc::pair<const int &, const char &>>);

static bool keeps_only_what_lives() {
  {
    ctc::flat_map<int, counted, 8> map;
    map.try_emplace(2, 20);
    map.try_emplace(1, 10);
    map.try_emplace(3, 30);
    map.erase(1);
    auto moved = static_cast<ctc::flat_map<int, counted, 8> &&>(map);
    if (counted::alive != 2 || moved.at(3).value != 30 || !map.empty()) {
      return false;
    }
    map = moved;
    map = static_cast<ctc::flat_map<int, counted, 8> &&>(moved);
    if (counted::alive != 2 || !moved.empty()) {
      return false;
    }
    ctc::flat_map<int, only_moves, 4> owners;
    owners.try_emplace(2, 20);
    owners.try_emplace(1, 10);
    if (owners.at(2).value() != 20) {
      return false;
    }
  }
  return counted::alive == 0;
}
CHECK_RUNNING(keeps_only_what_lives());

#if CTC_STANDARD > 201703L
static_assert(std::ranges::random_access_range<M> &&
              std::ranges::random_access_range<const M>);
static_assert(same_argument<M{{1, 'a'}, {2, 'b'}}, M{{2, 'b'}, {1, 'a'}}>);
static_assert(ctc::shrunk<M{{1, 'a'}}>().capacity() == 1);
#endif

int main() { return check::all(); }
