// Two containers that differ in one element aren't equal, wherever that element
// is, and the smaller one is the one with the smaller element.
#include <ctc.hpp>

#include "check.hpp"

struct with_push_back {
  template <class C> constexpr void operator()(C &c, int, int x) const {
    c.push_back(static_cast<typename C::value_type>(x));
  }
};
struct with_push_front {
  template <class C> constexpr void operator()(C &c, int, int x) const {
    c.push_front(x);
  }
};
struct with_push {
  template <class C> constexpr void operator()(C &c, int, int x) const {
    c.push(x);
  }
};
struct with_index {
  template <class C> constexpr void operator()(C &c, int place, int x) const {
    c[static_cast<ctc::size_t>(place)] = x;
  }
};
struct with_insert {
  template <class C> constexpr void operator()(C &c, int, int x) const {
    c.insert(x);
  }
};
struct with_bit {
  template <class C> constexpr void operator()(C &c, int, int x) const {
    c.set(static_cast<ctc::size_t>(3 * x));
  }
};
struct as_key {
  template <class C> constexpr void operator()(C &c, int, int x) const {
    c.insert({x, 1});
  }
};
struct as_value {
  template <class C> constexpr void operator()(C &c, int place, int x) const {
    c.insert({place, x});
  }
};
/// The five elements begin near the end of the ring, and go on at its front.
struct around_the_ring {
  template <class C> constexpr void operator()(C &c, int place, int x) const {
    for (int i = 0; place == 0 && i < 4; ++i) {
      c.push_back(0);
    }
    c.push_back(x);
    if (place < 4) {
      c.pop_front();
    }
  }
};

/// Five elements, of which one is larger than usual.
template <class C, class Add> constexpr C five(int larger) {
  C c{};
  for (int place = 0; place < 5; ++place) {
    Add()(c, place, place * 10 + (place == larger ? 5 : 0));
  }
  return c;
}
template <class C, class Add> constexpr bool are_noticed() {
  const C usual = five<C, Add>(-1);
  for (int place = 0; place < 5; ++place) {
    const C other = five<C, Add>(place);
    if (usual == other || !(usual != other) || other != other) {
      return false;
    }
  }
  return usual == five<C, Add>(-1) && usual != C{};
}
template <class C, class Add> constexpr bool are_in_order() {
  const C usual = five<C, Add>(-1);
  for (int place = 0; place < 5; ++place) {
    const C other = five<C, Add>(place);
    if (!(usual < other) || other < usual || !(other > usual) ||
        !(usual <= other) || usual >= other) {
      return false;
    }
  }
  return are_noticed<C, Add>() && !(usual < usual) && usual <= usual;
}

CHECK(are_in_order<ctc::vector<int, 7>, with_push_back>());
CHECK(are_in_order<ctc::vector<double, 7>, with_push_back>());
CHECK(are_in_order<ctc::string<7>, with_push_back>());
CHECK(are_in_order<ctc::wstring<7>, with_push_back>());
CHECK(are_in_order<ctc::deque<int, 7>, with_push_back>());
CHECK(are_in_order<ctc::deque<int, 7>, around_the_ring>());
CHECK(are_in_order<ctc::list<int, 7>, with_push_back>());
CHECK(are_in_order<ctc::forward_list<int, 7>, with_push_front>());
CHECK(are_in_order<ctc::array<int, 5>, with_index>());
CHECK(are_in_order<ctc::stack<int, 7>, with_push>());
CHECK(are_in_order<ctc::queue<int, 7>, with_push>());
CHECK(are_in_order<ctc::set<int, 7>, with_insert>());
CHECK(are_in_order<ctc::multiset<int, 7>, with_insert>());
CHECK(are_in_order<ctc::map<int, int, 7>, as_key>());
CHECK(are_in_order<ctc::map<int, int, 7>, as_value>());
CHECK(are_in_order<ctc::map<int, long, 7>, as_value>());
CHECK(are_in_order<ctc::multimap<int, int, 7>, as_key>());
CHECK(are_in_order<ctc::multimap<int, int, 7>, as_value>());
CHECK(are_in_order<ctc::flat_set<int, 7>, with_insert>());
CHECK(are_in_order<ctc::flat_multiset<int, 7>, with_insert>());
CHECK(are_in_order<ctc::flat_map<int, int, 7>, as_key>());
CHECK(are_in_order<ctc::flat_map<int, int, 7>, as_value>());
CHECK(are_in_order<ctc::flat_multimap<int, int, 7>, as_key>());
CHECK(are_in_order<ctc::flat_multimap<int, int, 7>, as_value>());
CHECK(are_noticed<ctc::bitset<140>, with_bit>());
CHECK(are_in_order<ctc::inplace_vector<int, 7>, with_push_back>());
CHECK(are_noticed<ctc::unordered_set<int, 7>, with_insert>());
CHECK(are_noticed<ctc::unordered_multiset<int, 7>, with_insert>());
CHECK(are_noticed<ctc::unordered_map<int, int, 7>, as_key>());
CHECK(are_noticed<ctc::unordered_map<int, int, 7>, as_value>());
CHECK(are_noticed<ctc::unordered_multimap<int, int, 7>, as_key>());
CHECK(are_noticed<ctc::unordered_multimap<int, int, 7>, as_value>());

int main() { return check::all(); }
