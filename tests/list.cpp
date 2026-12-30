#include <ctc/forward_list.hpp>
#include <ctc/list.hpp>

#include "check.hpp"
#include "elements.hpp"

#include <iterator>
#include <type_traits>
#if CTC_STANDARD > 201703L
#include <compare>
#include <ranges>
#endif

using L = ctc::list<int, 9>;
using F = ctc::forward_list<int, 9>;

template <class List, class Change>
constexpr List after(List list, Change change) {
  change(list);
  return list;
}
#define AFTER(...) after(L{1, 2, 3}, [](L &l) { __VA_ARGS__; })
#define FORWARD_AFTER(...) after(F{1, 2, 3}, [](F &l) { __VA_ARGS__; })

CHECK(L{}.empty() && L(2, 7) == L{7, 7} && L(2) == L{0, 0} &&
      L{1, 2}.front() == 1 && L{1, 2}.back() == 2 && *L{1, 2}.rbegin() == 2);
CHECK(AFTER(l.push_front(0); l.push_back(4)) == L{0, 1, 2, 3, 4});
CHECK(AFTER(l.pop_front(); l.pop_back()) == L{2});
CHECK(AFTER(l.insert(++l.begin(), 9)) == L{1, 9, 2, 3} &&
      AFTER(l.insert(l.begin(), 2, 9)) == L{9, 9, 1, 2, 3});
CHECK(AFTER(l.insert(l.end(), {8, 9})) == L{1, 2, 3, 8, 9} &&
      AFTER(*l.insert(++l.begin(), {8, 9}) = 7) == L{1, 7, 9, 2, 3});
CHECK(AFTER(l.erase(++l.begin())) == L{1, 3} &&
      AFTER(l.erase(++l.begin(), l.end())) == L{1});
CHECK(AFTER(l.push_back(2); l.remove(2)) == L{1, 3} &&
      AFTER(l.remove(l.front()); l.remove_if([](int x) { return x == 3; })) ==
          L{2});
CHECK(AFTER(l.resize(4); l.resize(5, 9)) == L{1, 2, 3, 0, 9} &&
      AFTER(l.reverse()) == L{3, 2, 1} && AFTER(l.clear(); l.reverse()) == L{});
CHECK(AFTER(l.push_back(3); l.push_back(1); l.unique()) == L{1, 2, 3, 1});
CHECK(AFTER(l = {5, 3, 4, 1, 2, 3}; l.sort()) == L{1, 2, 3, 3, 4, 5} &&
      AFTER(l.sort([](int a, int b) { return a > b; })) == L{3, 2, 1});
CHECK(AFTER(L more{0, 2, 4}; l.merge(more);
            l.push_back(static_cast<int>(more.size()))) ==
      L{0, 1, 2, 2, 3, 4, 0});
CHECK(AFTER(L more{8, 9}; l.splice(++l.begin(), more);
            l.push_back(static_cast<int>(more.size()))) == L{1, 8, 9, 2, 3, 0});
CHECK(AFTER(L more{8, 9}; l.splice(l.end(), more, more.begin());
            l.push_back(more.front())) == L{1, 2, 3, 8, 9});
CHECK(AFTER(l.splice(l.begin(), l, --l.end())) == L{3, 1, 2} &&
      AFTER(l.splice(l.end(), l, l.begin(), --l.end())) == L{3, 1, 2});
CHECK(AFTER(l.splice(l.begin(), l, l.begin())) == L{1, 2, 3} &&
      AFTER(l.splice(++l.begin(), l, l.begin())) == L{1, 2, 3});
CHECK(AFTER(l.prepend_range(L{4, 5}); l.append_range(L{6})) ==
      L{4, 5, 1, 2, 3, 6});
CHECK(AFTER(erase(l, 2)) == L{1, 3} &&
      AFTER(erase_if(l, [](int x) { return x < 3; })) == L{3});
CHECK(FORWARD_AFTER(l.push_front(2); erase(l, 2)) == F{1, 3});
CHECK(L{1, 2} < L{1, 3} && L{1, 2} == ctc::list<int, 2>{1, 2} &&
      ctc::list<int, 2>(L{1, 2}).full());

CHECK(FORWARD_AFTER(l.push_front(0); l.pop_front(); l.pop_front()) == F{2, 3});
CHECK(FORWARD_AFTER(l.insert_after(l.before_begin(), 9)) == F{9, 1, 2, 3} &&
      FORWARD_AFTER(*l.insert_after(l.begin(), 2, 9) = 8) == F{1, 9, 8, 2, 3});
CHECK(FORWARD_AFTER(l.insert_after(l.begin(), {8, 9})) == F{1, 8, 9, 2, 3} &&
      FORWARD_AFTER(l.erase_after(l.begin())) == F{1, 3});
CHECK(FORWARD_AFTER(l.erase_after(l.before_begin(), l.end())) == F{} &&
      FORWARD_AFTER(l.erase_after(l.before_begin())) == F{2, 3});
CHECK(FORWARD_AFTER(F more{8, 9}; l.splice_after(l.begin(), more)) ==
      F{1, 8, 9, 2, 3});
CHECK(FORWARD_AFTER(F more{8, 9};
                    l.splice_after(l.before_begin(), more, more.begin());
                    l.push_front(static_cast<int>(more.size()))) ==
      F{1, 9, 1, 2, 3});
CHECK(FORWARD_AFTER(l.reverse(); l.sort(); l.merge(F{0, 9}); l.unique()) ==
      F{0, 1, 2, 3, 9});
CHECK(FORWARD_AFTER(l.remove(1); l.resize(3)) == F{2, 3, 0} &&
      F{1, 2} < F{1, 3});

/// Iterators and references stay with their elements while others come and go.
constexpr bool places_stay() {
  L l{1, 2, 3, 4};
  const auto third = std::next(l.begin(), 2);
  int &second = *++l.begin();
  l.erase(l.begin());
  l.push_front(9);
  l.push_back(8);
  l.sort();
  l.reverse();
  return *third == 3 && second == 2 && *std::next(third) == 2 &&
         *std::prev(third) == 4;
}
CHECK(places_stay());

static_assert(std::is_same_v<decltype(ctc::list{1, 2, 3}), ctc::list<int, 3>> &&
              std::is_same_v<decltype(ctc::forward_list{1, 2}),
                             ctc::forward_list<int, 2>>);
static_assert(
    std::is_same_v<std::iterator_traits<L::iterator>::iterator_category,
                   std::bidirectional_iterator_tag>);
static_assert(
    std::is_same_v<std::iterator_traits<F::iterator>::iterator_category,
                   std::forward_iterator_tag>);
static_assert(std::is_convertible_v<L::iterator, L::const_iterator> &&
              !std::is_convertible_v<L::const_iterator, L::iterator>);

#if CTC_STANDARD > 201703L
static_assert(std::ranges::bidirectional_range<L> &&
              std::ranges::forward_range<F> &&
              !std::ranges::bidirectional_range<F>);
static_assert(same_argument<ctc::shrunk<AFTER(l.push_front(0); l.pop_back())>(),
                            ctc::list<int, 3>{0, 1, 2}>);
static_assert(same_argument<AFTER(l.clear()), L{}> &&
              same_argument<AFTER(l.push_back(4); l.pop_back()), L{1, 2, 3}>);
#endif

template <class List> bool lives_of_elements() {
  {
    List list;
    for (int i = 0; i < 5; ++i) {
      list.emplace_front(i);
    }
    list.remove_if([](const counted &one) { return one.value % 2 == 1; });
    List copy = list;
    const List moved = static_cast<List &&>(list);
    if (!(copy == moved) || !list.empty() || counted::alive != 6) {
      return false;
    }
    copy.emplace_front(7);
    copy.pop_front();
    copy.pop_front();
    list = copy;
    if (counted::alive != 7 || list.front().value != 2) {
      return false;
    }
  }
  return counted::alive == 0;
}
CHECK_RUNNING(lives_of_elements<ctc::list<counted, 6>>());
CHECK_RUNNING(lives_of_elements<ctc::forward_list<counted, 6>>());

/// Not even sorting moves an element.
bool pinned_elements() {
  ctc::list<pinned, 4> l;
  for (const int i : {3, 1, 2}) {
    l.emplace_back(i);
  }
  const pinned &first = l.front();
  l.sort([](const pinned &a, const pinned &b) { return a.value < b.value; });
  return &l.back() == &first && l.front().value == 1 && l.size() == 3;
}
CHECK_RUNNING(pinned_elements());

int main() { return check::all(); }
