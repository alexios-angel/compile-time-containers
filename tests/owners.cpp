// Elements that own memory while the compiler works out a container. It looks
// whether each of them is destroyed, and refuses the test if one isn't.
#include <ctc.hpp>

#include "check.hpp"

#if CTC_STANDARD > 201703L

struct owner {
  int *place = nullptr;

  constexpr owner() = default;
  constexpr owner(int value) : place(new int(value)) {}
  constexpr owner(const owner &other)
      : place(other.place == nullptr ? nullptr : new int(*other.place)) {}
  constexpr owner(owner &&other) noexcept : place(other.place) {
    other.place = nullptr;
  }
  constexpr owner &operator=(const owner &other) {
    return *this = owner(other);
  }
  constexpr owner &operator=(owner &&other) noexcept {
    int *const kept = place;
    place = other.place;
    other.place = kept;
    return *this;
  }
  constexpr ~owner() { delete place; }
  constexpr int value() const { return place == nullptr ? -1 : *place; }
  friend constexpr bool operator==(const owner &a, const owner &b) {
    return a.value() == b.value();
  }
  friend constexpr bool operator<(const owner &a, const owner &b) {
    return a.value() < b.value();
  }
};

struct nameless {
  int value;
  constexpr explicit nameless(int v) : value(v) {}
};

template <class Container>
constexpr bool has(const Container &all, std::initializer_list<int> values) {
  const int *expected = values.begin();
  for (const owner &one : all) {
    if (expected == values.end() || one.value() != *expected++) {
      return false;
    }
  }
  return expected == values.end();
}

// GCC 14 destroys the elements of a std::initializer_list twice, so that there
// is none in here.
template <class Row> constexpr bool in_a_row() {
  Row all;
  all.push_back(1);
  all.push_back(2);
  all.push_back(4);
  all.emplace_back(5);
  all.insert(all.begin(), owner(0));
  const Row copy = all;
  all.erase(all.begin());
  all.insert(all.begin(), 2, owner(9));
  Row moved = static_cast<Row &&>(all);
  moved.pop_back();
  moved.resize(6);
  all = copy;
  all.resize(2);
  return has(copy, {0, 1, 2, 4, 5}) && has(moved, {9, 9, 1, 2, 4, -1}) &&
         has(all, {0, 1}) && all != copy;
}
CHECK(in_a_row<ctc::vector<owner, 8>>());
CHECK(in_a_row<ctc::deque<owner, 8>>());
CHECK(in_a_row<ctc::list<owner, 8>>());

constexpr bool at_the_front() {
  ctc::deque<owner, 3> all;
  all.push_back(2);
  all.push_front(1);
  all.pop_back();
  all.push_back(3);
  all.push_back(4);
  all.pop_front();
  all.push_back(5);
  ctc::forward_list<owner, 3> chain;
  chain.push_front(1);
  chain.push_front(2);
  chain.sort();
  chain.push_front(0);
  chain.erase_after(chain.begin());
  return has(all, {3, 4, 5}) && has(chain, {0, 2});
}
CHECK(at_the_front());

template <class Map> constexpr bool with_keys() {
  Map all;
  all.try_emplace(2, 20);
  all.try_emplace(1, 10);
  all.try_emplace(3, 30);
  all[4] = owner(40);
  all.insert_or_assign(1, 11);
  const Map copy = all;
  all.erase(2);
  Map moved = static_cast<Map &&>(all);
  return copy.size() == 4 && copy.at(2).value() == 20 && moved.size() == 3 &&
         moved.at(1).value() == 11 && moved.at(4).value() == 40 &&
         !moved.contains(2);
}

constexpr int through_all_steps(int x) {
  ctc::vector<ctc::cfunction<int(int)>, 3> steps;
  steps.push_back([](int y) { return y + 1; });
  steps.push_back([factor = 4](int y) { return y * factor; });
  steps.insert(steps.begin(), [](int y) { return -y; });
  for (const auto &step : steps) {
    x = step(x);
  }
  return x;
}
// GCC 10 can't delete a function yet, and forgets to begin the life of what is
// in a pair.
#if !defined(__GNUC__) || defined(__clang__) || __GNUC__ > 10
CHECK(with_keys<ctc::map<int, owner, 8>>());
CHECK(with_keys<ctc::unordered_map<int, owner, 40>>());
// Values without a default one, but nothing to do in their destructor.
CHECK(ctc::map<int, nameless, 3>{{2, nameless(20)}}.at(2).value == 20);
CHECK(ctc::vector<nameless, 3>{nameless(1), nameless(2)}.back().value == 2);
CHECK(through_all_steps(-4) == 20);
#endif

/// One that starts full of empty elements is used like any other when it runs.
ctc::vector<owner, 8> anywhere;
CHECK_RUNNING((anywhere.push_back(1), anywhere.emplace_back(2),
               anywhere.erase(anywhere.begin()), has(anywhere, {2})));

#endif

int main() { return check::all(); }
