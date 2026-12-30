#include <ctc/vector.hpp>

#include "check.hpp"
#include "elements.hpp"

#include <array>
#include <iterator>
#include <type_traits>
#if CTC_STANDARD > 201703L
#include <compare>
#include <ranges>
#endif

using V = ctc::vector<int, 8>;

/// What a vector is after a change.
template <class Change> constexpr V after(V v, Change change) {
  change(v);
  return v;
}
#define AFTER(...) after(V{1, 2, 3}, [](V &v) { __VA_ARGS__; })

CHECK(V{}.empty() && V{}.size() == 0 && V{}.capacity() == 8 &&
      V{}.max_size() == 8);
CHECK(V(3, 7) == V{7, 7, 7} && V(3) == V{0, 0, 0} && V{3, 7} != V(3, 7));
constexpr const int *none = nullptr;
CHECK(V(none, none).empty() &&
      AFTER(v.insert(v.begin(), none, none)) == V{1, 2, 3});
CHECK(V{1, 2, 3} != V{1, 2, 4} && V{1, 2, 3} != V{4, 2, 3});
CHECK(AFTER(v.push_back(4)) == V{1, 2, 3, 4});
CHECK(AFTER(v.emplace_back(4) = 5) == V{1, 2, 3, 5});
CHECK(AFTER(v.pop_back()) == V{1, 2});
CHECK(AFTER(v.insert(v.begin(), 9)) == V{9, 1, 2, 3});
CHECK(AFTER(v.insert(v.begin() + 1, 9)) == V{1, 9, 2, 3});
CHECK(AFTER(v.insert(v.end(), 9)) == V{1, 2, 3, 9});
CHECK(AFTER(*v.insert(v.begin() + 1, 9) += 1) == V{1, 10, 2, 3});
CHECK(AFTER(v.insert(v.begin() + 1, 2, 9)) == V{1, 9, 9, 2, 3});
CHECK(AFTER(v.insert(v.begin() + 1, 0, 9)) == V{1, 2, 3});
CHECK(AFTER(v.insert(v.begin() + 1, {7, 8, 9})) == V{1, 7, 8, 9, 2, 3});
CHECK(AFTER(const int more[]{7, 8}; v.insert(v.begin() + 1, more, more + 2)) ==
      V{1, 7, 8, 2, 3});
CHECK(AFTER(v.erase(v.begin())) == V{2, 3});
CHECK(AFTER(*v.erase(v.begin() + 1) = 9) == V{1, 9});
CHECK(AFTER(v.erase(v.begin(), v.begin() + 2)) == V{3});
CHECK(AFTER(v.erase(v.begin(), v.begin())) == V{1, 2, 3});
CHECK(AFTER(v.erase(v.begin(), v.end())) == V{});
CHECK(AFTER(v.clear()) == V{});
CHECK(AFTER(v.resize(5)) == V{1, 2, 3, 0, 0});
CHECK(AFTER(v.resize(5, 9)) == V{1, 2, 3, 9, 9});
CHECK(AFTER(v.resize(1)) == V{1});
CHECK(AFTER(v.resize(1); v.resize(3)) == V{1, 0, 0});
CHECK(AFTER(v.assign(2, 9)) == V{9, 9});
CHECK(AFTER(v.assign({4, 5})) == V{4, 5});
CHECK(AFTER(v = {4, 5}) == V{4, 5});
CHECK(AFTER(erase(v, 2)) == V{1, 3});
CHECK(AFTER(erase_if(v, [](int x) { return x != 2; })) == V{2});
CHECK(AFTER(V w{4}; swap(v, w); v.push_back(w[2])) == V{4, 3});
CHECK(AFTER(v.append_range(V{4, 5})) == V{1, 2, 3, 4, 5});
CHECK(AFTER(v.insert_range(v.begin(), V{4, 5})) == V{4, 5, 1, 2, 3});
CHECK(AFTER(v.assign_range(V{4, 5})) == V{4, 5});
CHECK(V(ctc::from_range, V{4, 5}) == V{4, 5});

// An element of the vector itself can be put into it, although it moves then.
CHECK(AFTER(v.insert(v.begin(), v[2])) == V{3, 1, 2, 3});
CHECK(AFTER(v.insert(v.begin(), 2, v[2])) == V{3, 3, 1, 2, 3});
CHECK(AFTER(v.emplace(v.begin(), v.back())) == V{3, 1, 2, 3});
CHECK(AFTER(v.push_back(v.front())) == V{1, 2, 3, 1});

CHECK(V{1, 2, 3}.front() == 1 && V{1, 2, 3}.back() == 3 &&
      V{1, 2, 3}.at(1) == 2 && V{1, 2, 3}.data()[2] == 3);
CHECK(*V{1, 2, 3}.rbegin() == 3 && V{1, 2, 3}.rbegin()[2] == 1);
CHECK(V{1, 2} < V{1, 3} && V{1, 2} < V{1, 2, 0} && V{2} > V{1, 9} &&
      V{1, 2} <= V{1, 2} && !(V{1, 2} >= V{1, 3}));
CHECK(V{1, 2} == ctc::vector<int, 2>{1, 2} &&
      V{1, 2} < ctc::vector<int, 3>{1, 2, 3});
CHECK(ctc::vector<int, 2>(V{1, 2}).full() &&
      V{1, 2}.with_capacity<5>().capacity() == 5);
CHECK(ctc::vector<int, 0>{}.empty() && ctc::vector<int, 0>{}.full() &&
      ctc::vector<int, 0>{} == V{});

static_assert(
    std::is_same_v<decltype(ctc::vector{1, 2, 3}), ctc::vector<int, 3>>);
static_assert(std::is_trivially_copyable_v<V> &&
              std::is_trivially_destructible_v<V> &&
              std::is_nothrow_default_constructible_v<V>);
static_assert(
    std::is_same_v<std::iterator_traits<V::reverse_iterator>::iterator_category,
                   std::random_access_iterator_tag>);
static_assert(
    std::is_convertible_v<V::reverse_iterator, V::const_reverse_iterator> &&
    !std::is_convertible_v<V::const_reverse_iterator, V::reverse_iterator>);
static_assert(!std::is_convertible_v<int, V> &&
              !std::is_convertible_v<V, ctc::vector<int, 2>>);
static_assert(noexcept(V{}.size()) && noexcept(V{}.begin()) &&
              noexcept(swap(ctc::detail::some<V &>(),
                            ctc::detail::some<V &>())));

#if CTC_TEST_IDS_WHILE_COMPILING
constexpr int ids() {
  ctc::vector<id, 4> v;
  v.emplace_back(3);
  v.insert(v.begin(), id(4));
  v.push_back(id(5));
  v.erase(v.begin() + 1);
  return v[0].value * 10 + v[1].value;
}
CHECK(ids() == 45);

constexpr int defaults() {
  ctc::vector<strict, 4> v;
  v.emplace_back(4);
  v.resize(2);
  return v[0].value * 10 + v[1].value;
}
CHECK(defaults() == 43);
#endif

#if CTC_STANDARD > 201703L
static_assert(std::ranges::contiguous_range<V> &&
              std::random_access_iterator<V::reverse_iterator> &&
              std::three_way_comparable<V>);
CHECK((V{1, 2} <=> V{1, 3}) < 0 && (V{1, 2} <=> V{1, 2}) == 0 &&
      (V{1, 2, 3} <=> V{1, 2}) > 0);
CHECK((ctc::vector<double, 2>{1.0} <=> ctc::vector<double, 2>{2.0}) ==
      std::partial_ordering::less);

// What a vector was before isn't seen in a template argument.
static_assert(same_argument<AFTER(v.pop_back()), V{1, 2}> &&
              same_argument<AFTER(v.erase(v.begin())), V{2, 3}>);
static_assert(same_argument<AFTER(v.clear()), V{}> &&
              same_argument<AFTER(v.resize(1)), V{1}> &&
              same_argument<AFTER(v.insert(v.begin(), 4); v.erase(v.begin())),
                            V{1, 2, 3}>);
static_assert(
    std::is_same_v<decltype(ctc::shrunk<V{1, 2}>()), ctc::vector<int, 2>>);
static_assert(same_argument<ctc::vector<corner, 3>(2),
                            ctc::vector<corner, 3>{{3, 4}, {3, 4}}>);
#endif

/// Exactly the elements of the vectors are alive, and moved ones stay whole.
bool lives_of_elements() {
  {
    ctc::vector<counted, 8> v;
    if (counted::alive != 0) {
      return false;
    }
    v.emplace_back(1);
    v.push_back(counted(3));
    v.insert(v.begin() + 1, counted(2));
    v.insert(v.begin(), 2, v[2]);
    const counted expected[]{counted(3), counted(3), counted(1), counted(2),
                             counted(3)};
    if (counted::alive != 10 ||
        !(v == ctc::vector<counted, 5>(expected, expected + 5))) {
      return false;
    }
    ctc::vector<counted, 8> w = v;
    w.erase(w.begin(), w.begin() + 2);
    v = w;
    if (counted::alive != 11 || v.size() != 3 || v[2].value != 3) {
      return false;
    }
    const ctc::vector<counted, 8> x =
        static_cast<ctc::vector<counted, 8> &&>(v);
    w.clear();
    if (counted::alive != 8 || !v.empty() || x[0].value != 1) {
      return false;
    }
  }
  return counted::alive == 0;
}
CHECK_RUNNING(lives_of_elements());

bool elements_that_only_move() {
  ctc::vector<only_moves, 4> v;
  v.push_back(only_moves(2));
  v.emplace(v.begin(), 1);
  v.emplace_back(3);
  v.erase(v.begin() + 1);
  const ctc::vector<only_moves, 4> w =
      static_cast<ctc::vector<only_moves, 4> &&>(v);
  return w.size() == 2 && w[0].value() == 1 && w[1].value() == 3 && v.empty();
}
CHECK_RUNNING(elements_that_only_move());

// More elements than are moved at once, up by three places and down by five.
constexpr bool moves_many() {
  ctc::vector<int, 60> v;
  for (int i = 0; i < 40; ++i) {
    v.push_back(i);
  }
  v.insert(v.begin(), 3, -1);
  bool right = v.size() == 43 && v[0] == -1 && v[2] == -1;
  for (int i = 0; i < 40; ++i) {
    right = right && v[static_cast<ctc::size_t>(i) + 3] == i;
  }
  v.erase(v.begin(), v.begin() + 5);
  for (int i = 2; i < 40; ++i) {
    right = right && v[static_cast<ctc::size_t>(i) - 2] == i;
  }
  return right && v.size() == 38;
}
CHECK(moves_many());

int main() { return check::all(); }
