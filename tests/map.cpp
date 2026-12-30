#include <ctc/map.hpp>

#include "check.hpp"
#include "elements.hpp"

#include <string_view>
#include <type_traits>
#if CTC_STANDARD > 201703L
#include <compare>
#include <ranges>
#endif

using M = ctc::map<int, int, 8>;

template <class Map, class Change> constexpr Map after(Map map, Change change) {
  change(map);
  return map;
}
#define AFTER(...)                                                             \
  after(M{{1, 10}, {3, 30}, {5, 50}}, [](M &m) { __VA_ARGS__; })

CHECK(M{{3, 30}, {1, 10}} == M{{1, 10}, {3, 30}} && M{}.empty() &&
      M{{3, 30}, {1, 10}}.begin()->first == 1 && M{{1, 10}} != M{{1, 11}} &&
      M{{1, 10}} < M{{1, 11}});
CHECK(M{{3, 30}, {1, 10}}.data()[1].second == 30 &&
      AFTER(m.data()[0].second = 11).at(1) == 11);
CHECK(M{{1, 10}, {2, 20}, {1, 11}} ==
      M{{1, 11}, {2, 20}}); // the last one stays, unlike in std
CHECK(AFTER(m[2] = 20) == M{{1, 10}, {2, 20}, {3, 30}, {5, 50}} &&
      AFTER(m[3] += 1) == M{{1, 10}, {3, 31}, {5, 50}} &&
      AFTER(m[0]).at(0) == 0);
CHECK(AFTER(m.insert({2, 20})).size() == 4 &&
      AFTER(m.insert({3, 99})).at(3) == 30 &&
      AFTER(m.emplace(3, 99)).at(3) == 30 &&
      AFTER(m.emplace(4, 40)).at(4) == 40);
CHECK(AFTER(m.try_emplace(3, 99)).at(3) == 30 &&
      AFTER(m.insert_or_assign(3, 99)).at(3) == 99 &&
      AFTER(m.insert_or_assign(4, 40)).at(4) == 40);
CHECK(AFTER(m.erase(3)) == M{{1, 10}, {5, 50}} &&
      AFTER(m.erase(m.find(3))).size() == 2 && AFTER(m.erase(4)).size() == 3 &&
      AFTER(m.clear()).empty());
CHECK(AFTER(m.find(3)->second = 7).at(3) == 7 && M{{1, 10}}.contains(1) &&
      !M{{1, 10}}.contains(2) && M{{1, 10}}.count(1) == 1);
CHECK(AFTER(auto node = m.extract(3); node.key() = 4;
            m.insert(static_cast<decltype(node) &&>(node))) ==
      M{{1, 10}, {4, 30}, {5, 50}});
CHECK(AFTER(M more{{3, 99}, {4, 40}}; m.merge(more);
            m[9] = static_cast<int>(more.size())) ==
      M{{1, 10}, {3, 30}, {4, 40}, {5, 50}, {9, 1}});
CHECK(AFTER(erase_if(m, [](const auto &one) { return one.second > 20; })) ==
          M{{1, 10}} &&
      M{{1, 10}}.with_capacity<3>().capacity() == 3);

using Several = ctc::multimap<int, int, 8>;
constexpr int values_of(const Several &map, int key) {
  int all = 0;
  for (auto [from, upto] = map.equal_range(key); from != upto; ++from) {
    all = all * 100 + from->second;
  }
  return all;
}
CHECK(values_of({{2, 20}, {1, 10}, {2, 21}, {1, 11}, {2, 22}}, 2) == 202122 &&
      values_of({{2, 20}, {1, 10}}, 3) == 0);
CHECK(after(Several{{1, 10}, {1, 11}, {2, 20}},
            [](Several &m) { m.erase(1); }) == Several{{2, 20}});

CHECK(takes_a_list<M>({{2, 20}, {1, 10}}) &&
      takes_a_list<Several>({{2, 20}, {2, 21}}));

constexpr ctc::map<std::string_view, int, 3> colors{
    {"red", 1}, {"green", 2}, {"blue", 3}};
CHECK(colors.at("green") == 2 && colors.begin()->first == "blue" &&
      !colors.contains("black"));

struct greater {
  using is_transparent = void;
  template <class A, class B>
  constexpr bool operator()(const A &a, const B &b) const {
    return b < a;
  }
};
CHECK(ctc::map<int, int, 4, greater>{{1, 10}, {2, 20}}.begin()->first == 2);

static_assert(std::is_trivially_copyable_v<M> &&
              std::is_same_v<M::value_type, ctc::pair<int, int>> &&
              std::is_same_v<M::mapped_type, int> &&
              std::is_same_v<Several::mapped_type, int>);
#if CTC_STANDARD > 201703L
static_assert(same_argument<M{{3, 30}, {1, 10}}, AFTER(m.erase(5))> &&
              std::ranges::contiguous_range<M> && std::three_way_comparable<M>);
static_assert(std::is_same_v<decltype(ctc::shrunk<M{{3, 30}, {1, 10}}>()),
                             ctc::map<int, int, 2>>);
#endif

bool lives_of_elements() {
  {
    ctc::map<int, counted, 6> m;
    for (const int i : {3, 1, 2, 3}) {
      m.try_emplace(i, i * 10);
    }
    m.insert_or_assign(2, counted(7));
    m.erase(1);
    ctc::map<int, counted, 6> copy = m;
    if (counted::alive != 4 || m.at(2).value != 7 || copy.at(3).value != 30) {
      return false;
    }
  }
  return counted::alive == 0;
}
CHECK_RUNNING(lives_of_elements());

int main() { return check::all(); }
